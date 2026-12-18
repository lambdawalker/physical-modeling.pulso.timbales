# Chispa

Chispa is a physically modeled pair of timbales for Linux x86-64. The larger hembra sits on the left and the higher macho on the right. Every sound comes from the stick contact, head, hoop and metal shell. No samples or network access are required.

[Listen to the demo](Demos/Cascara.wav) · [Use its MIDI](Demos/Cascara.mid) · [Model and controls](docs/Model.md) · [Verification](docs/Verification.md)

![Chispa showing the Large pair, sound controls, strike pads and piano](Screenshots/Chispa.png)

## Play

From a fresh checkout, [build Chispa](#build-from-source) and run `./Source/standalone/out/Chispa` for a mouse and computer-keyboard audition. In the packaged Linux archive, run `./Linux/Chispa`. For MIDI and automation, open **Chispa** as an instrument in a VST3 host. The bundles are in `bin/` in a local build or `VST3/` in the Linux archive. Copy the entire desired .vst3 directory into a scanned location such as `~/.vst3/` and rescan. The standalone uses SDL2. Both editors use X11 and Cairo.

Start with **Q** or MIDI **36**. Listen to the free ring. Tap **T** on the shell, then **F** across the head and hoop. Try **T T Q T / U T A F** as even eighth notes. Stop the ringing macho with **K**, or stop everything including reflections with **Space** or note **35**. In a host that reserves keyboard shortcuts use the pads, piano or MIDI input.

| Stroke | Hembra | Macho | What to listen for |
|---|---|---|---|
| Open | Q · 36 | A · 44 | Ring with adjustable impact position |
| Center | W · 37 | S · 45 | Strong central tone |
| Edge | E · 38 | D · 46 | More upper partials |
| Rimshot | R · 39 | F · 47 | Head and hoop together |
| Cáscara | T · 40 | G · 48 | Shaft on the shell |
| Rim | Y · 41 | H · 49 | Metal hoop alone with light head bleed |
| Muted | U · 42 | J · 50 | Strike with the hand resting on the head |
| Choke | I · 43 | K · 51 | Rapid damping without an attack |

## Move around the pair

Drag in the [3D view](Screenshots/Orbit.png) to orbit and tilt. Use the mouse wheel or the − and + buttons to zoom. Reset view restores the camera. **Sticks** and **Vibration** independently toggle the [strike animation](Screenshots/Strike.png). **3D** switches to the lower-cost flat view. Camera and animation settings are local to the window. They never change sound or panning.

Click the drawn head, lip, hoop face or shell. Right-click the drum for a muted strike. Drag the piano horizontally to scroll, or click a marked key. Drag sliders horizontally and knobs vertically. Right-click an individual control to restore its factory value. The header buttons recall complete settings. Edits are saved as parameters by the host. Standalone starts on Large each launch.

- All MIDI channels share the pair. Velocity sets energy and contact hardness. Notes 65 and 66 also play the high and low open strokes. Middle C (60) plays the low open stroke.
- CC1 adds live pressure to both heads. The higher of CC1 and the Pressure knob wins. Release both to let any remaining vibration ring. CC20 sets the next open stroke's position until the Position control moves. CC121 clears these overrides.
- These are one-shots. Note-off, zero-velocity note-on, sustain and transport changes leave the tails alone. CC120 and CC123 stop both drums and clear the room. A host reset or sample-rate change starts a fresh engine.
- **Chispa Multi** has three stereo buses in order, Hembra dry, Macho dry and Room wet. Enable all three returns in the host. A host that only plays the first bus will only hear the hembra. The regular stereo build mixes all three.

## Build from source

Use GNU Make, a C++20 compiler, pkg-config, X11 and Cairo development packages. Install SDL2 development headers for standalone. With the dependencies available locally the binaries run offline.

```sh
git clone --recurse-submodules https://github.com/lambdawalker/physical-modeling.timbales.git Chispa
cd Chispa
make -C Source -j4 vst3
make -C Source -j4 MULTI=1 vst3
Source/standalone/build.sh
scripts/test.sh
# Optional hosted checks with pedalboard, numpy and mido
python3 Source/tests/host.py bin/Chispa.vst3 --demo
scripts/package.sh
```

For an existing checkout, run `git submodule update --init --recursive` before building. The standalone executable builds into `Source/standalone/out/`. The package script puts a local archive in `dist/`. It does not install or publish anything. Remove only the two named bundles to uninstall. No plugin-specific files are written to user settings.

DPF and its pugl submodule are pinned. The build uses Pulso Common and Art headers from adjacent development checkouts when available, with the required headers and notices also in `Source/vendor/` for independent builds. A software renderer projects the 3D mesh into a per-window depth buffer. Both editors use that same geometry for picking. No GPU renderer is needed.
