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
