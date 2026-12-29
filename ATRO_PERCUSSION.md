# Atrociraptor German — percussive revision 5
Only the German voice changes; same topology and realistic standard parts.
- Input cathode bypass: 47uF -> 2.2uF (finite low-frequency degeneration).
- Warm stage cathode resistor: 680R -> 1.5k, retain 1uF bypass and 120k plate.
- Recovery stage: remove 2.2uF bypass, retain 680R cathode and 120k plate.
- No extra clipping, compression, EQ, switch or gain stage. Fixed E12 Recovery Low/High divider unchanged.

30 candidates including baseline, at Recovery Low, 35% THD matching and Gain 8. Four finalists including baseline measured in both Recovery states at Gain 5/8/10 and matched THD. All preamp-only at 48 kHz, 400V, master/TMB 5, Bright/Smooth off. No external cabinet, power amplifier, audio listening or hardware validation. Data: atro_percussion_results.csv. Run:
```
g++ -O3 -std=c++17 -pthread atro_percussion.cpp -o /tmp/atro_percussion
/tmp/atro_percussion
/tmp/atro_percussion validate
```
Synthetic 100Hz pluck with 200/400Hz overtones and 60ms duration, 40ms gap, four repetitions. Attack vs body = AC RMS 0–10ms relative to 30–40ms, so larger values indicate more contrast, not necessarily more absolute attack level. Matching uses 100mV peak 1kHz THD. Small-signal frequency response relative to 1kHz at 1mV peak.

Gain 8:
| Recovery | Attack/body before -> after | THD before -> after | 100Hz change | 250Hz change |
|---|---|---|---|---|
| Low | +1.53 -> +2.69dB | 53.70 -> 52.57% | -0.59dB | +0.41dB |
| High | +0.08 -> +1.18dB | 54.35 -> 54.89% | -0.60dB | +0.39dB |

At matched 35% THD, attack/body increases from ~4.07 to 4.21dB in both settings, and 200ms 1kHz exponential decay increases in magnitude from -7.51 to -8.17dB (Low), -7.43 to -7.97dB (High). Exact gain 5 distortion drops from 39.32 to 35.07% Low, 45.35 to 42.74% High. At Gain 10, THD drops from 58.69 to 57.05% Low, 59.17 to 57.56% High and pluck attack/body is essentially unchanged due to saturation. Absolute initial pluck RMS at gain 8 drops approximately 0.9dB Low / 0.46dB High; do not claim louder attack. Low-burst steady-tone attack/body also does not improve consistently. This is an increase in pick-versus-body contrast mainly at high but not maximum gain; not evidence of louder bass transients or universal improvement. V1 1uF candidates produced higher contrast but sacrificed more bass; retained 2.2uF/input with unbypassed recovery for tonal balance.

Regression: compare the new actual header against revision 4 with the three selected component changes externally applied only in German, across Normal/Crunch/German, Low/High/live switch, Smooth/Bright off/on, Gain 2/5/8/10, 300mV sine and filtered noise. Normal/Crunch reference unmodified. Historical header can be retrieved from ae47b3b618f26ffef42adb32a2c8fbb4151b1f6a; instructions in atro_percussion_regression.cpp.
