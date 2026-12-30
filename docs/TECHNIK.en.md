# Technical notes

Language: [Deutsch](TECHNIK.md), English

How Raumklang works internally, how it is tested and how to build it. For using it, see the [manual](HANDBUCH.en.md).

## Methods

Three panning methods with automatic selection:

- *VBAP* (Pulkki 1997) for layouts that enclose the listening spot. 2D or 3D is detected. Incomplete domes get virtual speakers whose share is distributed to their neighbours. Width via MDAP.
- *DBAP* (Lossius 2009) for layouts without a central listening spot, extended by speaker orientation. A speaker pointing away from the source contributes less. This makes the donut work: inner ring facing out, outer ring facing in, the audience in between.
- *Ambisonics* up to 3rd order (ACN/SN3D) with an AllRAD decoder and max-rE weighting.

When a speaker is moved during playback, level, delay and panning glide to the new values, without a fade and without emptying the delay lines. Only when the setup itself changes (number of speakers, method) does the engine cross-fade briefly.

## Reverb

Early reflections (8 taps) and a dense reflection cluster (16 taps), followed by a feedback delay network with 16 lines, Hadamard feedback, input diffusion and frequency-dependent damping (separate decay time below 250 Hz). Each feedback loop has its own allpass and the lines are slowly modulated, so the tail becomes dense early and does not flutter on quiet material. Each speaker gets its own decorrelated mix.

## Headphones

There are two ways to choose from. The built-in head model is the structural model after Brown and Duda: interaural time difference, head shadow and pinna echoes that depend on direction and elevation, plus a gentle high-frequency cut from behind. It needs no measured data.

With a SOFA file (AES69, convention SimpleFreeFieldHRIR) Raumklang uses measured head-related transfer functions, for example of a dummy head or your own head. Every speaker, real or virtual, is convolved with the impulse responses of the nearest measured direction for both ears. The convolution runs block by block in the frequency domain (uniformly partitioned, overlap-save) and delays the headphones by 64 samples. Other sample rates in the file are converted when loading. The file is read with [libmysofa](https://github.com/hoene/libmysofa). Two data sets are included in the app: the Neumann KU 100 of TH Köln (Benjamin Bernschütz, 2702 directions) and the KEMAR of the MIT Media Lab (Bill Gardner and Keith Martin, 710 directions).

In *Headphones, free* mode the sources run through 19 virtual directions around the head.

## Directivity and Doppler effect

Every source has a directivity and an orientation. When it points away from the listening spot, the direct sound gets quieter (up to 12 dB) and duller, the reverb send stays the same. The Doppler effect can be switched on per source: the source is delayed by the sound travel time of its distance, so movement changes the pitch, by at most 10 %.

## Output stage

Before the limiter sits a 3D compressor. It measures the loudest output and lowers all speakers by the same amount, so the spatial image stays in place. Then a limiter caps every output at the set ceiling.

## EQ

Sources, single speakers and all speakers together each have six bands, built as state variable filters in double precision. Changes ramp to the new coefficients over 10 ms, so dragging and switching do not click. The EQ of a source sits before panning, reverb send and sub send, the EQ of the speakers before delay, level and compressor.

## Subwoofer and bass management

Every source feeds the subwoofer through its sub send (−∞ by default). The position and distance of the source have no influence on it. The subwoofer gets a low-pass at the crossover frequency (40 to 200 Hz, 80 Hz by default, 4th order Linkwitz-Riley). Without bass management (the default) the main speakers run full range and the subwoofer adds to them. Switched on, the main speakers get the matching high-pass, so the bass only comes from the subwoofer.

## Visualisation

Small sound particles glow between every playing source and its speakers. Their density shows how much energy each speaker receives from the source, depending on gain and level. The reverb appears in its own colour as a soft haze drifting from the sources to the speakers.

## Stability

The audio thread never allocates memory, locks or waits. Layout changes are prepared outside the audio thread and taken over without interruption. All input (including NaN and infinity from faulty plugins) is caught. Project files are written atomically and fully validated when loaded. SOFA files are loaded and checked outside the audio thread; an unusable file gives a message, and the head model plays until then.

## Tests

Every pull request and every change on `main` runs in CI:

- unit tests for geometry, all panning methods, reverb, headphone playback (head model and convolution with measured HRTFs) and engine
- a test checking that the audio thread does not allocate or free memory
- stress tests with concurrent audio and UI threads, random layouts, block sizes, sample rates and nonsensical values
- the same tests under AddressSanitizer and UndefinedBehaviorSanitizer, and the multithreaded tests under ThreadSanitizer as well
- 5 minutes of fuzzing the engine with libFuzzer
- tests of the project file and of SOFA files with damaged and manipulated data
- a host stress test of both plugins (channel counts, automation from a second thread, damaged states, editors)
- [pluginval](https://github.com/Tracktion/pluginval) at strictness 10 on macOS, Windows and Linux, plus `auval` for the Audio Units

On top of that come listening tests on real setups, most recently with twelve speakers in a ring.

## Building

Requirements: CMake 3.22 or later, a C++20 compiler (Xcode 15, Visual Studio 2022, GCC 12 or Clang 15). JUCE and libmysofa are fetched automatically during configuration.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release
```

On Linux, JUCE needs some development packages. The list for Ubuntu 24.04 is `LINUX_DEPS` in [`.github/workflows/ci.yml`](../.github/workflows/ci.yml).

Engine and tests only, without JUCE: `-DRK_BUILD_APP=OFF -DRK_BUILD_PLUGINS=OFF`. With sanitizers: `-DRK_SANITIZE=address,undefined` or `-DRK_SANITIZE=thread`.

With the environment variable `RAUMKLANG_TESTRAUM=1` the app starts with a simulated room and microphone, so the calibration can be tried without speakers.

Folders:

| Folder | Contents |
|---|---|
| `core/` | Engine without dependencies: layouts, panning, reverb, headphone rendering, output stage |
| `shared/` | UI and project file, shared by app and plugins |
| `app/` | Standalone app |
| `plugins/` | *Raumklang Quelle* and *Raumklang Return* |
| `tests/` | Unit, stress and fuzz tests of the engine |
| `ios/` | iPhone app *Raumklang Messen* |
| `packaging/` | Installers, icons and signing |

## References

- V. Pulkki: *Virtual Sound Source Positioning Using Vector Base Amplitude Panning*. J. Audio Eng. Soc. 45(6), 1997 (VBAP)
- V. Pulkki: *Uniform Spreading of Amplitude Panned Virtual Sources*. IEEE WASPAA, 1999 (MDAP)
- T. Lossius, P. Baltazar, T. de la Hogue: *DBAP – Distance-Based Amplitude Panning*. ICMC, 2009
- F. Zotter, M. Frank: *All-Round Ambisonic Panning and Decoding*. J. Audio Eng. Soc. 60(10), 2012 (AllRAD)
- J. Daniel: *Représentation de champs acoustiques, application à la transmission et à la reproduction de scènes sonores complexes dans un contexte multimédia*. PhD thesis, Université Paris 6, 2001 (max-rE)
- J.-M. Jot, A. Chaigne: *Digital Delay Networks for Designing Artificial Reverberators*. 90th AES Convention, 1991 (FDN)
- C. P. Brown, R. O. Duda: *A Structural Model for Binaural Sound Synthesis*. IEEE Trans. Speech and Audio Processing 6(5), 1998
- AES69-2022: *AES standard for file exchange, Spatial acoustic data file format* (SOFA)
