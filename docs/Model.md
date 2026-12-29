# Sound and controls

[Design brief](Brief.md) · [Player map](../README.md) · [Measurements](Verification.md)

Each strike produces a finite normalized half-sine pulse, a short seeded noise band and a small transient increase in tension. The contact location projects onto circular membrane modes with signed Bessel weights. Each drum has 18 persistent head modes and 14 steel and hoop modes. A weak one-way path carries head motion into the shell. The shell moves the head through the initial impact weights. There is no feedback between drums. The model estimates close pickup and places the two signals using equal-power pans. A four-line room receives both voices before pan. The master drives a soft knee above 0.75 peak per output. Summing Multi after limiting can differ from stereo at high levels.

Repeated strikes add energy to the same resonators. Four contact slots per drum rotate, replacing only the oldest contact if all are busy. A muted stroke damps the head until another head stroke. Choke cancels contact and raises loss. It leaves the room and other drum audible. Tails retire after 3.5 seconds without a new impact. The room can continue for four seconds after its last input. No block lookahead, file access or allocation is required in render.

## Open head response

The [open-stroke measurements](Verification.md#open-stroke-comparison) informed four parts of the model. The fit uses the same physical inputs for factory strokes and custom executions. It changes the sound of existing sessions while preserving the stored controls, MIDI notes and tunings.

- Quiet head contacts have more weight. The first impact sets a smooth velocity gain that also scales the stick's rebounds. The rim and shell keep their own force response.
- A head impact excites three short stick resonances and transfers energy to the existing steel modes through the bearing edge. Stick mass, diameter and flex shift the contact frequencies. Hardness and strike radius affect brightness. The upper membrane modes also ring longer.
- The initial rise in tension depends on the incoming impulse and the estimated head tension. Lower, looser heads bend more. On the Large pair, the hembra relaxes over roughly 48 ms and the macho over 35 ms. The upper modes bend less than the lowest mode. The other pairs retain a 28 ms time constant.
- The air column follows the fundamental over about 11 ms on the Large hembra and 16 ms on the Large macho. The other pairs use 17 ms. Both components of its vibration follow the head through tuning and damping changes. Repeated hits add to the sound already in motion.

On the Large pair, play MIDI 36 and 44 with Room and Scatter at zero to compare the open heads. The factory hembra starts at 118.5 Hz. Its second ring sits near 1.90 times the tuning and the higher modes continue after the attack. The macho stays at 205 Hz with a stronger second ring near 2.06 times the tuning. The modes follow the pitch and decay controls, including values restored from saved sessions.

The three reference sets use different tunings. For a closer pitch match, try 131/199 Hz for set 1, 111/195 Hz for set 2 or 113/219 Hz for set 3 (hembra/macho). These are approximate settled pitches. The [benchmark](../benchmark/index.html) plays one factory pair against all three sets.

The recordings were used only for measurement. Every contact and resonance is synthesized in the audio engine.

## Shared body and contact controls

With **Sympathetic** active, a hit can excite the opposite drum. In [Chispa Multi](../README.md#chispa-multi-routing), choose By instrument and listen on pair 2 while hitting the hembra. Turn off the room and compare with Sympathetic disabled. Turn **Persistence** off separately to hear a new strike reset the struck resonators. Use the **Bodies** pad for a live damper on one drum.

Both drums use the same microphone settings but retain separate signals. The [Model + I/O controls](../README.md#modeling-and-capture) extend the original parameter set documented below.

## Pair settings

Frequencies are synthesis targets based on recurring spectral peaks. They are not universal tunings for a given size. The model uses the selected shell dimensions and peak families independently of the head tuning. The Salsa setting uses the Large shell with a higher tuning and a brighter stick.

| Button | Stored shell ID | Diameters, low / high in inches | Head Hz | Nominal decay, seconds |
|---|---|---|---|---|
| Mini | 1 | 10.25 / 9.25 | 234 / 300 | .38 / .25 |
| Compact | 2 | 13 / 12 | 187 / 253 | .68 / .55 |
| Standard | 3 | 14 / 13 | 135 / 202 | .63 / .51 |
| Large, initial | 0 | 15 / 14 | 125 / 223 | .71 / .45 |
| Deep | 4 | 16 / 15 | 118 / 155 | .78 / .74 |
| Salsa | 0 | 15 / 14 | 162 / 244 | .63 / .49 |

## Host contract

Indices are zero-based product parameters in `Source/Controls.hpp`. DPF may expose extra MIDI and system entries in a host. The first value in a pair belongs to the hembra. Continuous live controls use approximately 5 ms smoothing. Tuning and decay coefficients update every 16 samples while preserving oscillator state. Velocity, position and stick properties are sampled per impact. The test suite changes every input individually against the same overlapping two-drum performance.

| ID | Symbol | Range | Default | Effect and check |
|---|---|---|---|---|
| 0, 4 | hembra_hz, macho_hz | 90–320, 130–460 Hz | 125, 223 | Live head pitch, check dominant peak |
| 1, 5 | hembra_decay, macho_decay | .18–2 s | .71, .45 | Live natural T60 of lowest mode, before early loss or hand pressure |
| 2, 6 | hembra_level, macho_level | 0–150% | 100 | Live direct level and room feed, silence at zero after smoothing and room decay |
| 3, 7 | hembra_pan, macho_pan | −100–100% | −32, 32 | Live dry stereo position, isolate channels at endpoints |
| 8 | hardness | 0–100% | 64 | Shorter pulse and stronger high frequencies on next strike |
| 9 | position | 0–100% | 51 | Open stroke aim from 4 to 88% head radius, compare center and edge |
| 10 | scatter | 0–100% | 26 | Variation samples the bounded interval around the next open position, or the stroke radius on other hits. Depth scales the full range and also varies the steel mode balance. Zero removes scatter |
| 11 | pressure | 0–100% | 0 | Live hand loss, compare mid-tail CC1 with free decay |
| 12 | shell | 0–150% | 100 | Live shell pickup, compare metallic part of cáscara |
| 13 | room | 0–100% | 16 | Live send, listen to delayed wet bus alone |
| 14 | master | −36–6 dB | −3 | Live output gain before limiting |
| 15 | pair | 0–4 | 0 | Live discrete shell and partial family. Host changes preserve all other parameters. The preset picker replaces the whole patch |
| 16, 17 | hembra_hit, macho_hit | 0–16777215 | 0 | Hidden outputs only. Sequence, radius, velocity and stroke for editor feedback |
| 18–32 | sound parameter symbols with `_cc` suffix | 0–120 | 0 | Hidden input for each knob. Zero restores factory routing. Other values store CC number plus one |

MIDI events use sample offsets. For up to 512 incoming events, ordinary CCs at a given frame precede notes with otherwise stable order. Larger blocks preserve incoming order and expect time-sorted host events. Random streams are deterministic per drum and restart on reset. Host state stores the sound parameters and CC assignments, excluding room memory, tails, temporary controllers and strike history. The standalone queues 128 mouse and keyboard strikes between callbacks. When saturated it drops new attacks and preserves panic.
