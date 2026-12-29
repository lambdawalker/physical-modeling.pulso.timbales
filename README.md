# Chispa

[HTML benchmark](benchmark/index.html) · [Sound measurements](benchmark/README.md) · [MIDI and profile mapping](benchmark/cases.json)

**Download Chispa** · [Windows x64 (.exe)](https://lambdawalker.github.io/physical-modeling.pulso/download/Chispa/windows/) · [macOS universal (.dmg)](https://lambdawalker.github.io/physical-modeling.pulso/download/Chispa/macos/) · [Debian / Ubuntu amd64 (.deb)](https://lambdawalker.github.io/physical-modeling.pulso/download/Chispa/linux/)

The current development build uses canonical physical execution profiles and shared native/HTML editors. See [Execution ownership and migration](docs/Execution.md) for parameter compatibility, changed sound recall and editing workflows.

**[▶ Play Chispa in your browser](https://lambdawalker.github.io/physical-modeling.pulso.timbales/play/)** · [Download desktop plug-ins](https://github.com/lambdawalker/physical-modeling.pulso.timbales/releases/latest)

[Open the Chispa guide](https://lambdawalker.github.io/physical-modeling.pulso.timbales/) · [All Pulso instruments](https://lambdawalker.github.io/physical-modeling.pulso/)

Chispa is a physically modeled pair of timbales for Linux, Windows and macOS. The larger hembra sits on the left and the higher macho on the right. Every sound comes from the stick contact, head, hoop and metal shell. No samples or network access are required.

[Listen to the demo](Demos/Cascara.wav) · [Use its MIDI](Demos/Cascara.mid) · [Model and controls](docs/Model.md) · [Verification](docs/Verification.md)

![Chispa showing the Large pair, sound controls, strike pads and piano](Screenshots/Chispa.png)

[Model + I/O and output pairs](#modeling-and-capture) · [Pulso feature guide](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/roadmap.md)

## Microphones, effects and 3D navigation

Open **Mic + FX** in the upper left of the viewport. The two microphones share one setup across the instrument. It starts on Neutral, with distance at 24 cm and angle at zero.

- **Dynamic** emphasizes the impact and body of a hit.
- **Condenser** brings out the first edge and high-frequency detail.
- **Ribbon** rounds the attack and adds warmth at close range.

Start at the same distance and angle when comparing models. Turn a knob by dragging vertically or click its number, type a value and press Enter. Use **Bypass FX** to compare processing while keeping the mic and the existing room sound.

Low cut, tone and compression operate on each source with shared settings. Reverb adds a stereo tail with adjustable decay. Echo has time in milliseconds and feedback. Both returns start at zero. In either split mode, listen to the Room output for the returns. The new controls are available for host automation.

In 3D, drag the middle mouse button to orbit, hold Shift while dragging it to pan, and use Ctrl with the middle button or the wheel to zoom. Home resets the view when the editor has keyboard focus. Left and right buttons retain the playing gestures.

### Virtual studio

**Mics** gives each selected source two microphone paths. On paired engines the controls apply to both channels. A starts on Classic and B starts off. With Radiation enabled, Classic A uses an omnidirectional reference. For placement, select Omni, Cardioid, Supercardioid or Figure 8. The model controls the capsule color independently. Start with Cardioid at 24 cm and a 0° angle. Drag the polar plot horizontally for azimuth and vertically for elevation. Shift-drag changes the distance. These edits move the capsule in the 3D view. Orbiting the camera never changes the mix.

- Azimuth 0° faces the player. Positive angles move right. Elevation +90° is above the source. Angle rotates the capsule off axis. Face away reverses the aim. On the 2D plot the bright dot shows placement and amber indicates negative polarity. In the 3D overlay amber identifies A, teal identifies B and lavender indicates reversed polarity.
- Select a pickup pattern on B to enable the second mic. Try a close dynamic and a more distant ribbon. Mute either channel to hear the other. Flip B changes polarity. With two physical patterns, Align delays each earlier path to the corresponding later arrival. The pair feeds the existing source pan and bus.
- **Shape** controls attack and sustain, drive, a peaking EQ with adjustable frequency and Q, compression and a stereo-linked sample peak limiter. The limiter is off at 0 dB. A negative ceiling enables it. The input compressor is the same control as on Strip.
- **Space** selects Booth, Wood, Stone or Hall. Raise Early for the first wall reflections and IR mix for the later synthetic stereo response. Reverb adds a separate diffuse tail. Set Echo above zero, then choose Free for milliseconds or a tempo division. T means triplet and D means dotted. The clock follows host tempo when available, then the internal tempo or 120 BPM. Bypass FX leaves the microphones and original instrument ambience active.
- **Compare** switches between two editor memories for the current source and shared effects. Switch to B, edit, then click A to return. Copy overwrites the other memory. Level match uses a smoothed RMS estimate for each source before the room returns. It cannot match a muted mic or compensate for a deep polar null. Allow several hits to settle.
- Save and load three user slots separately for All, Mics, Inserts or Space. Saved presets are shared across Pulso editors on the same account. Only the current settings live in host automation. A/B scratch memories last until the editor closes. No operation changes a tuning, note map or execution profile.

With **Radiation** enabled, each capsule receives separate contributions from the parts of the instrument that produce sound. Distance and angle affect their arrival and tone. The drawing compresses long distances. Built-in rooms are synthetic. **Custom IR** uses a WAV you supply.

## Execution profiles

Click the small rectangle above a key to edit it without playing it. Scroll to reach any MIDI note from 0 to 127. The color at the tip matches the destination in the instrument selector. Play the key itself to audition the result.

**Edit on the 3D model.** With the key editor open, the amber point marks the saved offset before MIDI movement. The teal area shows the variation shape, radii and angle from **Position**. Click or drag on the assigned timbal to move the point without playing a note. A new click can select another playable face. A drag stays on the face where it started. Middle-drag to orbit, Shift + middle-drag to pan and scroll to zoom. If the point is hidden, rotate the model to bring it into view. Use **Copy** first to edit just this key.

![A custom execution projected onto the 3D instrument and its square position map](Screenshots/Execution.png)

**Studio** starts with the live controls. **Rock**, **Cha-cha**, **Salsa** and **Timba** each suggest a different fingering for C2–B2 (MIDI 36–47). They are editable maps. You supply the rhythm. Changing an assignment affects only the current layout.

Select a drum, stick gesture and surface. Set pressure and its variation separately. In **Salsa**, C2 and D2 play cáscara on opposite shells. E2 and F2 play open strokes.

- Select a destination or execution with the arrows to assign it, or click **Assign** to accept the displayed pair. **Silence** disables a key. **Default** restores that layout's original behavior for the key.
- Slots 01–08 start with factory executions. Edits affect every key using that execution, even in another layout. **Copy** assigns a free slot from 09–16 to the selected key for independent editing. **Rename** accepts up to 12 printable ASCII characters. Press Enter to save. Click **Reset** twice to restore the shared execution.
- On **Position**, drag the point or set each coordinate from 0 to 127. Choose an ellipse or rectangle, adjust the two radii independently and rotate the area. Zero fixes an axis before rotation. Both radii at zero disable position variation. Each note adds the channel's signed movement to the offset, then samples within both the area and the playable bounds.

### MIDI input for assigned keys

| Mode | X | Y |
| --- | --- | --- |
| Switches (default) | CC102, negative if CC112 ≥ 64 | CC103, negative if CC113 ≥ 64 |
| Bipolar | CC102 − 64 | CC103 − 64 |
| Separate | CC102 − CC112 | CC103 − CC113 |

Select the mode on **MIDI input**. It applies to every layout in the instance. CC121 resets movement on that channel. The host saves the maps and profiles with the project. Standalone saves the layout and execution bank in execution-v1.txt under the app preferences on exit.

## Editing controls

Click the name in the top bar to load a complete pair or step through the presets with the arrows. Both numbered slots show the pair’s abbreviation. Click a slot to bring that drum’s notes into view. The piano shows note names and octaves alongside the typing shortcuts. MIDI note 60 is C4. Use the articulation arrows to choose a stroke and click its name to hear it. The piano and its scroll bar cover all 128 MIDI notes. The **!** key stops both drums.

Drag a knob up or down. Click its number once to type in the displayed unit. Press **Enter** to apply or **Esc** to cancel. A dim **CC --** is unassigned. Click any CC badge, type a controller number from 0 to 119 and press **Enter**. Press **Delete** while editing a badge to clear its override and restore any available factory mapping. The VST3 receives MIDI CCs from the host. The standalone accepts mouse and computer keyboard input.

Drag the amber center up or down to change a value. Drag the teal outer ring to change its variation, or click either number to type. At 0% the ring is off. A depth of 25% on a 0–100 control allows 60 to range from 35 to 85. The engine picks a new value for each strike or movement and leaves the knob at its base setting.

Use Gesture, Position, Stick hardness and Pressure to the left of the piano. In Surface mode you get Gesture, X, Y and Pressure. Adjust velocity and the two drum decays in the main panel.

### Surface point

Open Surface and drag the amber point beside the piano. Click X or Y to type a coordinate. The arrow opens a larger view with separate sliders for X and Y variation. Click either teal percentage to type it or its badge to assign a controller. Right-click the pad to center it. Right-click a slider to reset that axis.

Choose the ellipse for a rounded area or the rectangle for independent X and Y movement. The teal area stays within the current surface. Set one slider to zero to move along a line, or both to zero to repeat the same target. Press Strike to hear the point. MIDI notes use the incoming coordinates for their channel.

![Expanded XY control with a 25% horizontal and 35% vertical radius](Screenshots/SurfacePoint.png)

## Play

Open **Chispa** in your DAW for MIDI and automation. For a quick audition with the mouse or computer keyboard, start the standalone app. See [downloads and installation](#downloads-and-installation) for your platform.

On Linux, run `chispa` after installing the Debian package or `./Chispa/Chispa` after extracting the portable tarball. For a manual VST3 installation, copy the complete `Chispa-1.3.0.vst3` and `ChispaMulti-1.3.0.vst3` folders from the VST3 ZIP to a scanned folder such as `~/.vst3/` and rescan.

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

## Strike surfaces

Click either 3D drum or turn on **Surface**. Select **Head**, **Rim** or **Shell**, then adjust X and Y beside the piano and press **Strike**. Each drum remembers its own target. Teal marks the target, amber the impact. Click **Surface** again for the original articulation controls.

| CC104 | Area | X · CC102 | Y · CC103 |
|---|---|---|---|
| 0–42 | Head | Left to right | Near to far |
| 43–84 | Rim | Around the hoop | Bottom to lip, blending into rimshot |
| 85–127 | Shell | Around the body | Bottom to top, for cáscara |

Send coordinates (0–127) before note 36 or 44 on the same channel. Either axis alone starts on Head. The center is 64,64. Head corners project onto the edge. X wraps behind the drum on metal surfaces. Velocity controls force. Explicit points bypass position scatter. CC20 or CC121 returns that channel to the original stroke mapping. A learned assignment takes precedence.

**Place damper** lets you click the head to move the resting hand without striking. Adjust Damp X/Y or send CC106/107 on channel 1 for hembra or 2 for macho. Pressure or CC1 sets the damping strength. Right-click the placement button to clear that hand, or send CC121 on its channel. **Record MIDI** captures surface hits, pressure and placements at 120 BPM. **Stop & save** replaces `~/.chispa/surface.mid`.

## Move around the pair

Drag in the [3D view](Screenshots/Orbit.png) to orbit and tilt. Use the mouse wheel or the − and + buttons to zoom. Reset view restores the camera. **Sticks** and **Vibration** independently toggle the [strike animation](Screenshots/Strike.png). **3D** switches to the lower-cost flat view. Camera and animation settings are local to the window. They never change sound or panning.

Click the drawn head, lip, hoop face or shell. Right-click the drum for a muted strike. Drag the piano horizontally to scroll, or click a marked key. Right-click an individual control to restore its factory value. Edits are saved as parameters by the host. Standalone starts on Large each launch.

- All MIDI channels share the pair. Velocity sets energy and contact hardness. Notes 65 and 66 also play the high and low open strokes. Middle C (60) plays the low open stroke.
- With factory mappings, CC1 adds live pressure to both heads. The higher of CC1 and the Pressure knob wins. Release both to let any remaining vibration ring. CC20 sets the next open stroke's position until the Position control moves. CC121 clears these overrides.
- These are one-shots. Note-off, zero-velocity note-on, sustain and transport changes leave the tails alone. CC120 and CC123 stop both drums and clear the room. A host reset or sample-rate change starts a fresh engine.
- **Chispa Multi** in By instrument mode uses Hembra dry, Macho dry and Room wet. Enable all three returns in the host. A host that only plays the first bus will only hear the hembra. The regular stereo build mixes all three.

## Downloads and installation

Starting with **1.3.0**, each release has its own VST3 ID and filename. After a rescan, select **Chispa 1.3.0** or **Chispa Multi 1.3.0** in your DAW. Keep the previous pair during setup so projects can reopen the plug-ins they used. Choose removal only if you no longer need that pair. Older releases share the original IDs, so keep one unversioned pair for those projects. The standalone app updates in place.

See [all Chispa releases](https://github.com/lambdawalker/physical-modeling.pulso.timbales/releases) for older versions and portable packages. The release includes `SHA256SUMS` for package verification.

Open a [successful Actions run](https://github.com/lambdawalker/physical-modeling.pulso.timbales/actions/workflows/release.yml) and pick the package for your system. GitHub may require sign-in for workflow artifacts. Tagged builds are published to [Releases](https://github.com/lambdawalker/physical-modeling.pulso.timbales/releases).

| System | Package | How to use it |
| --- | --- | --- |
| Linux x86-64 | `chispa-packages` | Install the Debian package or extract both bundles from the VST3 ZIP. The standalone tarball includes SDL2. |
| Windows x64 | `chispa-packages` | Use the Setup executable to install the application and both VST3s. The ZIP is the portable app. |
| macOS Intel or Apple silicon | `chispa-macos-installer` | Mount the DMG and open Install Chispa. The universal app ZIP in `chispa-packages` is for standalone use. |

Select a VST3 directory your host scans, then rescan. The macOS builds are ad-hoc signed. The installers have no commercial signing certificate. The `native-inputs` archive is an intermediate build artifact.

## Build from source

Install [uv](https://docs.astral.sh/uv/getting-started/installation/) for the Python tools. Run scripts with `uv run`. The first run can download the interpreter and dependencies declared in each script.

Use GNU Make, a C++20 compiler, pkg-config, X11 and Cairo development packages. Install SDL2 development headers for standalone. With the dependencies available locally the binaries run offline.

```sh
git clone --recurse-submodules --shallow-submodules https://github.com/lambdawalker/physical-modeling.pulso.timbales.git Chispa
cd Chispa
make -C Source -j4 vst3
make -C Source -j4 MULTI=1 vst3
Source/standalone/build.sh
scripts/test.sh
# Optional hosted checks with pedalboard, numpy and mido
uv run Source/tests/host.py bin/Chispa-1.3.0.vst3
scripts/package.sh
```

For an existing checkout, run `git submodule update --init --recursive` before building. The VST3 bundles build into `bin/`. Start the app with `./Source/standalone/out/Chispa`. The optional `scripts/package.sh` command creates a local archive under `dist/` with the plug-ins in `VST3/` and the app in `Linux/` when built. It does not install or publish anything.

## Pulso dependencies

Chispa pins [Common](https://github.com/lambdawalker/physical-modeling.pulso.common) and [Art](https://github.com/lambdawalker/physical-modeling.pulso.art) as submodules under `Source/vendor/pulso/`. Common supplies MIDI ordering, resonators, the room, bus mapping, picking, drawing and shared build tools. The [timbales model](https://github.com/lambdawalker/physical-modeling.pulso.art/blob/main/include/pulso/art/timbales.hpp) supplies the steel shells, head motion, stick rebound and hit regions. Both editors compile it directly. No adjacent repositories are needed.

The [release workflow](.github/workflows/release.yml) uses the same Common revision as the product. For a cross-build on Linux, follow the [shared setup](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/agents/verification.md). Set `DEPS` to a fresh external directory, run `Source/standalone/setup.sh` once and run `scripts/build.sh`. The Linux native editor uses Cairo. Portable builds use the shared pixel surface, embedded fonts and the same control layout. The macOS runner assembles the universal VST3 bundles and installer.

## Modeling and capture

Open **Model + I/O** beside **Mic + FX** in Chispa 1.2.0. Start with the factory map. To compare one control, keep velocity fixed and turn off Player humanization and variation.

- **Strike the hoop.** Compare Q (36), R (39) and T (40) for open head, rimshot and shell. Increase Touch time under Contact and replay the sequence.
- **Hear the second drum.** Use By instrument, lower the room and hit only the hembra. Listen on the macho return as you toggle Sympathetic.
- **Damp the head.** Choose Part 1 in Bodies. Raise Pressure during an open stroke and move the resting point outward. Set it back to zero before comparing Tension.

**Two hands** enables separate strength, scatter and touch. **Alternate** changes hand choice during quick repetitions. A key's execution profile still selects the gesture. Turning off **Persistence** restarts the struck resonators on the next hit.

**Inspect** shows the spectrum and a slow-motion illustration of a mode. Switch on **Pickup 3D** under Outputs to see how each microphone faces the source. For a measured room, choose **Import WAV** in the plug-in or drop a WAV on the standalone window. Enable **Custom IR** and raise **IR level**.

### Chispa Multi routing

Open **Outputs**, leave **Independent outs** on and click the route name. Each number below is a stereo pair in your DAW.

| Route | What to connect |
| --- | --- |
| One mix | Pair 1 carries the complete mix by default. The standard VST3 and standalone always use stereo. |
| By instrument | The hembra uses pair 1 and the macho uses pair 2. Both use one mic setup. Room uses pair 3. |
| By mic | A stays on the original part pairs. B uses pairs 4–5 in the same order. Room stays on 3. |

Select **Live stage** on the current strip to activate B. If the host shows fewer than 5 pairs, rescan Multi and enable the additional returns. To restore the older split layout, select **By instrument**.

[Physical model](docs/Model.md) · [Controls and IR formats](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/f1bfca321ae8fd6445d8994f867cba9ade7dd336/docs/Modeling.md) · [Compare takes in Escenario](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/escenario.md#compare-and-listen)

## CLAP and browser builds

The shared build produces stereo and Multi CLAP alongside VST3 (`make -C Source clap-versioned` and `make -C Source MULTI=1 clap-versioned`). Installers include CLAP in the platform standard location; separate CLAP ZIPs are also produced.

For the browser build, activate Emscripten 4.0.22 and run `scripts/web.sh --sdk /path/to/webaudiomodules-sdk`. Serve `dist/web/Chispa` over HTTPS or localhost, then open `index.html`. Compatible WAM 2 hosts load `index.js`. Choose Native UI for the full portable editor, or HTML + WebGL (preview) for responsive concentric HTML knobs (amber value / teal variation) and GPU-rendered Art models. Both views use the same AudioWorklet and retain sound settings when switching. Direct links accept `?view=native` and `?view=html`. Hardware MIDI, WAV import and shared JSON presets are available; native profile pickers, pattern editing and browser-local kits remain in Native UI. The earlier plain HTML editor remains at `wam.html`; WAM hosts still use its accessible controls. See [web build details](https://github.com/lambdawalker/physical-modeling.pulso.common/blob/f1bfca321ae8fd6445d8994f867cba9ade7dd336/docs/Web.md).

After the Pages workflow deploys this revision, [play Chispa in your browser](https://lambdawalker.github.io/physical-modeling.pulso.timbales/play/).

The HTML editor follows the native concentric-knob and piano design, with separate CC assignments and a visible Web MIDI input selector. Hover the piano or 3D scene to use computer-keyboard shortcuts. In both the VST and web editors, hold Shift when starting a drag on the inner knob to adjust its outer variation ring.

