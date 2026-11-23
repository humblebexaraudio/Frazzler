// DSP tests for the Frazzler core. No JUCE needed.
#include "FrazzlerDSP.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

using namespace frazzler;

static int failures = 0;
#define CHECK(cond, ...) do { if (!(cond)) { ++failures; std::printf ("FAIL: " __VA_ARGS__); std::printf ("\n"); } } while (0)

static const char* ratioName[] = { "1:1", "2:1", "3:1", "4:1", "6:1", "10:1", "20:1", "NUKE" };

// Amplitude of harmonic k of f0 in signal x (single-bin DFT), in dB relative to the fundamental.
static double harmonicDb (const std::vector<float>& x, double fs, double f0, int k, size_t start)
{
    auto amp = [&] (double f)
    {
        double re = 0, im = 0;
        const size_t n = x.size() - start;
        for (size_t i = start; i < x.size(); ++i)
        {
            const double w = 0.5 - 0.5 * std::cos (2 * kPi * (double) (i - start) / (double) n); // Hann
            re += w * x[i] * std::cos (2 * kPi * f * (double) i / fs);
            im += w * x[i] * std::sin (2 * kPi * f * (double) i / fs);
        }
        return std::sqrt (re * re + im * im);
    };
    return 20 * std::log10 (amp (f0 * k) / amp (f0) + 1e-15);
}

int main()
{
    const double fs = 96000.0; // the plug-in runs the core at 2x the host rate

    // ---- 1. Static curves -------------------------------------------------------------------
    std::printf ("Static curve: output level (dBFS) for input level, threshold %.0f dB\n", kThresholdDb);
    std::printf ("%7s", "in");
    for (int r = 0; r < NumRatios; ++r) std::printf ("%8s", ratioName[r]);
    std::printf ("\n");
    for (int in = -30; in <= 12; in += 6)
    {
        std::printf ("%7d", in);
        for (int r = 0; r < NumRatios; ++r) std::printf ("%8.1f", in - gainReductionDb (in, r));
        std::printf ("\n");
    }
    for (int r = 0; r < NumRatios; ++r)
    {
        double prevOut = -1e9, prevGr = -1;
        for (double in = -60; in <= 24; in += 0.25)
        {
            const double gr = gainReductionDb (in, r);
            const double out = in - gr;
            CHECK (gr >= prevGr - 1e-9, "%s: GR not monotonic at %.2f", ratioName[r], in);
            CHECK (out >= prevOut - 1e-6, "%s: output decreases at %.2f (overcompression)", ratioName[r], in);
            prevGr = gr; prevOut = out;
        }
    }
    CHECK (gainReductionDb (0, R1) == 0, "1:1 must not compress");
    CHECK (std::abs ((12 - gainReductionDb (12, Nuke)) - kThresholdDb) < 0.1, "Nuke must hold output at threshold");

    // ---- 2. Attack / release timing ---------------------------------------------------------
    {
        Core core; core.prepare (fs, 1);
        Params p; p.ratio = R20; p.inputDb = 18; p.attackMs = 1; p.releaseMs = 100; p.character = Clean;
        core.setParams (p);
        // 1 kHz tone: 0.5 s at -40 dBFS, 0.5 s at -6 dBFS, 1.5 s at -40 dBFS
        const int n = (int) (2.5 * fs);
        std::vector<float> grTrace;
        const int blk = 64;
        std::vector<float> buf (blk);
        for (int i = 0; i < n; i += blk)
        {
            for (int j = 0; j < blk; ++j)
            {
                const double t = (i + j) / fs;
                const double a = (t >= 0.5 && t < 1.0) ? 0.5 : 0.01;
                buf[(size_t) j] = (float) (a * std::sin (2 * kPi * 1000 * t));
            }
            float* d[1] = { buf.data() };
            core.process (d, 1, blk);
            grTrace.push_back (core.getGainReductionDb());
        }
        const double blkT = blk / fs;
        float grMax = 0; for (float v : grTrace) grMax = std::max (grMax, v);
        double tAtk = -1, tRel = -1;
        for (size_t k = 0; k < grTrace.size(); ++k)
        {
            const double t = k * blkT;
            if (tAtk < 0 && t >= 0.5 && grTrace[k] >= 0.9 * grMax) tAtk = t - 0.5;
            if (tRel < 0 && t >= 1.0 && grTrace[k] <= 0.1 * grMax) tRel = t - 1.0;
        }
        std::printf ("\nTiming (20:1, attack 1 ms, release 100 ms): max GR %.1f dB, 90%% attack %.2f ms, 90%% release %.0f ms\n",
                     grMax, tAtk * 1000, tRel * 1000);
        CHECK (grMax > 10, "expected heavy GR");
        CHECK (tAtk > 0 && tAtk < 0.006, "attack too slow");
        CHECK (tRel > 0.1 && tRel < 1.0, "release out of range");
    }

    // ---- 3. Harmonic character --------------------------------------------------------------
    std::printf ("\nHarmonics, 100 Hz sine at -6 dBFS, 1:1 ratio (colour only):\n");
    double h2[NumCharacters], h3[NumCharacters];
    const char* charName[] = { "Clean", "Dist 2", "Dist 3" };
    for (int c = 0; c < NumCharacters; ++c)
    {
        Core core; core.prepare (fs, 1);
        Params p; p.ratio = R1; p.character = c; core.setParams (p);
        std::vector<float> x ((size_t) fs);
        for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (0.5 * std::sin (2 * kPi * 100 * i / fs));
        float* d[1] = { x.data() };
        core.process (d, 1, (int) x.size());
        h2[c] = harmonicDb (x, fs, 100, 2, x.size() / 2);
        h3[c] = harmonicDb (x, fs, 100, 3, x.size() / 2);
        std::printf ("  %-7s  H2 %6.1f dB   H3 %6.1f dB\n", charName[c], h2[c], h3[c]);
    }
    CHECK (h2[Dist2] > h3[Dist2], "Dist 2 should be dominated by 2nd harmonic");
    CHECK (h3[Dist3] > h2[Dist3], "Dist 3 should be dominated by 3rd harmonic");
    CHECK (h2[Clean] < -40 && h3[Clean] < -40, "Clean should be clean at -6 dBFS");

    // ---- 4. Stability / sanity ----------------------------------------------------------------
    {
        Core core; core.prepare (fs, 2);
        std::srand (1);
        for (int r = 0; r < NumRatios; ++r)
            for (int c = 0; c < NumCharacters; ++c)
                for (int det = 0; det < NumDetectors; ++det)
                {
                    Params p; p.ratio = r; p.character = c; p.detector = det; p.inputDb = 30; p.attackMs = 0.05f;
                    p.releaseMs = 50; p.link = (r % 2) == 0; p.mix = 0.5f;
                    core.setParams (p);
                    std::vector<float> L (4096), R (4096);
                    for (size_t i = 0; i < L.size(); ++i)
                    {
                        L[i] = (float) (2.0 * std::rand() / RAND_MAX - 1.0);
                        R[i] = (float) (2.0 * std::rand() / RAND_MAX - 1.0);
                    }
                    float* d[2] = { L.data(), R.data() };
                    core.process (d, 2, 4096);
                    for (size_t i = 0; i < L.size(); ++i)
                        CHECK (std::isfinite (L[i]) && std::isfinite (R[i]) && std::abs (L[i]) < 4.0f,
                               "unstable output r=%d c=%d det=%d", r, c, det);
                }
    }

    // ---- 5. Mix = 0 is a clean bypass ---------------------------------------------------------
    {
        Core core; core.prepare (fs, 1);
        Params p; p.ratio = Nuke; p.inputDb = 30; p.character = Dist3; p.mix = 0.0f; core.setParams (p);
        core.reset();
        std::vector<float> x (2048), ref (2048);
        for (size_t i = 0; i < x.size(); ++i) ref[i] = x[i] = (float) (0.7 * std::sin (2 * kPi * 440 * i / fs));
        float* d[1] = { x.data() };
        core.process (d, 1, (int) x.size());
        double err = 0; for (size_t i = 0; i < x.size(); ++i) err = std::max (err, (double) std::abs (x[i] - ref[i]));
        CHECK (err < 1e-6, "mix 0 should pass dry signal (err %g)", err);
    }

    // ---- 6. Noise gate: quiets the gaps, leaves notes and Low/Med tails alone ---------------------
    {
        auto run = [&] (Params p, std::vector<float> x)
        {
            Core c; c.prepare (fs, 1); c.setParams (p); c.reset();
            for (size_t i = 0; i < x.size(); i += 256) { float* d[1] = { x.data() + i }; c.process (d, 1, (int) std::min<size_t> (256, x.size() - i)); }
            return x;
        };
        auto rms = [] (const std::vector<float>& x, size_t a, size_t b)
        { double s = 0; for (size_t i = a; i < b; ++i) s += (double) x[i] * x[i]; return 10 * std::log10 (s / (double) (b - a) + 1e-30); };

        std::srand (3);
        const size_t N = (size_t) (fs * 3);
        std::vector<float> phrase (N), tail (N);
        for (size_t i = 0; i < N; ++i)
        {
            // -70 dBFS RMS hiss (uniform noise, RMS = 0.000316)
            const float h = 0.000316f * 1.732f * (float) (2.0 * std::rand() / RAND_MAX - 1.0);
            phrase[i] = h + (i < (size_t) fs ? 0.25f * (float) std::sin (2 * kPi * 220 * (double) i / fs) : 0.0f);
            tail[i]   = h + 0.00316f * (float) std::sin (2 * kPi * 440 * (double) i / fs);   // -53 dBFS RMS
        }
        std::printf ("\nNoise gate, Input +30 dB, 4:1 (hiss between notes):\n");
        const char* gn[] = { "Off", "Low", "Med", "High" };
        double gapOff = 0;
        for (int g = 0; g < NumGates; ++g)
        {
            Params p; p.ratio = R4; p.inputDb = 30; p.gate = g;
            auto y = run (p, phrase);
            const double gap = rms (y, (size_t) (1.6 * fs), (size_t) (2.9 * fs));
            if (g == GateOff) gapOff = gap;
            Params p0 = p; p0.gate = GateOff;
            const double tailChange = rms (run (p, tail), (size_t) fs, N) - rms (run (p0, tail), (size_t) fs, N);
            std::printf ("  %-4s  gap %6.1f dB (%+5.1f dB)   quiet tail %+5.1f dB\n", gn[g], gap, gap - gapOff, tailChange);
            if (g == GateLow)  CHECK (gap - gapOff < -6.0,  "Low gate should quiet the gap by >6 dB");
            if (g == GateMed)  CHECK (gap - gapOff < -20.0, "Med gate should quiet the gap by >20 dB");
            if (g == GateHigh) CHECK (gap - gapOff < -30.0, "High gate should quiet the gap by >30 dB");
            if (g == GateLow || g == GateMed) CHECK (std::abs (tailChange) < 0.5, "Low/Med gate must leave a -53 dBFS tail alone");
        }
        Params a; a.ratio = R4; a.inputDb = 30; Params b = a; b.gate = GateHigh;
        auto ya = run (a, phrase), yb = run (b, phrase);
        double d = 0;
        for (size_t i = (size_t) (0.1 * fs); i < (size_t) (0.95 * fs); ++i) d = std::max (d, (double) std::abs (ya[i] - yb[i]));
        CHECK (d < 1e-6, "the gate must not touch the note itself (diff %g)", d);
    }

    std::printf ("\n%s (%d failure%s)\n", failures ? "TESTS FAILED" : "ALL TESTS PASSED", failures, failures == 1 ? "" : "s");
    return failures ? 1 : 0;
}
