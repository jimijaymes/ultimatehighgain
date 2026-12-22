# TRIDENT / feedback predictor / transformer and supply trials

Baseline: 5620c81ce131f9daf647d42351269e0b5cefc8a7 (UHG 0.4.81).
Date: 2026-12-22. No changes are approved for production. The default UHG DSP remains off for all three experimental switches. Existing mixer and GUI controls remain intact.

## TRIDENT 0.1.0
Separate VST3 target, separate plugin ID. Three fixed mono amp signal paths, using the shared Light engines, not three duplicated stereo amps. Defaults: early red American Diamond Modern, Velociraptor Modded 80s (modern feedback power stage, boost/smooth/bright off), Boutique High Gain with other channel down and native master enabled. These are provisional fixed voicings for listening; no invented new amp solver. Boutique has no physical mid/NFB presence controls: explicitly labelled Mix Mid/Mix Presence are post-cab EQ instead of pretending they are physical circuit controls. Gain, bass, treble, master remain native controls.

Per strip: input L/R/mono sum, on, solo, native amp controls, one mono (first channel) imported IR, bypass, 12 dB/oct asymptotic HP/LP, manual 0–20 ms fractional alignment, polarity inversion, constant-power pan and level fader. Embeds imported IR bytes in state, IR decode on loader/state thread; convolution update via JUCE queue and try-lock; preallocated scratch. Disabled/unsoloed/silent-level paths are skipped after a 20 ms gain transition, with state frozen rather than reset. All three enabled by default; no extra amp instance for stereo. Mono output ignores pan to maintain lane level. No automatic phase-match algorithm yet. No worker threads or allocations for amp processing in the callback; convolution queue and host state lifecycle need real host validation. No limiter: clipping is possible with extreme summing levels, use output trim.

Low build uses existing UHG Low 1x/1x AA filtering, zero reported processing latency; 2x comparison build uses existing Medium 2x pre / 1x power FIR and reports 32 samples. 1x is faster but increases aliasing relative to 2x. Both need listening/alias tests. 1x/2x are distinct plugin IDs (Trd1/Trd2).
- At 48 kHz, 1x Light, 0.025 normalized multitone input, three lane sum 50.69% (predictor on); at 0.15 sum 52.72%. This excludes IR, post-processing, GUI, DAW overhead, and real-time buffer spikes; these percentages reflect one processing budget in the test environment, not system-wide CPU.
- At 96 kHz, 1x sums 102.73% / 95.19% respectively; not yet reliably viable on one processing thread. Use 48 kHz / fewer lanes for trial, or further optimise.
- The earlier 2x data in trident_cpu_48k.csv and trident_cpu_96k.csv are equivalent fixed preFactor=2 builds; full presence of each amp, excludes IR and mixing. Benchmark is median of three alternating paired runs, UHG baseline solver vs predictor trial.
- CPU figures vary with host scheduling; use measured ns/sample rather than inferring machine-wide CPU.

## Feedback predictor — numerical trial, not a new circuit
The closed-loop feedback solver replays the entire physical power stage. Seed the same-sample terminal root from previous two accepted samples and reuse the previous negative residual derivative for the first correction. The existing bracket, fallback, coupled plate/screen solver, tolerance and accepted-state commit remain unchanged. Open-loop circuits do not use this trial. No relaxed error tolerance. UHG experimental builds apply only to Standard/Light, not Max/Economy.

200 ms matched power-only windows following 100 ms warmup at 48/96 kHz, 11 native power models, Standard/Light, two-tone (82 and 147 Hz) at .1 and 2.0 normalized input in direct mode. Variant 0 = baseline; 1 = feedback predictor; 2 = nonlinear iron; 3 = no NFB; 4 = rectified supply. Values are isolated power-stage costs, not full amp costs. Feedback trials/sample counts include detail replays. At 48 kHz no exhaustion in baseline/predictor; at 96 kHz five exhausted iterations total each. Maximum relative RMS error of predictor across those cases 6.974e-6.
Full-amp CPU audit covers 30 representative named voicings, Standard and Light, existing Low oversampling (1x/1x), fixed gain .65 master .35 input .06, alternating 3-run medians. It is not a complete switch permutation or rig/DAW benchmark.
Example Light 48k: Velociraptor 80s 25.97 -> 18.31%; Godzilla 27.79 -> 21.33%; Rectifier red vintage 25.21 -> 18.47%. Max relative RMS error across 60 full-amp rows 4.051e-6. Raw absolute wall timing saved.
No claim of historical CPU regression because historical raw results were not recovered; baseline is current 0.4.81.

## Output iron
Introduce primary-referred magnetic flux linkage and a positive differential inductance in the existing primary load-line companion, not a secondary clipper. A cubic odd current-flux relation and backward-Euler locally tangent-linearized branch generate load-dependent LF compression and transient effects. The actual resulting terminal voltage enters the existing feedback loop; physical flux restores on replay and advances only on accepted solve. Provisional distinct L/knee parameters for power families, and AC50 Mk II/III/IV, 100W/Modern; no extra UI iron selector. Separate DC30-inspired Boutique and AC30 power profiles. This borrows the existing Saturator concept of voltage-driven flux, not its post-signal waveshaper. No measured iron B-H curves or hysteresis fitting. Core saturation only; real winding resistance/leakage, hysteresis, frequency response and saturation thresholds require measured or schematic-backed values and a converged nonlinear reference.

82 Hz driven burst, node units V, A, V*s. At Light 48k the AC30-inspired power model's late speaker RMS falls from 26.0 V to 16.8 V with the provisional core trial; British Gold falls from 48.0 to 45.0 V. This illustrates meaningful low-frequency differentiation, not validated tonal superiority. The effect may be too strong. Full regression, frequency/harmonics/IMD and calibration remain mandatory.

## Rectified supply
Independent trial: full-wave charging source, configured 50 Hz mains by default, existing reservoir capacitance, series source resistance and diode conduction/discharge updated once per sample. No injected or synthesized ghost notes. The rectifier phase is held fixed during feedback replays, voltage updates commit on the accepted solve. Existing PI/filtering responds to the resulting rail. Provisional source voltage/resistance, **not calibrated**. The transient data show materially shifted idle B+ and high ripple (British Gold idle +17.5 V, ~33.7 Vpp; driven ~82.9 Vpp). Do not enable this globally before matching actual idle voltages, reservoir current, rectifier conduction and revision-specific filtering. Do not assume ghost-note behaviour is accurate. Economy's reduced linear path is left unchanged for the transformer/ripple experiments.

## Reproducible builds
CMake with UHG_BUILD_PLUGIN=ON, target Trident_VST3. Add TRIDENT_PREAMP_2X=ON for separate Medium build.
For UHG isolated trial builds, use unique plugin code and label; e.g.
- Predictor only: -DUHG_PLUGIN_CODE_OVERRIDE=E6f1 -DUHG_PLUGIN_LABEL=FeedbackTrial -DUHG_TRIAL_FEEDBACK=ON
- Iron only: -DUHG_PLUGIN_CODE_OVERRIDE=E6t1 -DUHG_PLUGIN_LABEL=IronTrial -DUHG_TRIAL_TRANSFORMER=ON
- Ripple only: -DUHG_PLUGIN_CODE_OVERRIDE=E6r1 -DUHG_PLUGIN_LABEL=RippleTrial -DUHG_TRIAL_RECTIFIED_SUPPLY=ON
Each option is independent; do not combine until isolated tests pass.
Existing UHG panel layout/controls unchanged; small material/contrast refinements in trial.
Targets: trident_dsp_test, trident_cpu_audit [sample-rate] [1|2], feedback_transformer_trial [sample-rate], full_amp_cpu_trial [sample-rate], transformer_transient_trial. Reuse targeted-dsp workflow.
Existing 48-case power_seed_regression PCM and residual log compare bit-for-bit with 5620c81 when all trial flags are disabled. JUCE 8.0.6 header syntax check passed for both plugin sources; no locally linked Windows VST3 or DAW test at this point.
