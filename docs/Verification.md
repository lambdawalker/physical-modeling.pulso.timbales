# Chispa 1.0.0 · verification

The original Linux x86-64 baseline used GCC 15, DPF 4238e1c and pugl 5e2621d. The tests used a virtual display, dummy audio device and offline bounces. These checks do not cover an acoustic listening session, physical MIDI controllers or a commercial DAW.

## Pulso integration

The Linux VST3 matched the original build at `24a4d7f` sample for sample on a fixed 48 kHz, 113-frame test with all sixteen strokes and a live pressure change. Both VST3 factory loads exposed two classes. The native bus tests measured zero difference from the engine for stereo and Multi. Pedalboard emitted component shutdown warnings on both builds.

A clean recursive clone built both variants without neighboring repositories. The [host test](../Source/tests/host.py) confirmed timing, tuning and matching 113- and 1024-frame renders at 44.1, 48 and 96 kHz. Live pressure, stop, automation and state recall passed at 48 kHz. Both native editors opened in Pedalboard under Xvfb with XFCE settings. The [portable editor test](../Source/tests/portable.cpp) checks rendered surfaces, strike regions, accented labels and four sizes from 780 × 540 through 2080 × 1440, plus the flat view.

### Installers

[GitHub Actions run 50391600285](https://github.com/lambdawalker/physical-modeling.pulso.timbales/actions/runs/50391600285) passed on all three platforms at [3207e54](https://github.com/lambdawalker/physical-modeling.pulso.timbales/commit/3207e5446d2eb62fdcb2c9f4db6a797a54e3cebd). Each runner loaded Chispa and Chispa Multi from a custom folder and exercised standalone audio with dummy devices.

| Platform | Additional checks |
| --- | --- |
| Linux x86-64 | Install the Debian package, load both bundles from the default folder, change the location with debconf and purge while preserving an unrelated file. |
| Windows x64 | Run Setup, verify both installed factories and remove Chispa without deleting another plug-in. |
| macOS | Verify Intel and Apple silicon slices and ad-hoc signatures, mount the DMG and run the included installer. |

The development build produced `chispa-packages` and `chispa-macos-installer`. The publication script ran against a mock GitHub release. The live publish job requires a version tag.

## Original Linux checks

- Pulso Common tests, Art geometry tests, independent header compilation and the strict workspace audit passed.
- Both VST3 bundles loaded through the factory with two classes apiece. The processor check in `Source/tests/buses.cpp` instantiates each native module and checks instrument inputs, group names, routing, cleared buffers and output samples. Each of the 16 mapped notes at sample 317 in a 4096-frame block at 44.1, 48 and 96 kHz matched the engine exactly. Silent chokes, unused pairs and pre-hit samples stayed silent. The two dry buses and the separate stereo room returned audio on the expected channels.
- `Source/tests/engine.cpp` checks exact renders at block sizes 1, 64, 113, 256 and 1024. It also tests CC ordering, choke, overload, panic, rate changes, the velocity response, all presets and each sound control. The minimum normalized difference across the 16 control sweeps exceeded 0.14. This detects changes without rating their musical usefulness.
- Four engines on an AMD Ryzen Threadripper 3970X used around 0.6% of one core combined at idle and 5.8% combined during paired rimshots every 1024 samples at 48 kHz. Each engine holds 269600 bytes in this build, excluding host, MIDI scratch and graphics. These are elapsed-time observations from a short offline test.
- Pedalboard 0.9.26 recognized the stereo instrument. `Source/tests/host.py` checks a 10 ms note offset, matching 113 and 1024 frame renders, CC1 during a tail, immediate stop, tuning changes and actual VST3 state restoration. The host writes parameters to the processor during processing, so the test renders before saving. The DPF wrapper logs redundant activation and outstanding reference warnings during Pedalboard rate changes and teardown. The direct processor test completes without these diagnostics.
- Under Xvfb with XFCE settings and window management, the hosted editor opened at 1040 × 720, closed and reopened at 1300 × 900. Camera drag and the 3D switch changed the captured pixels. Reset restored the original image. The same MIDI bounce before and after had maximum difference zero. Bare Xvfb without desktop settings caused a Pedalboard X11 error opening its own host window. The standalone passed an audio callback smoke test, camera and switch checks, a center hit and preset change. Panel tests include 780 × 540, 1040 × 720, 2080 × 1440 and a letterboxed size.
- `Cascara.wav` is a 9.25 s, 48 kHz stereo render through the stereo VST3 of the original 120 BPM MIDI example. Peak amplitude was 0.370. The score and renderer are in the host test.

## Reference work

The two [Pulpo Audio demos](http://pulpoaudio.pulponet.de/?page_id=176) and the 16 locally gathered timbale-family demonstrations were analyzed as audio only. The ensemble mixes contain recurring components around 190 and 245 Hz. Other instruments can contribute to them. Salsa is a creative interpretation. No recording, sample content or third-party instrument data ships with Chispa.

For the size settings, detect attacks in 5 ms RMS windows on a 24 kHz mono decode and inspect local peaks in a 130 ms Hann window zero-padded to one second. Compare peak ratios and relative level drops independent of recording gain. A 1 Hz display grid does not imply 1 Hz measurement accuracy. The examples below use later passages as a cross-check against earlier gestures. Playing force and articulation are inferred. There are no isolated velocity labels.

| Source and check | Recording observation | Dry model, velocity 110, scatter off |
|---|---|---|
| [Mini](https://www.youtube.com/watch?v=e8NSTcNurMU&t=57s), 57.565 s | 300 Hz with 749 Hz about 5 dB down | Macho open 301 Hz with 752 Hz about 9 dB down |
| [Compact](https://www.youtube.com/watch?v=ei9uqOl_yx0&t=42s), 42.230 s | 187 and 366 Hz, about 5 dB apart | Hembra open 187 and 369 Hz, about 4 dB apart |
| [Standard](https://www.youtube.com/watch?v=EZNYWnRJ_7Q), shell passage | Short attacks with 1510, 2241 and 3540 Hz bands | Macho shell has those three bands and a weaker sustained head response than an open stroke |
| [Large](https://www.youtube.com/watch?v=3kzX7v5_JMg&t=45s), 45.005 and 47.715 s | 125 and 223 Hz, relative drop at 100 ms about 12 and 22 dB | 125 and 223 Hz, drops around 12 and 18 dB |
| [Deep](https://www.youtube.com/watch?v=2Z3RadnEOng&t=127s), 127.475 and 127.935 s | 155 and 119 Hz, upper peaks around 453 and 235 Hz | 155 and 118 Hz with strong lower overtone at 232 Hz on the hembra |

In a dry 20 ms onset window, the Standard macho shell's spectral centroid rose from about 3.65 to 3.72 to 3.86 kHz at velocities 50, 85 and 110. Some recorded shell attacks were brighter, around 5–6 kHz. The model approximates the pitch and damping trends. It does not recreate the recording chain, a player's exact timing or every partial.
