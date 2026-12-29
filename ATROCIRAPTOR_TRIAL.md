# British Gold Atrociraptor — first topology trial
Base: UHG 0.4.83 production/dual-power-0483, commit 841828329462f415884686c997fc2765b0c536cb.
Experimental preamp only, no production selector, UI, power amp or existing model modifications.

## Topology
Use the existing Godzilla warm (not Cold Vintage/Modern) specification as source. Permanently insert its early Boost I triode. The gain pot is mechanically ganged, using the Velociraptor 1M 10%/20% tapers, with a 100k Gain B ground-stop. Gain A is before the added boost, Gain B before the warm stage. The fixed recovery level is an independent internal physical divider. No clipping diodes, Boost switch, or extra user gain pot.

- Normal: native Godzilla warm input 330k plate, 3k/1uF cathode; warm stage 100k plate, 3k/1uF cathode; 2.2nF coupling. Uses the normal early 220k/220p peaker and 220k shunt.
- Crunch: native Godzilla Crunch input 100k plate, 2.7k/680nF cathode, 470pF plate snubber; warm stage 2.7k/10uF cathode and 470pF plate snubber; boosted Crunch early peaker 470k/470p and no 220k shunt. Retain boosted Crunch's 220pF rear peaker instead of Normal's 600pF, relocated ahead of the warm stage by Boost I.
- Both: fixed 180k feed to recovery, 1M recovery track with 22k lower and 255.5k upper resistance, fixed saturation trim at 6.5/10. Godzilla's normal 56k vs Crunch 100k follower cathode return retained.
- Optional 120pF Bright across Gain A only. Smooth maps from moved Boost I peaker/ Godzilla Smooth II, preserving intrinsic plate snubbers using max. Bright is off during measurements. Both are proposals; no production GUI wiring.
- Recovery level .5 is the starting point, also tested .3 and .7. These are internal trial settings, not additional front panel controls.

## Build and run
```
g++ -std=c++17 -O3 -pthread atro_trial.cpp -o /tmp/atro_trial
/tmp/atro_trial .3
/tmp/atro_trial .5
/tmp/atro_trial .7
```
48kHz, no oversampling; 400V preamp feed, 1kHz sine, 100mV and 300mV peak, master and TMB 5. Six gain positions x two modes x two smooth states x two input levels x three recovery levels = 144 finite nonzero cases. 0.2s settle + 0.1s measurement. THD = RMS of harmonics 2–20 / fundamental. No measured hardware validation, full amplifier, CPU benchmark, anti-alias, noise or switching tests yet.

## Main finding
With .5 fixed recovery and 100mV input, THD (Normal/Crunch) at gain 2: 1.2/1.5%; gain 4: 15.3/28.3%; gain 5: 33.7/40.6%; gain 10: 68.2/63.2%. Crunch is a different character, not yet a lower-gain channel. Lowering fixed recovery to .3 retains almost the same maximum saturation but improves lower-gain response (Normal gain 4 THD 4.8%, Crunch 19.1%). Next check interstage loading ahead of the warm stage rather than only the recovery level. Do not promote until listening and gain-range refinements.

## Revision 2 — recovery 3 and German voice
The fixed recovery divider now defaults to .3 for all three modes; the physical network and 6.5/10 rear trim are unchanged. Normal and Crunch retain exactly the prior .3 test metrics (48/48 matching rows, excluding wall-clock time); the original result CSV remains the v1 trim sweep.

German is a component-inspired voice, not a VH4 model. It maps the unofficial 2012 VH4 community preamp trace's four-stage Channel 4 values onto the same Atrociraptor routing (1M ganged pots, fixed recovery, separate Warm stage and follower, no Boost switch). Reference: https://guitar-gear.ru/forum/index.php?app=core&attach_id=22671&module=attach&section=attach

| Stage | Plate | Cathode | Bypass | Incoming coupling |
|---|---:|---:|---:|---:|
| Input | 120k | 2.2k | 47uF | existing input |
| Added Boost I | 120k | 3.3k | 1uF | 1nF |
| Warm | 120k | 680R | 1uF | 2.2nF |
| Recovery | 120k | 680R | 2.2uF | 4.7nF |
| Follower |  | 120k cathode return |  | DC coupled |

German uses the 220k early series resistor with existing 220k shunt and no peaker cap, 470k/220k divider ahead of Gain B, 47k boost/warm grid stoppers and 3.3M warm grid return, 470k recovery stopper. The extra 47k boost stopper and 220k Gain A shunt are original adaptation choices, not claimed factory values. Same 39k/560p/22n/22n EQ, supply rails, ganged tapers and 180k recovery feed. Smooth adds plate snubbers while preserving the German early 220k resistive attenuation. Bright default off. No VH4 power amp circuit or hardware-equivalent claim.

### v2 measurements
```sh
g++ -std=c++17 -O3 -pthread atro_trial.cpp -o /tmp/atro_trial
/tmp/atro_trial
g++ -std=c++17 -O3 -pthread atrociraptor_frequency_trial.cpp -o /tmp/atro_freq
/tmp/atro_freq
```
72 finite nonzero 1kHz sine cases at the fixed recovery .3 (all three modes, two Smooth states, two input levels, six gain positions). 168 additional frequency cases after 0.5s settling, 0.2s measurement: 80/100/250/500/1000/2000/4000Hz, 1mV and 100mV peak, gain 5 and 10, both Smooth states. Fundamental magnitude is reported even at driven levels; do not interpret it as a linear frequency response when clipping heavily. Files: atrociraptor_trial_v2_results.csv and atrociraptor_frequency_v2.csv.

100mV, 1kHz, Smooth off, all at recovery 3:
| Gain | Normal THD | Crunch THD | German THD |
|---|---:|---:|---:|
| 2 | 0.6% | 0.8% | 0.8% |
| 4 | 4.8% | 19.1% | 24.9% |
| 5 | 24.7% | 35.0% | 39.2% |
| 8 | 56.0% | 56.4% | 53.6% |
| 10 | 68.2% | 62.3% | 58.6% |

German clips earlier and has more H2 at gain 5 (33.2% of H1 vs 11.2% Normal and 21.1% Crunch), then becomes more H3-dominant at gain 8 and 10. Small-signal 80Hz/1kHz at gain 5: Normal -13.7dB, Crunch -6.9dB, German -22.2dB; 4kHz/1kHz: -8.7dB, -11.7dB, -3.4dB respectively. The German voice is substantially tighter/brighter in the preamp at this setting, not proven thicker or smoother across all regimes. At full gain/100mV, fundamental ratios change materially with frequency-dependent clipping. Future tests should include full power amp, reactive loads, oversampling, noise/transients and listening. No production files modified.

## Revision 3 — fixed recovery divider switch
Replace the recovery-pot control with `AtrociraptorRecovery::{Low,High}`, default Low. Physical resistance between input, junction, and ground:
- Low: 955.5k upper, 322k lower (former 3/10).
- High: 555.5k upper, 722k lower (former 7/10).
- Retain the existing 180k feed and 6.5/10 saturation trim, which is separate from recovery. Each divider has 1.2775M total unloaded resistance; actual grid loading and coupling are solved as before. A physical two-pole implementation can switch an additional 400k between the upper and lower arms. Values are exact schematic targets, not standard resistor-series approximations.
- The shared nodal solver evaluates the two fixed resistor arms using a constant 2-ohm computational track at .5, subtracting 1 ohm from each arm's fixed parameter so the effective resistances are exactly the intended values. There is no variable recovery position in the public trial controls or circuit. Changing `controls.recovery` updates the divider without resetting the circuit state. This is a trial DSP switch, not yet a production GUI control.

### Validation
```sh
# From repository root, restore the original reference for the regression test:
git show e8d0dff4432fd1cfcff2ac63d35c4d34f47faea7:AtrociraptorTrial.h > AtrociraptorTrialReference.h
g++ -std=c++17 -O3 -pthread atro_recovery_regression.cpp -o /tmp/atro_recovery
/tmp/atro_recovery
# Current gain sweep supports only .3 (Low) and .7 (High):
g++ -std=c++17 -O3 -pthread atro_trial.cpp -o /tmp/atro_trial
/tmp/atro_trial .3
/tmp/atro_trial .7
```
432 differential cases, 4,147,200 sample comparisons, all bit-identical (zero error) vs the old adjustable pot at corresponding positions, including live switching Low→High→Low. Three voicings, both Smooth and Bright states, gain 2/5/10, 100/300mV peak, 1kHz sine and deterministic low-pass-filtered noise, 48kHz, 400V preamp input supply. 144 subsequent gain/THD cases across both positions passed; Low reproduced all 72 revision-2 comparison metrics exactly. `atro_recovery_regression.csv` and `atro_recovery_sweep.csv` archive results. This does not establish real-time plugin UI switching, click-free behavior, oversampling performance, or measured hardware equivalence; the comparison verifies the fixed resistors reproduce the previous solver behavior.

## Revision 4 — practical standard resistor values
Use common E12 values rather than the ideal mathematical equivalents:
- Fixed upper 560k, fixed lower 330k, switched 390k. A DPDT arrangement can alternately bypass one of two 390k resistors in opposite arms.
- Low: 950k upper (560k + 390k), 330k lower. High: 560k upper, 720k lower (330k + 390k).
- Total unloaded divider resistance = 1.28M in both states, unchanged 180k series feed. Default remains Low; no additional user control.
- All 144 gain-sweep cases passed. Versus rev3's ideal resistance values, largest observed RMS level change 0.162 dB; largest THD difference 0.764 percentage points. At gain 5/100mV/Smooth off, THD Low/High: Normal 25.15/39.17%, Crunch 35.30/44.32%, German 39.32/45.35%.
- Current regression harness adapts the old rev2 reference's physical fixed end resistors to give the same E12 arms (Low 250k/30k, High 260k/20k). Prior ideal comparison data remains historical. New standard-value results are in `atro_recovery_standard_sweep.csv` and `atro_recovery_standard_regression.csv`. No change to other stages, solvers, or production plugin.

All 432 standard-value differential cases passed: 4,147,200/4,147,200 samples bit-identical to the old nodal divider with the same actual resistor arms, including live switching, both Smooth and Bright states, all three modes, sine and filtered noise. This is solver equivalence, not bit identity to revision 3 ideal values.
