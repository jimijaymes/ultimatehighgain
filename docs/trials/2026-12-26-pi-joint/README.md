# Trial: simultaneous long-tailed-pair solve, 2026-12-26

Baseline: UHG 0.4.93, dfe4a3c09b5a505f6ef12e691b67610d8e59f996. Both
Reference and Power editions share the circuit code. Trial only; no release
version change or promotion. Keep Economy and Max on the existing nested
solver. No component values, tube current law, feedback topology, capacitor
integration or external tolerance changes. The LTP is still the existing
reduced-order triode model; this is increased numerical accuracy, not a new
physical triode model or proof of hardware accuracy.

Solve both plate-current equations and shared tail KCL in one guarded Newton
iteration, with analytic derivatives and elimination of the two current
corrections. Seed from last accepted internal sample; copy/replay semantics
remain intact. Initialization is unchanged. Require plate residuals below
1e-13 A and tail residual below 1e-8 V (baseline targets 1e-10 A / 1e-5 V).
Bound the iterative attempt to eight iterations. If guard fails, use the
original nested solve, then make one guarded tight refinement using its
result, retaining the original result if refinement fails. Separate
paraphase and cathodyne paths unchanged.

## Results

- Isolated LTP, 81 cases, 3 topologies, 48/192/384 kHz internal, low/mid/high
  levels, sine/two-tone/filtered noise and 3 synthetic same-sample replays:
  median 48.2% less CPU time (including residual instrumentation); all
  1,990,656 accepted replay solves reached tighter residual guard, including
  74,009 initial joint attempts that needed nested fallback/refinement.
  Maximum current residual 9.99987e-11 -> 9.99999e-14 A; max tail residual
  9.99999e-6 -> 9.98187e-9 V; worst RMS null -124.03 dB relative.
- 144 full-amp 48 kHz configurations, four high gain models, 2/4/8x FIR,
  three stimuli, two editions, Standard/Light: median 13.45% less CPU time,
  4 -> 0 outer feedback iteration-limit hits during recorded samples;
  worst full-amp RMS null -131.51 dB relative. Include 8x for diagnostic
  stress only (production UI currently supports up to 4x).
- 576-case control change matrix, 9 amp configurations, 1x 44.1 kHz,
  2x 48 kHz FIR, 4x 48 kHz IIR, 8x 96 kHz FIR, sine and filtered noise,
  all modes and both editions. Standard median 12.78% less CPU time,
  Light 10.60%; worst relative null -120.51 dB (Standard), -123.02 dB
  (Light). 288/288 Economy and Max cases bit-identical; feedback calls
  unchanged. Standard/Light 5 -> 4 feedback-limit hits, but several
  individual live-control-change cases regress (White Modern and British
  Diamond Modern). The per-case counts and peak 128-sample CPU times are in
  the CSV. This is not a release gate pass for those cases.
- 32 longer cases (four feedback models, 4x 48 kHz, two editions, two
  modes, low/high coherent 1 kHz, mute/overload/recovery): outer iteration
  limit events 134 -> 0; worst relative RMS null -128.53 dB; maximum
  H2..H24 THD difference 0.000007654 percentage points, max fundamental
  difference 0.0000002762 dB, idle supply delta <=4.61 microvolts and
  max idle plate current delta <=0.130 microamps. No nonfinite outputs
  or excessive amplitude in the harness. This is a numerical comparison,
  not a listening result.
- Stereo worker test: 120 configurations with exact serial/multicore
  parity, 12,000 dispatches passed.
- Alternatives: initial simultaneous solve with looser residuals increased
  feedback-limit events. Reusing per-feedback-iteration numerical seeds
  was faster in the isolated test but increased outer loop limit hits in
  the wider control-change grid (5 -> 14 in Standard/Light). Exact
  first-current/derivative replay cache was bit-identical in all 576 cases
  but no consistent speedup (median -0.83% saving); not recommended.

## Reproduction

Build executables in a fresh temporary directory; compare the same source
harness against baseline and trial headers. GCC C++17 -O3 -DNDEBUG,
-DUHG_ISOLATION for the full amp tests, -DUHG_PI_AUDIT for pi_isolated
(which compares the nested and joint paths within the trial). Use -I pointing
at the chosen source checkout. The three full amp harnesses take one
output filename for raw double samples and print CSV to stdout. The
control-change harness runs all modes; for this measurement it was split
into Standard/Light and Economy/Max invocations. Timing is Linux thread
CPU time per host sample, median of 128-sample blocks; some timing runs
were separated by other diagnostics. Absolute timing is indicative,
not DAW CPU load. No GUI/IR/host overhead. Benchmarks use mono amp paths;
the stereo test checks routing equivalence, not DAW CPU. No Windows VST3,
listening, comprehensive frequency/phase sweep or full release audit yet.
Do not promote without approval and remaining validation.

Model identifiers for short high-OS grid: 0 American Diamond Modern,
1 Velociraptor Modern, 2 Emerald, 3 American White. Longer spectrum grid
uses Diamond Vintage in place of Modern. Control-change grid additionally
uses 4 Diamond Vintage, 5 White Modern, 6 British Diamond Modern,
7 British Diamond with unlinked 30 W power amp, 8 American Tight.
Quality: 0 Standard, 1 Economy, 2 Light, 3 Max. Power=0 Reference, 1 Power.
Stimulus 0 sine, 1 two-tone, 2 filtered deterministic noise.

## Promotion: 0.4.94

User approved the tested Standard/Light solver on 2026-12-26. The trial's
DSP changes are promoted unchanged to the shared Reference/Power production
source. The additional uniform production regression completed all 840
configurations (three host rates, both editions, all modes, seven model
families, 1x/2x/4x FIR/IIR as applicable); integrated test.cpp smoke also
completed successfully. See the promotion logs. The reported individual
control-change outer-feedback limit exceptions remain; no physical
accuracy extension, Max change or oversampling feature was included in
this release. Windows VST3 packaging and DAW/listening remain to verify.
