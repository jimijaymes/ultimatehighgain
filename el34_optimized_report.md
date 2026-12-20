# EL34 nominal current law optimization trial (not approved)
Parent: a9402592acaa34ec0e4fc162a1152510f081cd0a (nominal Mullard trial); production control: 6c8abf47dc9b6edf8fdfe1815ce73d28528355ee. No changes to current-law calibration coefficients, modeled components, bias targets, or feedback strength. No production promotion.
 
## Cause and changes
The former screen solver was nested inside primary load-line secant iteration and same-sample feedback replay. Its 1mV stopping tolerance made repeated primary evaluations depend slightly on the previous numerical seed, explaining excess primary iterations at a 10uV convergence target. Expose analytical local plate/screen partial derivatives (interpolated table slopes; account for plate clamp and low-voltage regularization). Implicit differentiation of Vs+Rs*Is=Vbus gives dVs/dVp=-Rs*dIs/dVp/(1+Rs*dIs/dVs), used for loaded plate slope. Use safeguarded Newton in primary load line, retaining a bracket and fallback bisection. Tighten screen residual to 0.1uV to stabilize repeated residuals. Numerical seed across feedback replays is local to the sample. Trial 2 adds safeguarded secant extrapolation to the existing feedback root iteration, including before both signs have been found; no one-sample delay or altered loop.
 
Counts from 1kHz British Gold power-only measurements (per sample): at 0.1V: 281->147->47 current evaluations; at 1V: 342->177->61; at 4V: 432->157->90; at 12V: 588->169->59. Feedback replays at 12V 8.70->8.69->4.51. These are instrumented counts, not CPU measurements.
 
## Validation
703500 independent screen-load reference comparisons; max current differences plate 1.729uA, screen 1.360uA; screen residual <0.1uV, max screen node deviation 0.199mV due to existing table interpolation. Nominal anchor unchanged.
48 matched audio cases in original harness (100/1000/4000Hz, native closed/open loop, power-only/full at 1x/2x, accuracy modes, IMD and burst recovery). Relative to first Mullard trial: maximum THD difference 0.000764 percentage points, max level difference 0.000050dB, max phase 0.000743 degrees, max IMD difference 0.000217 percentage points, recovery 0.000062 dB*s, peak screen current difference 0.000227mA; primary residual <10uV vs prior 5.55mV. All affected feedback exhaustion eliminated in measured windows; six non-EL34 hashes and six Economy cases unchanged. No full JUCE plugin or high oversampling test, no new hardware validation. The current-law physical fit remains provisional.
 
## CPU
Dedicated no-FFT harness, mixed 173/997Hz input, 8192 samples per case at 48k, three serial alternating pass orders, per-case median across passes followed by median ratios across cases. Timing includes 64-sample block stopwatch overhead, and host scheduling noise. Ratios versus production:
| group | original trial | Newton only | Newton+feedback |
|---|---:|---:|---:|
| British Gold power only | 1.352 | 0.960 | 0.420 |
| AC50 power only | 1.340 | 1.017 | 1.058 |
| Boutique power only | 1.346 | 1.084 | 1.136 |
| full Gold (six cases) | 1.286 | 1.122 | 0.671 |
| all 18 cases | 1.295 | 1.055 | 0.729 |
Full Gold optimized/original trial median ratio 0.516, p99 block cost ratio versus production 0.574. Highest median per-case p99 across full Gold was 3.860ms vs 3.504ms prod (some slower tail cases despite lower typical cost); open-loop p99 ratios AC50 1.463 and Boutique 1.455 (absolute maxima 0.504ms vs 0.330ms prod, 64 samples at 48k). Open-loop feedback variant has physically same algorithm as Newton-only; variation indicates scheduling/benchmark noise, not a guaranteed performance improvement everywhere. DAW playback, larger OS, multicore modes and worst-case feedback sweeps remain release gates.
 
Reproduce using existing el34_nominal_audit.cpp and el34_nominal_reference.cpp, new el34_optimized_bench.cpp, each compiled with -std=c++17 -O3 -I. into separate files under a unique mktemp directory per AGENTS.md; serial passes of benchmark binary, compare parent and production controls. Raw audio and CPU CSVs included. Do not promote without explicit approval.
