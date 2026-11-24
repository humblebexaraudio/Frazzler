# Frazzler — character compressor by Humble Bexar Audio (AU / VST3 / AUv3 for macOS, Windows and iOS)

An original compressor plug-in modeled on the behavior of a classic modern-era "character" hardware compressor: fixed threshold driven by an Input knob, a ladder of ratios from 1:1 to a brick-wall **Nuke** mode, program-dependent release, sidechain detector filters, and switchable harmonic distortion modes.

## System requirements
| | |
|---|---|
| **macOS** | 10.13 High Sierra or later, Intel or Apple Silicon (64-bit). AU or VST3 host. |
| **Windows** | Windows 10 or 11, 64-bit. VST3 host. |
| **iPhone / iPad** | iOS / iPadOS 15 or later. AUv3 host. |
| **Screen** | 844 × 466 or larger (the window scales from half to full size). |

## Controls
| Control | Range | What it does |
|---|---|---|
| **Input** | 0 to +30 dB | Drives the signal into a fixed −18 dBFS threshold. More input = more compression (and more colour). |
| **Attack** | 50 µs to 30 ms | How fast gain reduction grabs. Very fast settings on bass distort on purpose (the envelope follows the waveform). |
| **Release** | 50 ms to 3.5 s | Program-dependent: recovery slows down as gain reduction gets deeper. |
| **Output** | −24 to +24 dB | Make-up gain. |
| **Mix** | 0–100 % | Parallel compression. Dry and wet are phase-aligned (both pass through the oversampler). |
| **Ratio** | 1:1, 2:1, 3:1, 4:1, 6:1, 10:1, 20:1, NUKE | Low ratios have wide soft knees and get progressively steeper the harder you push them. 10:1 has a slow, opto-style release. NUKE is a hard-knee brick-wall with a faster grab. **1:1** doesn't compress at all: use it for colour only. |
| **Detector** | Normal, HP, Band, HP+Band | Filters the sidechain only. **HP** (100 Hz, 6 dB/oct) stops kick and bass from pumping the mix. **Band** boosts 6.5 kHz by 8 dB in the detector, which makes it act as a de-esser. |
| **Character** | Clean, Dist 2, Dist 3 | **Clean**: transparent, with a subtle warmth and a soft shoulder near full scale. **Dist 2**: tube-style, mainly 2nd harmonic. **Dist 3**: tape-style, mainly 3rd harmonic. Distortion grows with level. |
| **Link** | on/off | Links the stereo detector so the image doesn't shift. |
| **GATE** | Off, Low, Med, High | Noise gate in the middle of the bottom row. Quiets the gaps between notes, where INPUT otherwise raises any hiss by its full amount (quiet sounds sit below the threshold, so they aren't compressed). Thresholds are −64, −56 and −48 dBFS, measured before INPUT. The LED lights while it's quieting a gap. Never changes the notes themselves. |
| **Power** | on/off | Bat-handle switch with a red pilot lamp. Off is a smooth, click-free bypass that keeps the plug-in's latency the same. |
| **GR meter** | 0–24 dB | Gain reduction, 24 LED segments. |

## The panel
The window is the Frazzler faceplate: a clean brushed-metal plate with the lettering, pointers and screws from the panel artwork. Everything that moves or lights up is drawn live on top:
- black numbered knob skirts that turn under the fixed pointers, with knurled rings and machined caps
- amber readouts under each knob
- dark push buttons with amber lettering (green for LINK), each with an LED above it
- a red pilot lamp and a chrome bat-handle power switch
- a 24-segment amber/orange/red gain reduction meter

Turning the power off dims everything and drops the toggle.

### Faceplate finishes
Choose a finish with the eight small round **FINISH** swatches at the **bottom left of the faceplate**. The selected swatch has an amber ring and its name is shown beside the swatches. Right-clicking the faceplate or clicking the FRAZZLER logo gives the same choices. Six finishes are clean brushed metal; the two Polished Enamel finishes are smooth gloss. "HUMBLE BEXAR AUDIO" is engraved at the bottom right of every finish (the top right holds the power switch):

| Finish | Surface | Lettering | Knob caps |
|---|---|---|---|
| **Silver** (default) | Brushed aluminium | Black | Aluminium |
| **Gunmetal Blue** | Dark blued steel | White | Blued steel |
| **Burnt Orange** | Brushed burnt-orange metal | White | Bronze |
| **Vintage** | Champagne brass with darker edges | Dark brown | Brass |
| **Glacier Blue** | Pale icy-blue brushed aluminium | Navy | Satin aluminium |
| **Pecan** | Warm brown brushed metal | Cream | Dark bronze |
| **Polished Enamel Cream** | Smooth glossy cream enamel | Dark brown | Chrome |
| **Polished Enamel Black** | Smooth glossy black enamel | Cream | Chrome |

The finish only changes the look. It's saved with your session, and the last finish you pick becomes the default for new instances. That default is stored in `~/Library/Application Support/Humble Bexar Audio/Frazzler.settings`.

- **Knobs:** drag up or down. Double-click resets to the default.
- **Resizing:** drag the corner. The panel scales from half size up to full size (1688 × 932) and keeps its proportions.
- **Changing the artwork:** the master artwork is `Resources/source/panel.png`. The finishes take only its lettering, pointers, divider line and screws, and generate the metal fresh. After editing it, regenerate them with `python3 tools/make_finishes.py Resources/source/panel.png Resources` (needs `pip install opencv-python numpy`). The colours (and which finishes are enamel) are at the bottom of that script. Keep the same size and layout, because the control positions are listed in `PluginEditor.cpp` (namespace `geo`).
- **Fonts:** the knob numbers use **Oswald** (SIL Open Font License), which the first build downloads and embeds. If that download fails, they use Avenir Next Condensed from macOS. Buttons and readouts use the system's Arial Bold.

## User guide
`docs/Frazzler User Guide.pdf` is the guide for people using the plug-in: installing on macOS, Windows and iOS, every control, the finishes, starting settings, troubleshooting and uninstalling. Both installers include it:
- **macOS:** `/Applications/Humble Bexar Audio/Frazzler User Guide.pdf`
- **Windows:** `C:\Program Files\Humble Bexar Audio\Frazzler\`, plus a Start menu shortcut

To change it, edit `docs/make_user_guide.py` and run `python3 docs/make_user_guide.py` (needs `pip install reportlab`). Its screenshots are in `docs/images`.

## Build (macOS)
Requirements: Xcode (with its command-line tools), CMake 3.22 or newer (`brew install cmake`), and internet access the first time, because JUCE 8 is downloaded automatically.

```bash
cd Frazzler
cmake -B build -G Xcode
cmake --build build --config Release
```

The build copies the plug-in here automatically:
- `~/Library/Audio/Plug-Ins/Components/Frazzler.component` (AU, used by Logic)
- `~/Library/Audio/Plug-Ins/VST3/Frazzler.vst3` (Ableton, Cubase, Reaper, Studio One, FL Studio, Bitwig…)
- The standalone app is in `build/Frazzler_artefacts/Release/Standalone/`

The binary is universal (Apple Silicon and Intel) and runs on **macOS 10.13 High Sierra or later**. That's the oldest macOS that current Xcode can build for, so it's as far back as Frazzler goes. If your Mac's build tools are too old to build for Apple Silicon (macOS SDK before 11), `build_installer.sh` makes an Intel-only build instead, which still runs on every Intel Mac from 10.13 and on Apple Silicon through Rosetta.

**Windows:** the same CMake project builds a VST3 with Visual Studio 2022 (`cmake -B build` then `cmake --build build --config Release`). AU is skipped automatically. To pick formats yourself, pass `-DFRAZZLER_FORMATS="VST3;Standalone"`.

### Validate and load in Logic
```bash
auval -v aufx Frzl Hmbx
```
1. Restart Logic. If it doesn't show up, go to **Logic Pro → Settings → Plug-in Manager**, select it and click **Reset & Rescan Selection**.
2. On any channel strip, open **Audio FX → Audio Units → Humble Bexar Audio → Frazzler**.

## Building for iPhone and iPad (AUv3)
Requirements: a Mac with Xcode, and an Apple account signed in to Xcode (**Xcode › Settings › Accounts**). A free account works for your own devices; TestFlight and the App Store need a paid Apple Developer Program membership.

```bash
cd Frazzler
cmake -B build-ios -G Xcode -DCMAKE_SYSTEM_NAME=iOS
open build-ios/Frazzler.xcodeproj
```

1. In Xcode, select the **Frazzler_Standalone** target, then under **Signing & Capabilities** choose your team. Do the same for **Frazzler_AUv3**. If Xcode says the bundle ID is taken, add a suffix to `BUNDLE_ID` in `CMakeLists.txt` and run the cmake command again.
2. Plug in your iPhone or iPad, pick it as the run destination, choose the **Frazzler_Standalone** scheme and press **Run**.
3. Open Frazzler once on the device. Then add it as an effect in GarageBand, Logic Pro for iPad, AUM, Cubasis or any AUv3 host (**Audio Units › Humble Bexar Audio › Frazzler**).

Apps installed this way with a free account expire after 7 days. For longer, or to share with others, archive it (**Product › Archive**) and upload to TestFlight or the App Store with a paid account. iOS has no installer files like the Mac and Windows ones; apps reach other people only through TestFlight or the App Store.

The GitHub build compiles the iOS version too (unsigned) to check that it builds.

## Starting points
- **Drum room smash:** Nuke, attack 0.1 ms, release 400 ms, Input +20, Dist 3, Mix 40 %.
- **Vocal control:** 4:1 or 6:1, attack 5 ms, release 200 ms, Detector HP, enough Input for 4–6 dB of reduction.
- **De-ess:** 6:1, Detector Band, fast attack, release 100 ms, Input until only the "s" sounds trigger it.
- **Bass grit without compression:** 1:1, Dist 2, Input up until it growls, pull Output down to match.
- **Mix bus glue:** 2:1, attack 10–30 ms, release 300 ms, Detector HP, Link on, 1–3 dB of reduction.

## Tests
The DSP core (`Source/FrazzlerDSP.h`) is plain C++ and has its own tests: static curves for every ratio, attack/release timing, harmonic content of each Character mode, stability at extreme settings, and that Mix 0 passes the dry signal untouched.

```bash
cmake -B build-tests -DFRAZZLER_TESTS_ONLY=ON
cmake --build build-tests
./build-tests/frazzler_tests
```

## Making an installer to share
### Mac: one step
In Finder, double-click **Make Mac Installer.command** in the Frazzler folder. Or, in Terminal:

```bash
cd ~/Documents/Frazzler
bash installer/macos/build_installer.sh
```

It checks your Mac's build tools, builds the plug-in, and creates `dist/Frazzler-1.1.0-macOS.pkg`. That installs the AU and VST3 for all users, plus the user guide in `/Applications/Humble Bexar Audio`. The first run downloads JUCE, so it needs internet and takes 5–10 minutes. GitHub's Mac build runs this same script on every push.

It handles the usual problems itself:
- **"No CMAKE_C_COMPILER could be found":** if the Xcode app is installed but can't be used (for example its license hasn't been accepted), it builds with Apple's Command Line Tools instead. It also clears out a build folder left over from a failed attempt.
- **No compilers installed:** it tells you to run `xcode-select --install`, then run it again.
- **No CMake:** it tells you to run `brew install cmake`.

If macOS won't open **Make Mac Installer.command** ("unidentified developer"), Control-click it and choose **Open** once. If it says you don't have permission, use the Terminal command above instead.

`installer/macos/make_installer.sh` is the packaging step on its own, for when you've already built the plug-in. (`./make_installer.sh` in the main folder still works too.)

- **Unsigned** (free): works, but macOS blocks it the first time. The other person has to double-click it, then go to **System Settings → Privacy & Security** and click **Open Anyway**.
- **Signed and notarized** (needs a paid Apple Developer account): opens with no warnings. Create "Developer ID Application" and "Developer ID Installer" certificates, run `xcrun notarytool store-credentials frazzler-notary` once, then set `APP_CERT`, `INST_CERT` and `NOTARY_PROFILE` (see the top of the script) before running it.

## Building installers on GitHub (no Mac or PC needed)
Push this folder to a GitHub repository. The workflow in `.github/workflows/build.yml` runs on every push. It runs the DSP tests, publishes the user guide, then builds:
- **Frazzler-1.1.0-macOS.pkg** for macOS (AU + VST3, universal), on GitHub's Mac machines
- **Frazzler-1.1.0-Windows-Setup.exe** for Windows (VST3, made with Inno Setup from `installer/windows/Frazzler.iss`)
- the iOS AUv3 and app, unsigned, to check that it compiles

Both installers include the user guide.

When the run finishes, download both from the run's **Artifacts** section on the **Actions** tab. To run it by hand, open **Actions → Build installers → Run workflow**.

The Mac installer is unsigned unless you add your Apple Developer ID certificates and notarization login as repository secrets. The top of the workflow lists the secret names. The Windows installer is unsigned, so Windows SmartScreen will warn the first time: click **More info → Run anyway**.

## Customizing
The company is **Humble Bexar Audio** (manufacturer code `Hmbx`) and the plug-in code is `Frzl`; both are set in `CMakeLists.txt`. Keep these codes the same in every future version, or hosts treat it as a different plug-in and old sessions lose their settings. To distribute to other Macs without warnings, sign and notarize it (see above).

Sound tuning lives in `Source/FrazzlerDSP.h`:
- `ratioSpec()`: knee width, how steeply each ratio curves up, and how much its release slows under heavy reduction
- `kThresholdDb`: the fixed threshold
- `shape()`: the three Character waveshapers
- `gateThresholdDb()` and the `kGate…` constants: noise gate levels, range, hold and fade times
- `configureFilters()`: detector HP and Band frequencies

## Source layout
| File | Purpose |
|---|---|
| `Source/FrazzlerDSP.h` | Compressor core: gain computer, ballistics, detector filters, saturation, mix (no JUCE dependency) |
| `Source/PluginProcessor.*` | Parameters, 2× oversampling, latency reporting, state save/restore |
| `Source/PluginEditor.*` | The panel: artwork background, live knobs, readouts, buttons, LEDs, power switch, meter |
| `Resources/*.jpg` | The eight faceplate finishes built into the plug-in |
| `Resources/source/panel.png` | Master faceplate artwork |
| `tools/make_finishes.py` | Builds the finishes from the master artwork |
| `tests/core_test.cpp` | DSP tests |

## A note on naming
"Distressor" is a trademark of Empirical Labs. This is an independent design inspired by that style of compressor. It doesn't use their name, faceplate or code, and it isn't affiliated with them. Keep it that way if you release it publicly.
