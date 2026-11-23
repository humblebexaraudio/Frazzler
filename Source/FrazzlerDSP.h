// Frazzler — DSP core. Plain C++17, no JUCE dependency, so it can be unit-tested on its own.
//
// Signal path (per sample):
//   in -> input gain -> [detector: sidechain filters -> level -> gain computer -> ballistics]
//      -> gain reduction -> character (saturation) -> DC blocker -> output gain -> dry/wet mix
//
// The plug-in runs this core at 2x the host rate so the saturation stage doesn't alias.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace frazzler
{

constexpr double kPi = 3.14159265358979323846;

// ---------------------------------------------------------------------------------------------
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;

    inline double process (double x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void reset() noexcept { z1 = z2 = 0; }

    void setIdentity() noexcept { b0 = 1; b1 = b2 = a1 = a2 = 0; }

    // First-order (6 dB/oct) high-pass, bilinear transform.
    void setHighPass1 (double fs, double f) noexcept
    {
        const double k = std::tan (kPi * f / fs);
        const double n = 1.0 / (1.0 + k);
        b0 = n; b1 = -n; b2 = 0;
        a1 = (k - 1.0) * n; a2 = 0;
    }

    // RBJ peaking EQ.
    void setPeak (double fs, double f, double q, double gainDb) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * kPi * f / fs;
        const double alpha = std::sin (w) / (2.0 * q);
        const double c = std::cos (w);
        const double a0 = 1.0 + alpha / A;
        b0 = (1.0 + alpha * A) / a0;
        b1 = (-2.0 * c) / a0;
        b2 = (1.0 - alpha * A) / a0;
        a1 = (-2.0 * c) / a0;
        a2 = (1.0 - alpha / A) / a0;
    }
};

// ---------------------------------------------------------------------------------------------
enum Ratio     { R1 = 0, R2, R3, R4, R6, R10, R20, Nuke, NumRatios };
enum Detector  { DetNormal = 0, DetHP, DetBand, DetHPBand, NumDetectors };
enum Character { Clean = 0, Dist2, Dist3, NumCharacters };
enum Gate      { GateOff = 0, GateLow, GateMed, GateHigh, NumGates };

// Noise gate thresholds (average level in dBFS), measured on the signal as it arrives, before INPUT,
// so turning INPUT up doesn't let the hiss open the gate. Low catches quiet hiss and leaves soft
// tails alone; High clears louder noise floors but can shorten very quiet tails.
inline double gateThresholdDb (int g) noexcept
{
    switch (g) { case GateLow: return -64.0; case GateMed: return -56.0; case GateHigh: return -48.0; default: return -200.0; }
}
constexpr double kGateRangeDb   = 40.0;  // the most the gate turns the gaps down
constexpr double kGateSlope     = 2.0;   // dB of extra cut per dB below threshold (a 1:3 downward expander)
constexpr double kGateHoldMs    = 50.0;  // stays open this long after the signal drops, so tails aren't chopped
constexpr double kGateOpenMs    = 1.0;   // how fast it opens
constexpr double kGateCloseMs   = 150.0; // how gently it closes

struct Params
{
    float inputDb   = 0.0f;   // 0 .. +30 : drives the fixed threshold (more input = more compression)
    float outputDb  = 0.0f;   // -24 .. +24 : make-up
    float attackMs  = 5.0f;   // 0.05 .. 30
    float releaseMs = 300.0f; // 50 .. 3500
    int   ratio     = R4;
    int   detector  = DetNormal;
    int   character = Clean;
    bool  link      = true;
    float mix       = 1.0f;   // 0 .. 1
    int   gate      = GateOff;
};

struct RatioSpec
{
    double ratio;       // nominal slope above threshold
    double kneeDb;      // soft-knee width
    double progressive; // how quickly the effective ratio rises with overshoot (dB^-1)
    double releaseSag;  // program-dependent release: release gets slower as GR increases
};

// Low ratios are soft and "curve up" as you push them; high ratios are tight; 10:1 has an
// opto-style release that slows down under heavy reduction; Nuke is a brick-wall.
inline const RatioSpec& ratioSpec (int r) noexcept
{
    static const RatioSpec specs[NumRatios] = {
        { 1.0,    0.0, 0.000, 0.00 }, // 1:1 — no compression, colour only
        { 2.0,   14.0, 0.020, 0.03 }, // 2:1
        { 3.0,   12.0, 0.015, 0.03 }, // 3:1
        { 4.0,    9.0, 0.010, 0.03 }, // 4:1
        { 6.0,    7.0, 0.006, 0.04 }, // 6:1
        { 10.0,   5.0, 0.004, 0.10 }, // 10:1 — opto-ish release
        { 20.0,   2.0, 0.000, 0.04 }, // 20:1
        { 1000.0, 0.0, 0.000, 0.05 }, // Nuke
    };
    return specs[std::clamp (r, 0, NumRatios - 1)];
}

constexpr double kThresholdDb = -18.0;

// Static gain computer. Input level in dBFS (after input gain), returns gain reduction in dB (>= 0).
inline double gainReductionDb (double xDb, int ratio) noexcept
{
    const auto& s = ratioSpec (ratio);
    if (s.ratio <= 1.0)
        return 0.0;

    const double slope = 1.0 - 1.0 / s.ratio;
    const double over  = xDb - kThresholdDb;
    const double W     = s.kneeDb;

    double gr;
    if (W > 0.0 && std::abs (2.0 * over) <= W)
        gr = slope * (over + W * 0.5) * (over + W * 0.5) / (2.0 * W);
    else if (over <= 0.0)
        gr = 0.0;
    else
        gr = slope * over;

    // Progressive curve: the effective slope rises with overshoot, capped at infinity:1 (slope 1).
    if (s.progressive > 0.0 && over > 0.0)
    {
        const double cap = (1.0 / s.ratio) / s.progressive; // overshoot where slope reaches 1
        const double o   = std::min (over, cap);
        gr += 0.5 * s.progressive * o * o + std::max (0.0, over - cap) * (1.0 / s.ratio);
    }

    return std::max (0.0, gr);
}

// ---------------------------------------------------------------------------------------------
// Waveshapers. All are odd-symmetric around 0 except the even-harmonic terms, whose DC is
// removed by the DC blocker that follows.
inline double softClip (double x) noexcept
{
    constexpr double a = 0.7; // linear up to about -3 dBFS, then a smooth shoulder towards 1.0
    const double ax = std::abs (x);
    if (ax <= a)
        return x;
    const double y = a + (1.0 - a) * std::tanh ((ax - a) / (1.0 - a));
    return x < 0 ? -y : y;
}

inline double shape (double x, int character) noexcept
{
    switch (character)
    {
        case Dist2:
        {
            // Tube-like: strong 2nd harmonic that grows with level, mild 3rd from the clipper.
            const double u = softClip (x * 1.1) / 1.1;
            return u + 0.30 * u * u;
        }
        case Dist3:
        {
            // Tape-like: symmetric saturation, mostly 3rd harmonic, a touch of 2nd.
            constexpr double drive = 2.2;
            const double u = std::tanh (drive * x) / std::tanh (drive);
            return softClip (u) + 0.04 * u * u;
        }
        case Clean:
        default:
            // "Clean" still has a little warmth and a protective shoulder near full scale.
        {
            const double u = softClip (x);
            return u + 0.015 * u * u;
        }
    }
}

// ---------------------------------------------------------------------------------------------
class Core
{
public:
    void prepare (double sampleRate, int numChannels)
    {
        fs = sampleRate;
        chans = std::max (1, numChannels);
        ch.assign ((size_t) chans, ChannelState{});
        configureFilters();
        reset();
        paramsDirty = true;
    }

    void reset()
    {
        if (paramsDirty)
            updateCoefficients();
        for (auto& c : ch)
        {
            c.scHP.reset(); c.scBand.reset();
            c.dcX = c.dcY = 0.0;
            c.gr = 0.0;
        }
        linkedGr = 0.0;
        gateEnv = 0.0; gateDb = 0.0; gateHold = 0;
        inGain = targetIn;
        outGain = targetOut;
        mixS = targetMix;
        lastGrDb = 0.0f;
    }

    void setParams (const Params& p)
    {
        if (p.detector != params.detector)
            detectorChanged = true;
        params = p;
        paramsDirty = true;
    }

    // Processes in place. `data[c]` points at n samples for channel c.
    void process (float* const* data, int numCh, int n) noexcept
    {
        if (paramsDirty)
            updateCoefficients();

        numCh = std::min (numCh, chans);
        const auto& spec = ratioSpec (params.ratio);
        float blockMaxGr = 0.0f;

        for (int i = 0; i < n; ++i)
        {
            inGain  += (targetIn  - inGain)  * smoothK;
            outGain += (targetOut - outGain) * smoothK;
            mixS    += (targetMix - mixS)    * smoothK;

            // --- detector -------------------------------------------------------------------
            double targetGr[8] = {};
            double maxTarget = 0.0;
            for (int c = 0; c < numCh; ++c)
            {
                double s = (double) data[c][i] * inGain;
                s = ch[(size_t) c].scHP.process (s);
                s = ch[(size_t) c].scBand.process (s);
                const double lvl = 20.0 * std::log10 (std::abs (s) + 1e-12);
                const double t = gainReductionDb (lvl, params.ratio);
                if (c < 8) targetGr[c] = t;
                maxTarget = std::max (maxTarget, t);
            }

            // --- ballistics (in the dB domain, per channel or linked) ------------------------
            auto smooth = [&] (double& gr, double target)
            {
                if (target > gr)
                    gr = attackCoef * gr + (1.0 - attackCoef) * target;
                else
                {
                    // Program-dependent release: heavier reduction recovers more slowly.
                    const double sag = 1.0 + spec.releaseSag * gr;
                    const double coef = std::pow (releaseCoef, 1.0 / sag);
                    gr = coef * gr + (1.0 - coef) * target;
                }
            };

            if (params.link || numCh == 1)
            {
                smooth (linkedGr, maxTarget);
                blockMaxGr = std::max (blockMaxGr, (float) linkedGr);
            }
            else
            {
                for (int c = 0; c < numCh; ++c)
                {
                    smooth (ch[(size_t) c].gr, c < 8 ? targetGr[c] : maxTarget);
                    blockMaxGr = std::max (blockMaxGr, (float) ch[(size_t) c].gr);
                }
            }

            // --- noise gate (downward expander on the compressed signal) --------------------
            // Keeps the gaps between notes quiet: without it, INPUT raises the hiss in the gaps
            // by its full amount, because quiet sounds sit below the threshold and aren't compressed.
            {
                // average (RMS) level: hiss has peaks well above its average, so a peak
                // detector would let it hold the gate open
                double sq = 0.0;
                for (int c = 0; c < numCh; ++c)
                    sq = std::max (sq, (double) data[c][i] * (double) data[c][i]);
                gateEnv = gateEnvCoef * gateEnv + (1.0 - gateEnvCoef) * sq;
                const double envDb = 10.0 * std::log10 (gateEnv + 1e-24);
                const double thr = gateThresholdDb (params.gate);

                double target = 0.0;
                if (envDb >= thr)
                    gateHold = gateHoldSamples;
                else if (gateHold > 0)
                    --gateHold;
                else
                    target = -std::min (kGateRangeDb, (thr - envDb) * kGateSlope);

                const double coef = target > gateDb ? gateOpenCoef : gateCloseCoef;
                gateDb = coef * gateDb + (1.0 - coef) * target;
            }
            const double gateGain = gateDb > -0.001 ? 1.0 : dbToGain (gateDb);

            // --- audio path ------------------------------------------------------------------
            for (int c = 0; c < numCh; ++c)
            {
                auto& st = ch[(size_t) c];
                const double dry = data[c][i];
                const double gr = (params.link || numCh == 1) ? linkedGr : st.gr;
                const double g = dbToGain (-gr);

                double y = shape (dry * inGain * g, params.character);

                // DC blocker (removes the offset created by even-harmonic shaping).
                const double hp = y - st.dcX + dcCoef * st.dcY;
                st.dcX = y;
                st.dcY = hp;

                y = hp * outGain * gateGain;
                data[c][i] = (float) (dry + mixS * (y - dry));
            }
        }

        lastGrDb = blockMaxGr;
        lastGateDb = (float) gateDb;
    }

    float getGainReductionDb() const noexcept { return lastGrDb; }
    float getGateDb() const noexcept { return lastGateDb; }   // 0 = open, negative = turning the gaps down

private:
    struct ChannelState
    {
        Biquad scHP, scBand;
        double dcX = 0, dcY = 0;
        double gr = 0;
    };

    static double dbToGain (double db) noexcept { return std::pow (10.0, db / 20.0); }

    void configureFilters()
    {
        for (auto& c : ch)
        {
            const bool hp   = params.detector == DetHP   || params.detector == DetHPBand;
            const bool band = params.detector == DetBand || params.detector == DetHPBand;
            if (hp)   c.scHP.setHighPass1 (fs, 100.0);  else c.scHP.setIdentity();
            if (band) c.scBand.setPeak (fs, 6500.0, 0.9, 8.0); else c.scBand.setIdentity();
        }
        dcCoef = std::exp (-2.0 * kPi * 8.0 / fs);
        gateEnvCoef   = std::exp (-1.0 / (0.003 * fs));            // 3 ms average: steady on hiss, quick on transients
        gateOpenCoef  = std::exp (-1.0 / (kGateOpenMs  * 0.001 * fs));
        gateCloseCoef = std::exp (-1.0 / (kGateCloseMs * 0.001 * fs));
        gateHoldSamples = (int) (kGateHoldMs * 0.001 * fs);
        smoothK = 1.0 - std::exp (-1.0 / (0.02 * fs)); // 20 ms parameter smoothing
    }

    void updateCoefficients()
    {
        if (detectorChanged)
        {
            configureFilters();
            detectorChanged = false;
        }

        double atkMs = std::clamp ((double) params.attackMs, 0.05, 30.0);
        if (params.ratio == Nuke)
            atkMs *= 0.25; // Nuke grabs harder
        const double relMs = std::clamp ((double) params.releaseMs, 50.0, 3500.0);

        attackCoef  = std::exp (-1.0 / (atkMs * 0.001 * fs));
        releaseCoef = std::exp (-1.0 / (relMs * 0.001 * fs));

        targetIn  = dbToGain (params.inputDb);
        targetOut = dbToGain (params.outputDb);
        targetMix = std::clamp ((double) params.mix, 0.0, 1.0);
        paramsDirty = false;
    }

    double fs = 48000.0;
    int chans = 2;
    std::vector<ChannelState> ch;
    Params params;
    bool paramsDirty = true, detectorChanged = true;

    double attackCoef = 0, releaseCoef = 0, dcCoef = 0, smoothK = 0.001;
    double targetIn = 1, targetOut = 1, targetMix = 1;
    double inGain = 1, outGain = 1, mixS = 1;
    double linkedGr = 0;
    float lastGrDb = 0;

    double gateEnv = 0, gateDb = 0, gateEnvCoef = 0, gateOpenCoef = 0, gateCloseCoef = 0;
    int gateHold = 0, gateHoldSamples = 0;
    float lastGateDb = 0;
};

} // namespace frazzler
