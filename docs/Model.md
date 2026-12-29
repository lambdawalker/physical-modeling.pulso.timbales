# Sound and controls

[Design brief](Brief.md) · [Player map](../README.md) · [Measurements](Verification.md)

Each strike produces a finite normalized half-sine pulse, a short seeded noise band and a small transient increase in tension. The contact location projects onto circular membrane modes with signed Bessel weights. Each drum has 18 persistent head modes and 14 steel and hoop modes. A weak one-way path carries head motion into the shell. The shell moves the head through the initial impact weights. There is no feedback between drums. The model estimates close pickup and places the two signals using equal-power pans. A four-line room receives both voices before pan. The master drives a soft knee above 0.75 peak per output. Summing Multi after limiting can differ from stereo at high levels.

Repeated strikes add energy to the same resonators. Four contact slots per drum rotate, replacing only the oldest contact if all are busy. A muted stroke damps the head until another head stroke. Choke cancels contact and raises loss. It leaves the room and other drum audible. Tails retire after 3.5 seconds without a new impact. The room can continue for four seconds after its last input. No block lookahead, file access or allocation is required in render.

## Open head response

To hear the [Large pair retune](Verification.md#large-pair-retune), play MIDI 36 (hembra) and 44 (macho) at velocities 43, 85 and 113. The factory heads settle at **114 Hz and 200 Hz**. Listen for a short stick knock, a small downward pitch glide on the hembra and a steadier note on the macho. The second strong resonances sit near 1.91 and 1.97 times the respective tunings.

- The first contact sets a smooth velocity gain for the strike and its rebounds. The hembra loses more energy when its lowest mode is moving strongly. Light taps retain a larger fraction of their attack level into the tail.
- Four brief stick resonances shape the attack. A head strike transfers some energy to the steel modes and spreads the rest of the bearing-edge sound across two damped bands centered at 1.48 and 3.85 kHz. Direct rim and wall hits still excite individual metal modes.
- The initial tension rise depends on the impulse and head tension. The hembra relaxes over roughly 45 ms and the macho over 34 ms. The upper modes bend less than the lowest mode.
- The air column follows the fundamental with a time constant of about 4 ms on the hembra and 4.7 ms on the macho. Repeated hits add to the sound already in motion.

Large and Salsa share the same shell model, so both gain this response. Salsa keeps its 162/244 Hz tuning. Existing sessions retain saved pitch and decay values, but the timbre of these shells changes. Mini, Compact, Standard and Deep keep their previous response.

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
| Large, initial | 0 | 15 / 14 | 114 / 200 | .80 / .42 |
| Deep | 4 | 16 / 15 | 118 / 155 | .78 / .74 |
| Salsa | 0 | 15 / 14 | 162 / 244 | .63 / .49 |

## Host contract

Indices are zero-based product parameters in `Source/Controls.hpp`. DPF may expose extra MIDI and system entries in a host. The first value in a pair belongs to the hembra. Continuous live controls use approximately 5 ms smoothing. Tuning and decay coefficients update every 16 samples while preserving oscillator state. Velocity, position and stick properties are sampled per impact. The test suite changes every input individually against the same overlapping two-drum performance.

| ID | Symbol | Range | Default | Effect and check |
|---|---|---|---|---|
| 0, 4 | hembra_hz, macho_hz | 90–320, 130–460 Hz | 114, 200 | Live head pitch, check the settled peak |
| 1, 5 | hembra_decay, macho_decay | .18–2 s | .80, .42 | Nominal decay scaled by each mode's lifetime, before impact losses and hand pressure |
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
