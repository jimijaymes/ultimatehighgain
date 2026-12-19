# Custom High Gain independent plate-driven cleanup
Production baseline 0.4.70: 6c8abf47dc9b6edf8fdfe1815ce73d28528355ee. Previous coupled clipper trial: 6d45115eca8e43c075024b97cca3ce8b0e416628. This revision supersedes the previous clipper trial for Custom High Gain only.

## Circuit decisions
- Independent four-triode topology, preserving every active stage's plate/cathode resistor, bypass and coupling capacitor, attenuation and peaker values of the existing Custom High Gain native circuit. 100k slope, existing tone caps, two gain pots, bright choice and shared user-requested mid boost retained. No verified original hardware schematic; this remains an original inspired design, not a factory transcription.
- Physically remove Jose diode branch, its 330nF coupling capacitor, 10k series resistor and 1M clip-node return. Direct plate-driven passive stack: its own three tone capacitors block DC. Initialize the three capacitor voltage histories to the unloaded final plate DC operating point. The shared passive network companion matrix is reduced to a linear load, folded into the shared implicit triode solve, and committed once; no cathode follower, no new nonlinear clipping solver, no fixed 38k plate source.
- The existing 1M master and 1M following load are now connected to the EQ output as a physical loaded divider, retaining the existing master taper and position instead of the separate normalized fixed-source master multiplier. Bench-direct bypass keeps 1M termination. No arbitrary output compensation. Power amp, supplies, bright and mid-boost behavior otherwise unchanged.
- Disable clipping, cold-bias/bypass overrides and Jose extra-stage controls in Custom High Gain UI; the independent DSP route also ignores all inherited Jose/Godzilla-only controls and their reset triggers even if hidden/preset parameters are non-native. Existing global mid boost, user-selected power-amplifier choices, presence/resonance, and custom bright/gain controls are intentional UHG options and preserved.

## Measured results
48kHz, 1x unless explicitly swept; 100mV peak test input, gain1/2 at 8, master 4, noon EQ, linked native power, 95Hz reactive load I, same settings as prior trial. Fundamental measured at normalized digital outputs, THD harmonic/reference fundamental (H2–H10 at 1kHz); no output level matching.
| Path, clipping off | Production | Previous coupled clipper trial, clip off | Independent |
|---|---:|---:|---:|
| Full THD | 67.18% | 71.90% | 70.78% |
| Preamp THD | 56.66% | 56.91% | 57.39% |
| Full fundamental change vs production | 0 dB | -0.53 dB | -0.35 dB |
| Preamp fundamental change vs production | 0 dB | -1.57 dB | -1.08 dB |
| Full selected IMD | 36.31% | 43.89% | 43.90% |
| Preamp selected IMD | 33.72% | 36.66% | 36.67% |
| Full 150ms recovery error (dB*s) | .00758 | .01603 | .01621 |
| Preamp recovery error (dB*s) | .00990 | .01816 | .01860 |

Small-signal preamp response delta vs original (gain 2, 1mV, 80/100/200/500/1000/2000/4000/8000 Hz): -1.30/-1.33/-1.05/-.38/-.12/0/+.05/+.06 dB. Phase delta -6.10/-3.85/+1.64/+3.14/+2.25/+1.38/+.74/+.35 degrees. Against coupled clipper off trial, approximately +.5–.64dB across sweep. At driven 100mV gain 8, full 100Hz/1kHz/4kHz relative to original -1.37/-.35/-.98dB. The tone therefore remains broadly similar, somewhat leaner low end, and the greater IMD/recovery memory from correct loading remains. No assertion that it is dynamically tighter in every sense.

## Validation
- 456 Custom High Gain signal rows with 106 matched clip-selector parity groups (all identical across every legacy clipping setting), plus 48/48 bit-identical unrelated British Gold cases. No nonfinite samples; final plate 22.23–256.32V primary sweep; KCL residual max 7.41e-14A, triode current-law residual under 1e-10A. 32 additional low-level phase/magnitude cases.
- Independent direct tone-stack stamping + 60-step bisection reference: 143,988 samples, 48/96/384kHz, EQ extreme transitions and master settings 0/.1/.5/1, switching to .3. Maximum plate error 4.98uV, cathode error 2.06nV, output error 4.16uV, current error 0.100nA, KCL 0.043pA; master-zero output exactly zero.
- 9 route/engine checks dynamically toggle clipping, bias, bypass, extra-stage, Godzilla and other inherited settings: full, preamp-only, Engine and actual LightEngine at 1x/2x, sequential 8x/2x Split<Engine>. All outputs bit-identical between native and deliberately corrupted hidden controls; no hidden-control resets. Physical master at zero produces zero preamp-only signal.
- 60 timing cases (250 x 128-sample blocks); median new/old ratio across settings vs production full 1.009, preamp .761, split .949; vs previous clipper trial 1.019/.798/.970. Worst median ratios vs production 1.216/.921/1.384; P95 ratios 1.449/1.767/1.834. Shared Linux host scheduling noise; no real-time plugin latency guarantee. All audio outputs finite. Windows/JUCE plugin and actual buffered multithread runtime have not yet been verified by this local bench.

## Reproduction
Build diagnostics with C++17 -O3 into a fresh mktemp directory; -pthread for benchmark/control parity. Existing custom_plate_loading_phase.cpp and custom_plate_loading_benchmark.cpp work unchanged. custom_plate_loading_audit.cpp uses UHG_COUPLED_PLATE_CANDIDATE only on this revision for KCL. custom_plate_loading_reference.cpp validates the direct plate-driven circuit; custom_plate_cleanup_controls.cpp enforces disabled-controls parity. For the previous clipped solver reference and KCL test, use the preceding trial commit. No change to other voices or the production ref.
