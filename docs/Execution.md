# Physical execution profiles

Chispa resolves every played key to a timbale and a physical profile. The drum receives surface contact, stick geometry and motion; it does not receive a technique name. Open, Center, Edge, Rimshot, Cáscara, Rim, Muted and Choke are starting configurations in the profile bank.

| Physical quantity | Canonical owner |
| --- | --- |
| Strike surface, X/Y and rotated variation area | Execution profile |
| Incoming/fixed velocity and variation | Execution profile |
| Tip/shoulder/shaft contact, stick angle and variation | Execution profile |
| Tangential motion, follow-through and withdrawal | Execution profile |
| Damping hand position/area, pressure and closing/release | Execution profile |
| Stick hardness, mass, diameter, flex, friction and restitution | Shared stick |
| Pair geometry, head tuning/decay, levels, pan and shell pickup | Instrument |
| Player, independent auxiliary pad, microphones, FX and room | Common Studio / recording |

The released Open position, Position scatter and Hand pressure parameters are hidden compatibility slots. Their authored values are imported into unsaved canonical recipes. The legacy Room send and room stage are retired; Common's recording panel owns room processing. Common's former generic mass, diameter, angle, contact-duration, rebound and material overlays are also reserved and hidden because the physical stick and instrument own those quantities. Their synthetic response multipliers are not retained. Tuning, decay, level, pan, material and pickup variation remain attached to their shared controls.

Common Player is an optional shared performer layer over the authored per-key recipe. Disable its hand/style humanization to use the exact authored profile behavior, including only that profile's chosen variation.

## Sound generation

Head contact projects onto the circular membrane's radial and angular modes. The finite stick footprint determines how much of a near-edge strike reaches the hoop. Moving around the rim or shell changes the corresponding wall modes. Rim/head overlap varies continuously with the contact geometry. There is no technique-specific gain table, spectral multiplier, forced double hit or separate muted-sound branch.

Compression time follows hardness, velocity, mass, diameter, flex and the selected portion of the stick. Common's bounded contact resolver uses restitution, friction, tangential motion and player acceleration to determine later contacts, with at most eight contacts in 120 ms. Every contact deposits a new pulse at its reached position. A rebound profile therefore does not guarantee an exact number of repeats. Use explicit MIDI notes for exact timing.

The active damping hand follows the profile's closing and release equation from the current pressure. Its footprint determines modal loss. Choke is a pressure-only action that cancels future stick contacts and closes the same damping hand; it is not an instantaneous global reset. CC1 smoothly takes over the active hand until the next strike. Stop/Space and all-sounds-off still reset the complete instrument immediately.

Live strike displacement uses CC102/103 with the profile's MIDI controller mode. The old CC20 radius shortcut and retired variation CC mappings are inactive; recalled hidden mappings cannot intercept CC1 or override saved profile positions.

These are bounded musical approximations rather than measured finite-element models. The profile graph samples the same C++ pressure function used by the audio engine.

## Editing and audition

Ctrl-click a piano key, touch-hold it in HTML, or choose Edit key profile in native UI. Both editors use Common's descriptor-driven presentation over the same C++ draft. Groups are Strike position, Stick contact, Stick motion, Hand / closing and Release.

- Shared edits update every assignment to the profile. The affected assignment list includes layouts, notes and timbales.
- Copy for key allocates an unused user profile and changes only the selected binding. Eight factory profiles leave eight user slots. Authored legacy slots and names remain occupied.
- New layout copies all resolved bindings into one of eight user layouts. Factory layout IDs and existing key overrides retain their identities.
- Editing, map dragging and audition do not write the bank. Save validates names and capacity before any writes. Cancel, Escape and closing discard the draft.
- Velocity uses From MIDI / Fixed. Disabled motion, closing and release controls keep their stored values. Value and variation share concentric controls, with independent typed readouts.
- Position maps and 3D placement edit the same draft. Clicking the assigned instrument places and auditions the draft; dragging adjusts the position without repeating the strike. Right-click also auditions. Middle-drag and scrolling retain camera orbit and zoom without sounding a note.
- S1, S2 and S3 select Head, Rim and Shell, with descriptive tooltips. The surface outline toggle switches between a physical view and the normalized coordinate chart without changing the independent ellipse/rectangle variation setting or any saved values. Head is circular, Rim is an annulus scaled to the selected timbale, and Shell is an unwrapped rectangle.

The rim annulus uses the same angular orientation as the 3D rim. Its radial coordinate is a schematic view of the existing lower-face-to-rolled-lip coordinate: high Y approaches the inner edge beside the head. It does not remap DSP contact positions. The shell chart unwraps its angle horizontally and height vertically. These presentation changes preserve existing parameter IDs, profile values and sound recall.

The small audition map beside the HTML piano and direct native 3D taps are transient playing inputs. Its local X/Y variation, rotation and ellipse/rectangle choice affect those auditions on the selected timbale; they do not change saved profiles or MIDI-key playback. The area starts at zero variation. Surface MIDI recording stores the requested map position, not random samples from the audition area.

The native main view uses direct instrument taps and a read-only profile summary; it does not expose a separate main 2D map. Its canonical execution editor provides the same physical surface chart as HTML.

## Pair microphones

Both timbales share one pair of recording capsules. Their source positions and common pickup envelope now follow the selected pair's diameters and depth. The 3D microphones use those same centimetre coordinates, including Art's body-centre offset and axis scales; changing the selected timbale does not move a shared capsule.

Fresh primary A pickups start at 65° elevation above the heads. This changes the fresh spatial recording sound intentionally. Saved elevation values, including an authored 0° side placement, remain unchanged on recall and reactivation; microphone B keeps its existing default. Correcting the old fixed pair geometry also changes spatial sound paths in recalled projects, while preserving all stored parameter values.

Fresh and reset camera views frame the drum bodies and active microphone capsules. Existing camera poses remain intact when restoring them or changing a pair; the camera adjustment does not move a microphone or alter audio.

## Compatibility

All released parameter indices remain reserved, including the original execution library, output meters, MIDI assignments, Common recording parameters and Common model parameters. The canonical profile bank starts after the released Common model fields. Shared stick additions follow that bank.

Canonical fields store `value + 1`; raw zero means unauthored. Unsaved recipes derive from their physical defaults plus authored legacy gesture/position/variation/pressure/release values. Saving writes every canonical field, so later changes to retired parameters cannot override the profile. Existing profile names and custom-slot occupancy are retained. The original layout maps remain valid.

The standalone application uses Common's `LocalExecution` storage. It imports the original `execution-v1.txt` map when no v2 file exists and stores the legacy map plus canonical bank in `execution-v2.txt`. The versioned file is completely validated before applying changes; truncation, invalid ranges and trailing data are rejected without overwriting the rejected file. Packed names and fractional material settings round-trip exactly. Hosts and WAM serialize appended parameters normally. Imported room impulse files retain the existing state path.

**Old projects retain their parameter identities but sound recall changes.** Recipe multipliers, separate mute behavior and the legacy room stage have been removed. Keep the previous plug-in version when exact historical audio is required.

## Native / HTML parity

| Workflow | HTML location |
| --- | --- |
| Timbale pair and shared construction | Pair selector, Body |
| Shared implement properties | Stick |
| Timbale levels/pan and shell pickup | Mix |
| Native physical execution draft | Execution editor / Ctrl-click key |
| Common body, player, outputs and analysis | Studio, Player, Outputs, Inspect |
| Mic placement, polar graph and FX | Microphones, Recording, FX, Room, Compare |
| Factory pair library | Library |
| Controller assignment and surface MIDI recording | MIDI and knob CC badges |
| Scene orbit/pan/zoom, sticks and vibration | Stage controls |

Chispa has no native step sequencer, so it exposes no synthetic Steps panel. Surface MIDI export records the local audition and scene strokes; recording host MIDI remains the host's workflow. Internal fields, meters, key storage and retired controls remain outside ordinary controls and search. Search matches current/all-timbale names and categories, with owner labels for all-slot matches.

Common presentation, physical contact helpers and CI are pinned to `d16fb624296476c43482c887ecaa36c548f84f6b` ([Common #30](https://github.com/lambdawalker/physical-modeling.pulso.common/pull/30)). This is a development dependency pin; no release is implied.

## Verification

`Source/tests/engine.cpp` checks block/sample-rate deterministic audio, MIDI ordering, state controls and native interactions. `Source/tests/execution.cpp` checks physical surface geometry, transient-map isolation, shared saves, copies, layouts, migration ownership, bounded physical response, hand damping, fixed/MIDI velocity and atomic standalone recall. `Source/tests/portable.cpp` checks native scene placement/audition, camera navigation, rendering, glyphs, picking and scaled layouts. `web/test-schema.mjs` drives the actual compiled Wasm editor's picker and validates audition messages against the edited draft without host writes.

Run `scripts/test.sh` after building the native plug-ins. Build browser assets with `scripts/web.sh`, then run `node web/test-layout.cjs dist/web/Chispa` for real native-backed desktop/mobile editor checks. Device listening and DAW integration remain release checks.
