# Pandocrator Short Cabinet Convolver v1.0

Four independent DSP modules with the user-supplied 24-bit PCM stereo cabinet IR baked into each module. No runtime file access, no GUI SDK, no external FFT library. Source file: `IR/CurrentCabinet.wav` (44,100 Hz, 4,159 stereo frames, 94.308 ms). Keep the repository private if this IR is proprietary.

| Target | Module IDs / filenames |
| --- | --- |
| SynthEdit 1.5 | ShortCabinetMonoSEM.sem; ShortCabinetStereoSEM.sem |
| SynthEdit 1.6 | ShortCabinetMonoGMPI16.gmpi; ShortCabinetStereoGMPI16.gmpi |

Category: Pandocrator DSP. Each module has only audio input and output pins; stereo has independent L and R paths (dual mono, no cross-channel convolution). Mono uses the arithmetic mean of the original L/R IR coefficients. There is no normalization, level compensation unrelated to sample rate, automatic trim, wet/dry control, or runtime WAV selector. Use external SynthEdit gain/mix modules if required.

## Build on GitHub (recommended)

1. Create a new PRIVATE repository. Upload the contents of this folder, not the outer folder. The ZIP has fewer than 100 files; include hidden `.github/workflows/build.yml` (create it manually through GitHub if your upload hides dot-folders).
2. In Actions, select **Build Short Cabinet Convolver**, then **Run workflow**.
3. The workflow pins a common official GMPI SDK commit for both platforms. It runs the DSP tests and builds SDK3 and GMPI for Windows x64 and macOS Intel + Apple Silicon.
4. Download `ShortCabinetConvolver-WinMac` from the artifacts. Extract the contained `ShortCabinetConvolver-WinMac.tar.gz`, then follow `INSTALL.txt`.
5. The official `merge_bundles.py` from the CommunityModules archive supplied by the user is included unchanged; only native GMPI bundles are combined. SDK3 Windows SEM files and Mac SEM bundles are delivered separately to preserve the established 1.5 installation method.

Individual platform archives are also available. The final archive is created only after both platforms pass the build and architecture checks.

## Drop-in into existing repositories

Alternatively, copy only the two `ShortCabinet*SEM` folders from `SE15` into the existing working SDK3 repository, and add the two lines in `SE15/ADD_TO_EXISTING_ROOT_CMakeLists.txt` to its root CMakeLists.txt. For native GMPI, use the two `ShortCabinet*GMPI16` folders from `SE16` with the equivalent add_subdirectory lines. Each folder is self-contained with the current embedded coefficients and DSP engine. If an existing workflow filters specific module filenames, add these targets to its packaging list. Do not replace existing root CMake files or unrelated modules.

## Replace the embedded IR

From the root of this source repository, with Python 3 installed:

```powershell
python Replace_IR.py "C:\Path\To\NewCabinet.wav"
```

This updates all five copies of the generated coefficient header; it does not change module IDs or pins. Rebuild and install the new binaries. WAV input: mono or stereo little-endian RIFF/WAVE PCM 8/16/24/32-bit, IEEE float 32/64-bit, or matching WAVE_FORMAT_EXTENSIBLE. Source sample rate 8–768 kHz; duration up to 250 ms, rejected rather than truncated. Mono input is duplicated into L/R. The original `IR/CurrentCabinet.wav` is retained as a reference and is not overwritten by this command. No dependencies such as numpy or soundfile are needed.

## DSP design and limits

- Exact original PCM-to-float coefficient conversion at the original rate. At other rates: windowed-sinc band-limited resampling (Blackman, 48 zero crossings at unity cutoff), with inverse-ratio impulse area scaling. No peak or DC normalization. A finite interpolation window and causal boundary handling mean the frequency response is approximate near the band edge; original leading samples and natural IR delay are not trimmed.
- Resampling, filter spectra and all heap allocations happen during open / graph initialization when the rate differs, not during steady-state sample processing. Graph start resets the histories. If the host changes the rate without reinitializing the DSP, behavior must be verified in the host. Supported processing rates 8–768 kHz; invalid/unsupported rates or failed preparation fall back to dry passthrough rather than running an incorrectly resampled cabinet.
- Short IRs use direct FIR only; longer IRs use a contiguous mirrored direct FIR head plus a uniform FFT overlap-add frequency-domain delay line for the tail. Head/partition sizes 128/256/512/1024 selected by coefficient count; small IR head rounded up to 4. The first tail block is offset by exactly one partition, so no additional algorithmic delay. The IR's inherent acoustic timing is retained.
- No locks, file I/O or heap allocations in sample processing. FFT calculations occur at internal partition boundaries, so CPU use is bursty rather than strictly constant. The host is kept awake to avoid losing the IR tail. CPU load at high rates and with many instances must be tested in real hosts.
- Input NaN/Inf and very tiny values are sanitized, extreme input clamped at ±1e6. Output not clipped to normal audio range. IEEE precise arithmetic; no fast-math options.

## Local verification performed

The standalone DSP tests were built and executed using GCC on Linux. They compare the real embedded left/right/mono impulse response against the coefficient reference, compare random signal output against a double-precision direct convolution, exercise 16 filter lengths around partition boundaries, and check selected response magnitudes across 10 rates from 8 to 768 kHz. See `TEST_RESULTS.txt`. The selected magnitude comparison is not a full-band guarantee; near Nyquist or deep nulls differences may be larger. A Linux compile of both legacy SDK3 wrappers using the supplied SDK sources also succeeded; these Linux binaries are not distributed. Windows/macOS compilation and native GMPI SDK linkage, SynthEdit hosting, and Mac VST export have not been tested locally. Use GitHub Actions and real-host validation before release.

## Source provenance

The module adapters follow the two user-provided working PhaseRotator source projects: `PhaseRotators_v6_Optimized_Source(2).zip` (SDK3) and `1,6 SE.zip` (native GMPI). `SE15/SDK3_Source.zip` is a subset of the supplied `SynthEdit_SDK-master.zip` containing the SDK3 and shared source trees and original build helper. Existing upstream notices are preserved. `SE16/CMakeLists.txt` is derived from the supplied working native build root and fetches the official GMPI SDK. The universal merge script is extracted unchanged from the supplied CommunityModules source in `newSEfromJeff.zip`. Follow upstream SDK licenses and notices when redistributing binaries.
