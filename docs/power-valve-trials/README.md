# UHG 0.4.90 power valve trials

Experimental only. Baseline 7fecdbc5ecb14260cc7069702af52f703b68f0e9. Production files unmodified. The separate derivative.patch is the strongest standalone candidate. It uses the plate and screen currents' grid derivatives, corrects them for screen resistance and reflected primary load and predicts the next primary voltage from the two grid changes during a feedback replay. The bracket, residual tests and physical state remain in place. It does not replace the outer secant method.

## Results

Median paired CPU time reductions across the four feedback settings at 48 kHz 2x, including both editions and three qualities. Positive means faster. Linux AMD EPYC 9V74, g++ 14.2 -O3 -ffp-contract=off, thread CPU clock. 256 warm-up samples and 768 timed host samples per case, randomized case and variant order on the same logical core. No audit counters in timing builds. The full timing includes preamp, power amp, sample-rate conversion and synthetic input calculation. Excludes plugin, cabinet and DAW overhead. Timing variance is substantial. These are short screening measurements.

|Trial|Full DSP %|Power section %|
|---|---:|---:|
|grad, grid derivative reuse|3.59|6.99|
|reuse, fixed load and transformer history per sample|0.12|0.47|
|simd, paired SSE2 double with independent screen convergence and scalar table lookups|0.06|0.79|
|grad, follow-up|5.06|6.12|
|gradreuse, follow-up|6.45|7.75|

The first three rows used ten rounds, the last two six. Savings from adding fixed-load reuse to grad are uncertain. The 48 kHz grid derivative trial reduced primary residual evaluations from 983423 to 769428 and valve-current calls from 3845250 to 3103877 across feedback cases. Outer feedback calls were nearly unchanged. The paired kernel still has divergent iteration counts, table loads and scalar checks. SIMD and reuse separately matched baseline exactly on the measured outputs. The derivative candidate's worst relative RMS deviation was -135.79 dB. Both the candidate and baseline exhausted the outer solver twice in the 44.1 kHz 4x driven Velociraptor Power test. No evidence of improved physical accuracy.

The additional warm trial seeded the phase inverter cathode from the preceding replay without changing the supply history. It exhausted 2756 times. Tightening PI tolerances (warmtight) reduced that to four with no timing benefit. tight alone also exhausted four times. Reject those options. strict is a numerical reference with a 1e-7 V power tolerance only. It exhausted three times, so it is not exact ground truth.

## Reading the data

Model 0 Velociraptor, 1 Emerald 80k, 2 Emerald 330k, 3 American White, 4 American Diamond Early Red open-loop control. Power 0 Reference, 1 Power. Mode 0 Light, 1 Standard, 2 Max. All use reactive load I and FIR33 where oversampled. Accuracy runs use 768 warm-up then 2048 measured samples. Stress couples high gain and master with a gated input at 44.1 kHz 4x and 96 kHz 1x. Nominal is 48 kHz 2x. Rates are not independently varied. Relative errors are linear RMS ratios. Screen and primary residual maxima only sample the last internal substep per host sample. Timings in timings.csv and followup.csv use nanoseconds per host sample. No listening tests, Windows plugin benchmarks or TRIDENT rack timings.

## Reproduction

Copy this folder to a fresh temporary directory and copy root UHG headers into its base/ subdirectory. Run in the temporary directory under Linux with Python 3 and NumPy. The interleaved runner uses CPU 3, adjust affinity for the host. gen.py creates standalone copies. Use the supplied baseline headers from the branch root without first applying derivative.patch.

```sh
for v in base grad reuse simd warm gradreusewarm tight warmtight gradreuse; do
  if [ "$v" != base ]; then python gen.py "$v"; fi
  bash build "$v"
done
base/run strict.bin 1 1e-7 > strict.csv
for v in base grad; do
  python counts.py "$v"
  g++ -O2 -std=c++17 -ffp-contract=off -pthread "$v-count/count.cpp" -o "$v-count/run"
  "$v-count/run" /dev/null 1 > "$v-count/count.csv"
done
python summarize.py
bash inter.sh base grad reuse simd warm gradreusewarm
for v in gradreuse tight warmtight; do
  g++ -std=c++17 -pthread -O3 -ffp-contract=off -I"$v" harness/inter.cpp -o "$v/inter"
done
python followup.py base grad gradreuse tight warmtight
python analyze.py
python follow_analysis.py
```
