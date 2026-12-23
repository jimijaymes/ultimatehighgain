# Emerald power comparison — Trial 6

Compare Diamond High Gain (turbo and tight), Boutique High Gain, and both Emerald voices with Diamond Modern 50W and Boutique 50W. Reference and Power editions are both tested. No production changes.

Light solver, 48 kHz, 1x, reactive load I, no cabinet IR, solid-state rectification, neutral TMB. Matrix: 4 paths × 2 power stages × 2 editions × 3 operating points × 8 frequencies = 384 cases. Inputs: clean (gain .3, master .25, normalized input peak .001); low master (.7, .25, .025); high master (.7, .85, .025). Frequencies: 80, 160, 330, 660, 1000, 2000, 4000, 6000 Hz. Native preamp rails and master circuits differ; Emerald shared rail is 450 V. Same knob positions are not level matched. Output fundamental is peak speaker voltage; do not infer wattage from it with reactive loading. THD is H2–H10 below Nyquist and not directly comparable across varying harmonic bandwidths. -300 dBc denotes the numerical floor or an unmeasured harmonic.

Direct PI/power sweep: 0.1, 0.25, 0.5, 1, 2, 4, 8, 16, 32 V peak; 80, 330 and 1000 Hz; two stages and both editions (108 cases). All outputs finite, but seven exhausted feedback iterations in the matrix and two in direct sweep. Not a listening or CPU benchmark.

Power edition at 330 Hz: direct 2 V input produces 20.88 V fundamental and 1.93% THD with Modern, 23.79 V and 11.98% with Boutique. At 32 V input, 33.50 V and 37.1% versus 27.54 V and 41.97%. Modern has more headroom and Boutique greater sensitivity and earlier compression. Emerald's high-master handoff is substantially larger than that of the parent circuits; refine master loading if needed after listening. Modern recommended as a default for preserving preamp voicing, not yet selected in production.

Raw data: power-comparison.csv and power-headroom.csv. Reproduce with the C++ sources at repository root and the Trial 6 EmeraldPreamp.h.
