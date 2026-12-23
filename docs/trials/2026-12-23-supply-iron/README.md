# Experimental shared rectifier, screen filter and output iron audit — 2026-12-23

**Not approved for production.** Baseline: UHG 0.4.82 feedback predictor, main commit 74eb3099bd0e3bb1992ffaeac3721205aaabcfce. Trial flags default off.

## Topology

Shared rectified reservoir model: implicit diode active set with sinusoidal Thevenin source, followed where appropriate by the C-L/R-C screen supply network. Choke current and capacitor voltages are updated once per accepted power-stage sample, outside the iterative feedback solve; the output transformer is a passive nonlinear magnetising branch inside the primary load line, with a cached incremental companion and flux committed once per accepted sample. No independent post-output distortion block. Standard, Light and Max use the same physical network for this initial experiment; Economy and PI-only are unchanged.

Native topology evidence and limitations:
- Marshall 2203/2204 choke (Hammond specifies JCM800 replacement 5 H; Plexi replacement 3 H); 50 uF screen filter is provisional.
- Original 5150 power board R210 = 400 ohms; no choke. EVH 5150III resistor-fed profile is provisional; exact revision values not verified.
- Dual Rectifier factory 3-channel drawing has a choke between A/B; 3 H, 100 ohms and 30 uF are provisional.
- SLO-100 10 H choke; effective 100 uF screen reservoir from series capacitors; DCR provisional.
- AC30 choke ~15 H; provisional winding resistance 500 ohms. AC30CC 22/44 uF trial controls apply to reservoir and screen capacitance; model applicability must be verified against service drawing prior to approval.
- AC50 historical choke evidenced, not exact H/DCR/cap values; provisional 10 H/220 ohm; AC100 5 H seed.
- Hot Cat traced power schematic 36 H / 450 ohm choke and 33/100 uF filtering; UHG Boutique alignment remains provisional.
- Mini Rectifier and American Tight: topology insufficiently verified; existing screen conditioning retained. No invented choke.
- No separate DC30 native power enum exists in this baseline. Existing Boutique EL34 architecture is not a DC30 EL84 circuit.
- Output core profiles are exploratory inductance/knee/cubic-strength choices, not measured factory iron. American 100W models still share one profile. Winding resistance, leakage, reflected loading remain existing model or shared approximations; no hysteresis, interwinding capacitance or eddy-current calibration.
- Rectified source resistance = legacy effective supply resistance / 4, an experimental approximation; source peak calibrated to reproduce *idle plate voltage* (not screen current or all DC nodes); idle screen rail shifts are intentional and reported, not hidden by arbitrary gain trim. Screen load includes 8 mA estimated downstream load. PI receives updated rails; split preamp supply is not yet fully coupled to the power supply. Digital mains fixed at 50 Hz in this audit (trial controls allow 45–65 Hz).

## Reproduce

```sh
D=$(mktemp -d)
g++ -std=c++17 -O3 -DNDEBUG shared_supply_audit.cpp -pthread -o "$D/audit"
"$D/audit" "$D/results" # create results dir first, or use an existing dir
```

CPU: serial mono DSP, 48 kHz, 4x preamp/2x power FIR, reactive load I, no IR/UI/DAW/threading. 0.06 peak weighted 110/191 Hz sine pair; 100 ms warm-up, 60 ms timed (3 repeats, alternating variant order). Median ns per input sample, realtime percentage of one core, NFB replay counts, exhaustion fraction and highest 128-sample block observed (includes OS scheduling effects). Mode 0=Standard, 1=Light, 2=Max. Master low 0.025, high 0.85; Boutique low 0.005. Gain 0.45. No guarantee actual DAW CPU meter agrees; this is a comparative local harness.

Tone: Standard, 48 kHz/4x2x, separate 80 Hz and 220 Hz sine at 0.06 peak; 400 ms warm, 100 ms coherent measurement. Fundamental is normalized digital output peak, NOT speaker volts; THD H2–H10 / fundamental; sideband percentage at abs(f−100) and f+100; rail volts, flux V*s, passive network discrete KCL/KVL residuals. Idle calibration uses direct power engine at 48 kHz, 600 ms warm + 100 ms measured; four calibration iterations per supply variant. A nonlinear current load is held over each accepted sample (staggered supply solve). No claim that discrete passive-network residual establishes convergence of fully simultaneous audio/supply system.

Variants: 0 current production physics; 1 output iron only; 2 rectified reservoir with legacy screen filtering; 3 rectified reservoir with native proposed screen filter (fallback preserves legacy where unknown); 4 combined iron + variant 3. The 22 selected configurations cover all current native power enums and important rectifier/filter/AC50 revisions; SLO power tested with Gold 80s preamp (no native American Grey preamp selection in baseline). Results are not yet release-qualified: no complete transient, reference-convergence, listening, live VST or 96 kHz test.

## Actual results
Host: AMD EPYC 9V74; serial comparative benchmark. 660 CPU medians (1980 timed windows) and 440 tone runs across 22 configurations. All observed outputs/nodes finite and positive. Maximum discrete supply KCL error 1.47e-12 A and KVL error 5.46e-11 V. Idle plate rail calibration variant 3 max difference 0.069 V. Feedback solver has rare existing/exploratory exhaustion (max timed fraction 0.035%, max tone fraction 0.083%); not release-qualified.
Trial off parity: 190,080 of 190,080 output samples bit-identical to 0.4.82. See parity.txt.

Median combined relative CPU change across 22 configurations:
| mode | low master | high master |
| --- | ---: | ---: |
| Standard | +0.71% | +3.08% |
| Light | +2.45% | +1.67% |
| Max | +0.18% | +0.37% |

These are relative changes, not DAW CPU percentage-point changes. Large individual timing outliers exist (notably Godzilla Light low +53%, AC100 Light high +36%, AC30CC 44uF Standard low +31%). Retest before accepting; feedback replay counts for those examples barely change or remain zero, so scheduler/clock variation may contribute, not established.

Iron-only vs baseline at driven 80 Hz: Gold 80s THD 13.18 -> 6.99%; Velociraptor 16.77 -> 12.32%; AC30 SS 26.44 -> 19.8%. Mini Rectifier worsens dramatically (16.57 -> 54.96%) and AC50 MkIII worsens (17.45 -> 22.79%): no approval. AC30 clean 80 Hz loses about 1.9 dB, driven 4.2 dB, so refine inductance/core knee before selection. Screen voltage is matched only indirectly by matching plate idle; large DC differences in some models, e.g. SLO ~19 V; these must be validated. Low master is not synonymous with clean power/preamp for every high-gain model (see measured THD).

AC30CC traced schematic corroborates switchable 22/44 uF at BOTH plate and screen nodes (four 22 uF/450 V capacitors), 15 H choke. Historical AC50 uses two 32 uF/500 V power filters and 32uF/450V plus two 16+16uF/450V preamp filter capacitors. Exact original AC50 choke parameters remain unverified.
References:
- https://el34world.com/charts/Schematics/files/Vox/Vox_AC30CC_Service_Manual.pdf (power supply schematic pg 7, parts list)
- https://juggbox.blog.jp/VOX/AC30CC1/PDF/AC30CC1.pdf (redrawn AC30CC supply schematic)
- https://www.voxac50.org.uk/vox_ac50_hunts_capacitor_date_codes.htm
- https://www.voxac50.org.uk/ac50_schematics.htm
