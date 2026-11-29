# Circuit reference and validation ledger

Initial references, not yet independently revalidated in this commit:
- Marshall 2204 service voltage chart: https://el34world.com/charts/Schematics/Files/Marshall/Marshall_jcm800_2204_lead_series.pdf — previously reported 468 V HT, 390 V PI rail, 253/251 V PI plates; verify revision and mains conditions.
- Marshall factory drawing: https://schematicheaven.net/marshallamps/jcm800_50w_4010.pdf
- Valve gain stage and grid current: https://www.valvewizard.co.uk/Common_Gain_Stage.pdf
- AC30: prior schematic research suggests shared 47–50 or 80–82 ohm cathode resistance, 250 uF bypass, 100 ohm individual screen resistors and 4k primary. Exact revision and measured distortion curves remain to be sourced.
- SLO, Peavey, EVH, VHT, Rectifier Vintage/Modern, Mini Rectifier, AC50: measured operating points and distortion curves pending. Do not treat model values as measurements.

## Diagnostic interpretation
Stage sweep is 48 kHz / 1 kHz, input before master (0.5) except direct-grid path. Path 0 native loaded circuit, path 1 unloaded PI-only (output is digitally scaled), path 2 direct drive into grid coupling, PI bypassed for output purposes, reactive load, feedback disabled. Economy is linear output stage; unavailable grid/primary nodes omitted. PI outputs are model drive voltages, not a fully bidirectionally loaded physical PI. Grid current is inferred from implemented conducting grid-stop branch. Capacitor charge variable is voltage. Harmonic cosine/sine coefficients use common input phase; compare absolute amplitudes and phase, interpolate matched output levels offline. Screen residual is worst evaluated fallback solve, not final-only; accepted Light lookup residual bounded by 0.05 V and not recorded. No hardware accuracy claims until reference conditions are verified.
