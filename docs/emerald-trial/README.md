# Emerald preamp — switchable circuit trial, 23 Dec 2026

Based on UHG 0.4.83 (841828329462f415884686c997fc2765b0c536cb).
This is an isolated preamp trial, not a released amp model. No change to either UHG production edition.

One four-triode gain cascade plus cathode follower; two mechanically ganged 500k audio gain tracks. Gain A is always after stage 1. A relay places B after stage 2 (High Gain) or after stage 3 (Boutique Level). Single front panel voicing switch operates multiple relay contacts; this is not a claim a single DPDT can implement every component change. No invented nonlinear solver. Both voices share the same existing AC50Triode, AC50Link, SupplyNetwork and ToneStack primitives. One common 450V boundary and common 22k/22k/22k HT ladder with 33/22/22uF nodes were selected for this preamp-only comparison, not validated real amp rails.

Trial 3:
- Stage 1 plate 220k, cathode bypass 25uF common. Boutique 1.5k cathode, 1.5nF coupling, 1.5nF bright cap and 240k track shunt. HG 2.7k cathode, 470pF coupling, no bright cap, 1M wiper shunt, turbo direct series path.
- Stage 2 Boutique 220k/1.5k/100nF; HG 100k/2.7k/2.2uF. Coupling Boutique 22nF and 470k series with fixed Edge 100k/10nF; HG 1.5nF and no series pad.
- Stage 3 100k/1uF common, Boutique 1.5k or HG 2.7k, HG 680pF equivalent plate snubber. Common 10nF/470k driver coupling, Boutique B is here with 270k shunt. Common stage 4 100k/1.2k unbypassed, 56k follower.
- Shared TMB: 68k slope, 150pF treble, 22nF bass/mid, 1M bass, 250k treble, 25k mid. Loaded 1M audio master. No post-DSP EQ or gain normalisation.
- Power section not chosen; a common 50W power section independent of the voice switch is recommended. No full amp, UI, IR, live relay transition or CPU production validation yet. Switch resets state in offline trial; live switch must mute/ramp safely.

Reproduce from repository root:
```sh
b=$(mktemp -d)
g++ -O3 -std=c++17 -pthread emerald_trial.cpp -o "$b/emerald"
"$b/emerald" > "$b/emerald.csv"
g++ -O3 -std=c++17 emerald_eq.cpp -o "$b/eq"
"$b/eq" > "$b/eq.csv"
```

Trial 3 preamp comparison: 96 cases, 48 kHz, 4 gain settings, 2 input amplitudes (volts peak at preamp), 3 sine frequencies, 2 voices, native vs Emerald. Full preamp output volts, not dBFS. Same nominal master .5 and input rail; native master topology differs so absolute voltage is NOT level matched. Native Boutique Level follows the audio taper to simulate ganging; native HG has Turbo+Tight. Timing includes spectral analysis, not suitable for CPU claims. All outputs finite and within 300V bound. At .025V, 660 Hz and gain .5, Boutique 2.006V fundamental / 6.9% H2-H9 THD; HG 3.073V / 33.6% THD. At gain .25, relative 110Hz/660Hz fundamental: Boutique -11.2dB vs HG -15.4dB. At high gain the two voices still converge strongly as the common last stages clip; further low-gain/guitar/IMD and full power comparison needed. EQ-only mid sweep relative to noon: 660Hz -6.67/+3.27dB, 1kHz -9.98/+3.50dB, 80Hz -1.11/+0.85dB. No subjective listening validation.
