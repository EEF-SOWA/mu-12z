# MU-12Z

[한국어](README.md) | **English**

MU-12Z is a variable-mu tube compressor plug-in by EON Audio. It pairs
a log-domain feedback/feedforward compressor with a Wave Digital Filter (WDF)
12AX7 triode stage whose grid bias tracks per-sample gain reduction, followed
by an optional output transformer iron stage and linear-phase FIR oversampling.

![MU-12Z faceplate](docs/mu-12z-ui.png)

## Download

**[Download the latest release](https://github.com/EEF-SOWA/mu-12z/releases/latest)**

| System | File | Formats |
| --- | --- | --- |
| macOS (Apple Silicon) | `MU-12Z-macOS.zip` | VST3, AU, Standalone |
| Windows x64 | `MU-12Z-Windows-x64.zip` | VST3, Standalone |

Each ZIP includes `INSTALL.txt` ([preview](docs/INSTALL.txt)) with install steps.

MU-12Z keeps the plug-in identifiers and parameter IDs of its former name,
EON-Vari mu DSP, so existing sessions stay compatible. Delete the old
`EON-Vari mu DSP` files before installing MU-12Z so the two do not conflict.

## DSP architecture

- **Vari-mu dynamics (`Source/DSP/Compressor.cpp`)**: Log-domain soft-knee
  compressor supporting causal feedback or feedforward detection, sidechain
  high-pass filtering (20–500 Hz), predictive look-ahead (feedforward mode,
  0–20 ms), six Fairchild-style time constants plus custom Attack/Release, and
  independent L/R, Linked stereo, or Lateral/Vertical (M/S) channel linking.
- **Tube stage (`Source/DSP/TriodeStage.cpp`, `Source/DSP/TubeSaturator.cpp`)**:
  Selectable between a physically modeled 12AX7 common-cathode WDF triode
  (Koren plate model solved via Newton-Raphson with slow cathode-sag bias
  tracking and per-sample GR-to-grid-bias vari-mu coupling) and a level-matched
  fast waveshaper with optional ADAA.
- **Output iron (`Source/DSP/TransformerStage.h`)**: Optional output
  transformer model inside the oversampled domain combining low-band weight
  (150 Hz low shelf), gentle odd core saturation, and top-octave winding
  rolloff (19 kHz high shelf).
- **Oversampling and phase alignment (`Source/PluginProcessor.cpp`)**:
  Selectable 1x, 2x, 4x, or 8x equiripple linear-phase FIR half-band
  oversampling padded at the oversampled rate to an exact integer base-sample
  latency, matched by a dry delay line for comb-free parallel `Mix` and
  latency-compensated `Bypass`.

## Formats and requirements

- macOS (Apple Silicon / Intel via CMake + Xcode Command Line Tools): AU
  (`aufx / Eonc / EEFL`), VST3, and Standalone
- Windows x64 (CMake + Visual Studio): VST3 and Standalone
- Mono (`1-1`) and Stereo (`2-2`) buses
- CMake 3.22+ and a C++20 compiler

## Controls

| Section | Control | Function |
| --- | --- | --- |
| **Hero** | INPUT | Pre-compressor / tube input gain (`-24.0` to `+24.0 dB`) |
| | THRESHOLD | Compression onset level (`-60.0` to `0.0 dB`) |
| | GAIN REDUCTION | Large centre meter, always showing overall gain reduction; click it to reset the PEAK figure below |
| | TIME CONSTANT | `C` (custom Attack/Release) or Fairchild presets `1`–`6`, on a 7-step rotary |
| | OUTPUT | Final makeup trim (`-24.0` to `+24.0 dB`) |
| **Compressor** | RATIO | Compression slope (`1.0:1` to `20.0:1`) |
| | ATTACK | Envelope rise time (`0.1` to `100.0 ms`, active in Custom time constant) |
| | RELEASE | Envelope recovery time (`10` to `1000 ms`, active in Custom time constant) |
| | KNEE | Soft-knee width (`0.0` to `24.0 dB`) |
| **Tube Stage** | DRIVE | Tube stage grid drive (`0.0` to `24.0 dB`) |
| | BIAS | Cathode quiescent operating point (`0%` cold/odd to `100%` hot/even) |
| | HARMONICS | 2nd / 3rd harmonic balance (`0%` to `100%`) |
| | BRIGHTNESS | Post-tube spectral tilt (`0%` to `100%`) |
| | MIX | Latency-aligned dry/wet parallel blend (`0%` to `100%`) |
| **Bottom switches** | DETECTOR | `FEEDBACK` (vari-mu) or `FORWARD` (feedforward) sidechain topology |
| | CIRCUIT | `TUBE` (WDF triode model) or `FAST` (waveshaper) |
| | IRON | Output transformer stage (`Off` / `On`) |
| | LINK | `L/R`, `LINKED`, or `L/V` (lateral/vertical, M/S) detector linking |
| | O/SAMPLE | Linear-phase FIR oversampling factor (`1x`, `2x`, `4x`, `8x`) |
| | METER | What the left/right VU pair shows (`IN`, `OUT`, `GR`) |
| | BYPASS | Latency-compensated hardware bypass; the lamp is lit while the lever is at `IN` |
| **Bottom trims** | S-CHAIN HPF | Detector sidechain high-pass cutoff (`20` to `500 Hz`) |
| | LOOK AHEAD | Predictive detector delay (`0.0` to `20.0 ms`, feedforward mode only) |
| **Toolbar** | `‹` `›` | Step through the 7 built-in factory presets |
| | Preset name | Opens the preset menu: factory and user presets, Save As, Delete, open folder |
| | UNDO / REDO | Gesture-level state undo/redo |
| | A / B / COPY TO | Compares two settings. The lit button is the active slot; COPY TO copies it to the other |
| | SCALE | Editor window scale (`90%`, `100%`, `110%`, `125%`) |

Double-click any knob to reset to its default value, hold `Shift` while
dragging for fine adjustment, or click any value readout to type an exact
number. Click a switch to throw it; on a rotary switch, click the legend you want
or drag.

User presets are stored in `EON Audio/MU-12Z/Presets/*.xml` (under `~/Library`
on macOS and `%APPDATA%` on Windows).

## Build and test

Pass `-DJUCE_DIR=` (empty) so CMake fetches the pinned JUCE 9.0.2 release
automatically instead of looking for a local checkout:

```sh
cmake -B build-release -G Ninja -DCMAKE_BUILD_TYPE=Release -DJUCE_DIR=
cmake --build build-release --target eonchild_VST3 eonchild_AU eonchild_Standalone --parallel 8
cmake --build build-release --target \
  eonchild_DspTest eonchild_CompressorTest eonchild_CompressorProgramTest \
  eonchild_CompressorFeedbackTest eonchild_TriodeBiasProgramTest eonchild_KorenSlopeTest \
  eonchild_DryDelayLineTest eonchild_SaturatorTest eonchild_ProcessorTest \
  eonchild_TriodePolarityTest eonchild_HostBypassTest eonchild_FeedbackRatioTest \
  eonchild_VariMuThumpTest eonchild_BlockSizeInvarianceTest eonchild_MixAlignmentTest \
  eonchild_PresetManagerTest \
  --parallel 8
ctest --test-dir build-release --output-on-failure
```

Offline UI snapshot rendering (used to generate `docs/mu-12z-ui.png`):

```sh
cmake --build build-release --target eonchild_EditorSnapshot --parallel 8
./build-release/eonchild_EditorSnapshot docs/mu-12z-ui.png 1180 820
```

For macOS ZIP packaging and installation into `~/Library/Audio/Plug-Ins`, see
[Packaging/README.md](Packaging/README.md) and `scripts/package_macos.sh`.

## Validation

Verified on `0.1.0`. `ctest` was run on the hardware-panel UI build (Linux,
GCC 13); `pluginval` and `auval` have not been re-run since that UI change:

- **Offline DSP & processor test suite (`ctest`)**: `16/16` passed (WDF sanity,
  Koren slope, triode polarity and bias coupling, compressor feedforward/feedback
  and ratio accuracy, program timing, dry delay line, mix phase alignment,
  block-size invariance, vari-mu thump, host bypass, latency reporting, VU
  calibration/ballistics, user preset save/load).
- **VST3 (`pluginval --strictness-level 10`)**: Passed.
- **AU (`pluginval --strictness-level 10`)**: Passed.
- **Apple Audio Unit validation (`auval -v aufx Eonc EEFL`)**: Passed on
  the build before the rename; not yet re-run on the MU-12Z build.

Interactive DAW host load and listening checks on this build remain unverified
until tested in a live DAW session.

## License and third-party dependencies

MU-12Z is licensed under the GNU Affero General Public
License v3.0 (AGPLv3). See [LICENSE](LICENSE) for details.

Build dependencies fetched by CMake:

- **JUCE 9.0.2** (pinned archive in `CMakeLists.txt`; used under GNU AGPLv3)
- **`eon-platform` (`v0.1.8`)** (pinned in `cmake/Platform.cmake`)
- **`melatonin_inspector`** (MIT; linked in Debug builds only, excluded from
  Release bundles)

Bundled font: **Jost** Medium/SemiBold ([SIL Open Font License
1.1](Assets/Fonts/OFL.txt)).

## Known limitations

- No `THIRD_PARTY_NOTICES.md` file is currently present.
- Local builds are ad-hoc signed and not notarized with an Apple Developer ID.
- The `antiAlias` parameter (`Oversampling` / `ADAA` for the `Fast` circuit
  model) is exposed to DAW automation and presets rather than the main faceplate.
- Live DAW host load and listening verification are pending for the updated
  faceplate.
- Windows builds come from GitHub Actions and are not yet verified in a Windows
  DAW.
- Linux and AAX packaging are not included.
