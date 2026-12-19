# Custom High Gain coupled plate-load trial (2026-12-20)
Baseline: production 0.4.70, Preamp.h blob 3349a30dc3f157d5381e8c34f67752b86bff4f4a and Amp.h blob 42d103d700a2eacddfc52985589a6d076dea3682. Candidate Preamp.h blob f82832fc1c577addb297d06a3cadb8cab54f3f6c. No production change.

## Model
Replace the final stage's one-way plate → DC subtraction → clipper → fixed 38k-source tone stack with the coupled triode/clipper/EQ topology. Preserve triode current law, final 100k plate/1.5k cathode/1uF bypass, 330nF clip coupling, 10k series/1M return, clipping curves, 100k slope, EQ capacitors and controls, master behavior, supply, PI and power amp. Use ToneStack's existing companion matrix and cached inverse to reduce the port to an affine Norton current; eliminate open clip load into the shared stage solve; for nonlinear clipping solve the remaining scalar clip node using the common Koren residual/derivative and existing diode law. One 1 ohm numerical EQ probe resistance. The existing ideal loaded-divider approximation for clip Volume and the separately modeled native master are unchanged. No claim that this is a different physical commercial amplifier or hardware measurement.

## Validation
- 456 matched Custom High Gain input/control/route cases, 48 other Gold model isolation checks plus 32 matched low-level magnitude/phase cases. All finite, 48/48 unaffected-model output hashes identical.
- Main sweep: gain and gain2 2/5/8/10, input 1/100/250 mV peak, 100/1000/4000 Hz, all four common diode settings, full and preamp-only, 48kHz; supplementary six clipping modes, accuracy/2x rates, master and independent gain2 settings. 200ms warm, 100ms FFT-correlated measurement. Direct Engine processing (not plugin cabinet or Windows VST3). Gain at 8, master 4, noon TMB/presence, native linked power, reactive Load I. BrightMode=1; matched settings, not necessarily GUI default for every mode. Absolute magnitude measured on normalized digital output; THD is harmonic/fundamental ratio, not percent of total signal. At 1kHz harmonics 2–10. At higher frequencies harmonic count Nyquist-limited. Recovery metric from 10mV pilot after 100ms 250mV/100Hz burst, integrated absolute pilot level error in dB*s over 150ms; selected two-tone IMD products from 400/550Hz at 50mV each. No level matching.
- Max observed plate KCL residual 4.8e-18 A (reconstructed from final stage and port capacitor). Tube current-law residual <1e-10 A. Final plate 22.68–254.60 V across primary sweep, roughly 0.945mA and 198V quiescent at low signal. Independent direct tone-stack stamping + 60-step bisection reference at 48/96/384kHz, all six clipping modes, EQ extremes/control transitions and ratios 0/.5/1: 107,991 checked samples. Max plate error 9.34uV, cathode error 2.05nV, clip node error 4.41uV, output error 3.86uV, current error 0.100nA, reconstructed KCL 0.090nA. This is a numerical reference using existing device models, not independent measured device curves.
- 60 matched route/clip/accuracy timing cases, 250 blocks of 128 samples, actual LightEngine and sequential Split<Engine> (8x/2x). Median new/old time across conditions: full 0.99 (range 0.93–1.07), preamp-only 0.94 (0.85–0.98), split 0.97 (0.83–1.08). P95 ratios up to 1.97 full, 1.94 preamp, 1.34 split; timing on shared Linux host is noisy, not a plugin latency guarantee. All outputs finite. No multithreaded/buffered real-time JUCE plugin or Windows listening/stress test performed.
- Master loading, grid-current feedback from subsequent stages other than this port, and physical measurement of the diode current curves are outside this isolated change. Existing divider/source approximations elsewhere are not altered.

## Representative measurements (gain 8, master 4, controls matched, 100mV peak, 1kHz)
| Clipping | Path | Fundamental change dB | THD old → new % | Selected IMD old → new % | Recovery error old → new dB*s |
|---|---|---:|---:|---:|---:|
| Open | Full | -0.53 | 67.18 → 71.90 | 36.31 → 43.89 | .00758 → .01603 |
| Open | Preamp | -1.57 | 56.66 → 56.91 | 33.72 → 36.66 | .00990 → .01816 |
| Zener20 | Full | +2.18 | 93.48 → 98.01 | 38.72 → 43.52 | .00387 → .00923 |
| Zener20 | Preamp | +2.44 | 66.40 → 70.34 | 37.98 → 39.21 | .00496 → .01046 |
| Zener12 | Full | +2.29 | 93.20 → 98.15 | 38.91 → 43.94 | .00338 → .00924 |
| Asymmetric | Full | +2.29 | 93.37 → 98.26 | 38.82 → 43.72 | .00431 → .00877 |

Low-level open clip, gain 2, preamp fundamental delta (80,100,200,500,1k,2k,4k,8k Hz): -1.86,-1.87,-1.58,-.91,-.68,-.61,-.58,-.58 dB; phase delta -4.93,-2.91,+2.03,+3.04,+1.93,+1.05,+.53,+.25 degrees. Thus ~1.2dB less bass relative to midrange, with negligible additional treble lift. Full driven open at gain 8: 100Hz -1.91dB, 1k -0.53dB, 4k -1.17dB. Greater measured IMD and recovery memory mean this is not simply tighter in every dynamic sense. No changes to components to compensate.

## Reproduce
Use a disposable mktemp build directory per AGENTS.md. Compile reference against the candidate only, audit against both headers (define UHG_COUPLED_PLATE_CANDIDATE only for candidate), run audit subsets 0–3. Compile benchmark and phase programs against both. All require C++17 and -O3, benchmark -pthread. Preserve baseline for A/B listening; production promotion requires approval after reviewing the measured change and performance limitations.
