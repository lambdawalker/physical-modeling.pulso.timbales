# Chispa • design brief

Build a sample-free Latin percussion pair for Linux, Windows and macOS VST3 hosts, with a standalone SDL audition app. Use stereo by default and a separate Multi variant for mixing. Keep the instrument self-contained and playable without a sequencer or external kits. Package both variants with a selectable VST3 folder. Start dry and verify head motion, then add steel, contact and reflections. Aim for zero processing latency and under 10% of one local core at 48 kHz per active instance.

The player faces a shared stand with a 15-inch hembra on the left and a 14-inch macho on the right. Use a wood stick and the free hand for damping. Play T T Q T / U T A F as eighth notes. Let the rimshot ring, then press K. Space stops both and the room.

| Action | Cause | First input | Expected evidence |
| --- | --- | --- | --- |
| Open hembra | Off-center impulse into a stretched head | Q, 36, click inner head | Low pitched ring, free decay |
| Strike steel | Tangential shaft impact on the shell | T, 40, click side | Brief metallic cluster |
| Accent macho | Stick spans hoop and head | F, 47, click lip | Bright attack over pitched tail |
| Lay hand down | Raise losses on active heads | Pressure, CC1 | Shorter ring without retrigger |
| Lift hand | Return to intrinsic loss | Reduce both inputs | Only residual energy remains |

Reference points
* [LP pair specifications](https://www.lpmusic.com/products/lp257-tito-puente-14-15-timbales/) inform diameters, steel option and shared stand.
* [TC 1-19.30, chapter 10](https://irp.fas.org/doddir/army/tc1-19-30.pdf) informs orientation, sticking, open and damped strokes, rimshots and cáscara.
* [Shure recording guide, additional percussion](https://www.shure.com/en-US/docs/education/Microphone-Techniques-for-Recording) suggests aiming down between the heads. Approximate direct pickup with extra stereo placement for mixing.

Tuning and selected partials were refined against the reference analysis in Verification.md. Weights, losses, coupling and contact times are estimates. No reference audio is embedded.
