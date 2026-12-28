# Chispa · reference comparison

[Explore the nine-axis radar](index.html) · [Reference mapping](cases.json)

Each axis measures a separate gap. The center means a match. The distance below summarizes spectrum, envelope and velocity response only. Stereo measurements are descriptive.

Measured 2026-12-28T18:41:58.343429+00:00 · source `268afa4a54a6` · plug-in SHA-256 `68b3fe673f2a0350bd8f9a9694cfc9acd98fbbf6cf2b11d88798106953a17b82`

| Reference subset | Cases | Baseline | Current | Change | Spectrum | Envelope | Dynamics (dB) |
|---|---:|---:|---:|---:|---:|---:|---:|
| verified | 6 | 0.2601 | 0.2601 | +0.0000 | 0.3988 | 0.1406 | 1.38 |

## Strokes

Source and VST report MIDI note numbers. Timing and brightness values show reference → VST at velocity 85. The last columns show median differences between reference takes, averaged across velocities. They give context for the mismatch.

| Preset | Source | Reference | VST | Gesture | Index label | Distance | Change | Centroid Hz | 90% energy ms | Spectral spread | Envelope spread |
|---|---:|---|---:|---|---|---:|---:|---|---|---:|---:|
| timbales-set-2 | 60 | Timbale high open | 44 | Large open | verified | 0.3921 | +0.0000 | 319 → 324 | 80 → 70 | 0.0623 | 0.0205 |
| timbales-set-1 | 60 | Timbale high open | 44 | Large open | verified | 0.3372 | +0.0000 | 314 → 324 | 85 → 70 | 0.0823 | 0.0264 |
| timbales-set-2 | 48 | Timbale low open | 36 | Large open | verified | 0.2341 | +0.0000 | 184 → 165 | 150 → 120 | 0.0769 | 0.0785 |
| timbales-set-1 | 48 | Timbale low open | 36 | Large open | verified | 0.2043 | +0.0000 | 190 → 165 | 85 → 120 | 0.0920 | 0.0573 |
| timbales-set-3 | 48 | Timbale low open | 36 | Large open | verified | 0.1986 | +0.0000 | 185 → 165 | 115 → 120 | 0.0808 | 0.0724 |
| timbales-set-3 | 60 | Timbale high open | 44 | Large open | verified | 0.1941 | +0.0000 | 382 → 324 | 50 → 70 | 0.1094 | 0.0759 |

## Reproduce

Run `Pulso/tools/benchmark/run Chispa` from the workspace parent with uv and a C++20 compiler available. [Benchmark guide](https://github.com/lambdawalker/physical-modeling.pulso/blob/main/docs/benchmark.md) · [Mapping](cases.json) · [Baseline](baseline.json) · [Checksums](references.json)
