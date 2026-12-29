# Chispa verification

## Large pair retune

The [revised open heads](Model.md#open-head-response) were compared with [6e07be4](https://github.com/lambdawalker/physical-modeling.pulso.timbales/commit/6e07be45a5f7f15e806a5dedb99c3b03071b6d3b) using the [Pulso listening previews](https://github.com/lambdawalker/physical-modeling.pulso/tree/c5d233cec55bf538e27dd6a3138103e1bcac729b/tools/pages/listening). These MP3s contain 54 recorded strokes across three sets, two drums, three velocities (43, 85, 113) and three takes. This is an approximate listening comparison. The published benchmark and the earlier WAV measurements below refer to previous builds.

| Mean error over six drum and set combinations | Before | Retuned |
|---|---:|---:|
| Overall distance | 0.19845 | 0.17260 |
| Spectrum | 0.29435 | 0.24962 |
| Envelope | 0.11698 | 0.11661 |
| Relative dynamics, dB | 1.240 | 0.837 |

Lower is closer. Four combinations improved. The highest-tuned hembra (set 1) and macho (set 3) are further from the new factory pitches. Use the tunings in the [model notes](Model.md#open-head-response) to follow a specific kit.

Both Linux VST3 builds used the Large defaults and the [Pulso benchmark host and scoring functions](https://github.com/lambdawalker/physical-modeling.pulso/tree/c5d233cec55bf538e27dd6a3138103e1bcac729b/tools/benchmark) at 48 kHz with 256-frame blocks. The reference clips were decoded to stereo, split at gaps longer than 150 ms below 0.1% of peak 1 ms power, and aligned with onset at 100 ms in two-second windows. Each set and drum received equal weight.

The [host test](../Source/tests/host.py) measures attack and settled pitches separately at 44.1, 48 and 96 kHz. It also checks that the steel stays audible without a single narrow resonance dominating the tail. The [engine test](../Source/tests/engine.cpp) checks increasing impulse at all 127 nonzero MIDI velocities and extra relative sustain on light hembra taps.

The [demo](../Demos/Cascara.wav) uses the same [MIDI performance](../Demos/Cascara.mid) as before. The new 48 kHz stereo render peaks at 0.560 with no post-processing.

## Open stroke comparison

The [head response](Model.md#open-head-response) was measured against three sets of isolated timbales from the Pulso recordings service. The verified open strokes are MIDI 48 and 60 in the recordings and 36 and 44 in Chispa. The comparison covers ten velocities from 1 to 127 in steps of 14. Takes 1 and 2 provided 120 examples for fitting. Take 3 provided 60 comparisons, including the check of the final air response. In 46 of those 60 comparisons the first 100 ms correlated above 0.99 with an earlier take at the same velocity after onset alignment. This measures agreement with one library. The takes provide limited evidence about new players and recording conditions.

The table gives mean absolute errors across 30 comparisons per drum. Lower is closer. Both Linux VST3s used the initial Large pair, default mic and playing settings, a fresh reset for each hit and 256-frame blocks at 48 kHz in Pedalboard 0.9.26. The baseline is [19b1507](https://github.com/lambdawalker/physical-modeling.pulso.timbales/commit/19b1507feb0ab6718a82a102f5f36d48d973fb8c).

| Drum and build | Velocity response, dB | Attack band, dB | Tail level, dB | Pitch bend, percentage points |
|---|---:|---:|---:|---:|
| Hembra, baseline | 7.36 | 19.23 | 3.97 | 7.88 |
| Hembra, revised | 2.13 | 1.40 | 3.20 | 4.14 |
| Macho, baseline | 7.94 | 12.67 | 3.59 | 1.18 |
| Macho, revised | 3.10 | 1.13 | 3.19 | 1.11 |

The [comparison script](../Source/tests/measure_open.py) averages the stereo channels and aligns each hit at 1% of its peak after note-on. It measures the first 25 ms relative to velocity 127 for each drum and set. The attack band is the share of spectral power from 1 to 6 kHz in that window. The tail level compares the RMS at 200–225 ms with the attack. Pitch bend measures the percentage rise of the fundamental at 0–26 ms relative to 140–240 ms using Hann windows and a 1 Hz spectral grid. The estimator searches 90–159 Hz for the hembra and 170–259 Hz for the macho so a strong overtone cannot take the place of the fundamental.

The hembra still bends less than the second set on loud hits. In the macho comparison, the second set's pitch bend error increased from 0.54 to 0.99 percentage points. The second and third sets also have a flatter velocity response than Chispa. The reference mic processing and room contribution are unknown. These figures describe open strokes only.

To repeat the comparison, keep the private 48 kHz stereo 24-bit PCM files outside the checkout. Use filenames such as `s1-48-113-3.wav` for set 1, note 48, velocity 113, take 3 with note-on at 100 ms.

```sh
uv run Source/tests/measure_open.py "bin/Chispa-$(cat VERSION).vst3" /path/to/local/export --take 3
```

The native engine, execution, bus and portable editor tests passed on Linux. The stereo and Multi bus checks reported zero sample error. The hosted test checks the MIDI offset relative to a frame-zero hit so the default microphone's propagation time cancels. At 48 kHz both builds had a 33-sample delay. Timing, tuning and block comparisons passed at 44.1, 48 and 96 kHz. Pressure, stop, automation and state recall passed at 48 kHz. Pedalboard still logged DPF activation and shutdown warnings. The [earlier demo](https://github.com/lambdawalker/physical-modeling.pulso.timbales/blob/6e07be45a5f7f15e806a5dedb99c3b03071b6d3b/Demos/Cascara.wav) peaked at 0.330.

## Original 1.0.0 baseline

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
