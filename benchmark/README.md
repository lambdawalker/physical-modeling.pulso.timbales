# Chispa · reference comparison

Lower distances indicate a closer match. A negative change is an improvement.
Measured 2026-12-26T23:56:51.078237+00:00 · source `fa55737ddce8` · plug-in SHA-256 `68b3fe673f2a0350bd8f9a9694cfc9acd98fbbf6cf2b11d88798106953a17b82`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| verified | 6 | 0.2601 | 0.2601 | +0.0000 | 0.3988 | 0.1406 | 1.38 |

## Strokes

54 private takes at velocities 43, 85 and 113. Sorted by distance, largest first. The baseline records the factory stereo mix and the parameters in the mapping. A provisional stroke is a candidate match. Confirm its gesture before adjusting the sound.

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| timbales-set-2 | 60 | Timbale high open | 44 | Large open | verified | 0.3921 | +0.0000 | 319 → 324 | 80 → 70 | 0.0623 | 0.0205 |
| timbales-set-1 | 60 | Timbale high open | 44 | Large open | verified | 0.3372 | +0.0000 | 314 → 324 | 85 → 70 | 0.0823 | 0.0264 |
| timbales-set-2 | 48 | Timbale low open | 36 | Large open | verified | 0.2341 | +0.0000 | 184 → 165 | 150 → 120 | 0.0769 | 0.0785 |
| timbales-set-1 | 48 | Timbale low open | 36 | Large open | verified | 0.2043 | +0.0000 | 190 → 165 | 85 → 120 | 0.0920 | 0.0573 |
| timbales-set-3 | 48 | Timbale low open | 36 | Large open | verified | 0.1986 | +0.0000 | 185 → 165 | 115 → 120 | 0.0808 | 0.0724 |
| timbales-set-3 | 60 | Timbale high open | 44 | Large open | verified | 0.1941 | +0.0000 | 382 → 324 | 50 → 70 | 0.1094 | 0.0759 |

## Earlier build

The [previous run](previous-19b1507.json) at `19b1507` scored 0.27081. The baseline at `fa55737` scored 0.26008 on the same verified cases. Distance fell by 3.96% overall and fell on 5 of 6 cases.

## Reproduce

Run `Pulso/tools/benchmark/run Chispa` from the workspace parent with uv and C++20 available. See `Pulso/docs/benchmark.md` in the neighboring Pulso checkout · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json)
