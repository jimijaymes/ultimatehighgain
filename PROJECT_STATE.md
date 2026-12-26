# UHG project state — start here

Snapshot: 2026-12-26. Current CMake version: 0.4.94. This is a navigation and development guide, not evidence that every experiment is approved.

## Production audition editions (0.4.83 onward)
- Both VST3s are generated from the **same main source tree and release version**. Reference (P-code namespace) retains the accepted power modelling; Power (Q-code namespace) activates the alternate supply and transformer profile policy in PowerEdition.h. The only edition-specific changes must be the power audition implementation, identity, and smoothing selector.
- All unrelated changes (preamp circuits, optimizations, UI, IR, routing) must be applied once to shared source and tested in both builds. Do not fork release branches or copy solvers between editions.
- Keep the reference unchanged until listening approval of the alternative; both build artifacts are uploaded by the Windows build workflow. Economy stays on the accepted low-cost path. See docs/power-editions-0483/README.md.

Uniform oversampling in 0.4.89: 1x/2x/4x, default 2x FIR, selectable HIIR-style allpass; both power editions share the same path. See docs/uniform-oversampling.md and uniform_production_test.cpp.

## Precision Koren current lookup (0.4.93)
Standard and Light use the shared exponent/mantissa Koren power term in full and preamp-only processing. Economy and Max retain their approved paths. No circuit values change. See docs/trials/2026-12-26-high-os/release/README.md and koren_precision_test.cpp.

## Guarded simultaneous LTP solver (0.4.94)
User approved on 2026-12-26. Standard and Light now use the simultaneous two-plate-current/shared-tail solver, with tighter residual guards and the original nested fallback. Economy and Max retain the approved nested solve; paraphase and cathodyne are unchanged. Both production editions share this implementation. No circuit or feedback tolerances changed. See docs/trials/2026-12-26-pi-joint/README.md for measured costs, residuals, remaining control-change convergence exceptions and reproduction; 840-config uniform and integrated smoke tests passed on the trial before promotion. Windows packaging/listening remain unverified at promotion.

## Production scheduling in 0.4.92
ChannelPath in MixedRate.h keeps preamp and power processing together. ChannelWorker.h dispatches independent stereo channels or separate mono-fed IRs. The legacy Split pipeline is only for historical diagnostics. The Processing mode parameter keeps indices 0 Serial, 1 Multicore, 2 Offline MC. FIR/HIIR latency is independent of threading. Run channel_worker_test and both routing audits.

## First steps for every development task
- Read this file and AGENTS.md first. Inspect only the relevant source symbols and current branch/commit.
- Resolve the current main SHA and CMake version when needed. Main HEAD is not necessarily the last user-approved DSP baseline; obtain the approved baseline for the specific experiment from its task or approval record.
- Other sessions and automated audits may be working concurrently. Do not overwrite their branches or promote unapproved changes.
- Do not scan the full workflow directory, README history, or raw artifacts unless the task actually requires it.

## Source map
- Preamp.h: preamp circuits, stage topology, loading and shared preamp solvers.
- Amp.h: amplifier engine and integration; locate the relevant processing and control paths here.
- CMakeLists.txt: version and executable targets; authoritative list of registered tests.
- AGENTS.md: mandatory physical modelling, approval, validation and diagnostic build policy.
- docs/: selected detailed design and validation records.
- README.md: historical development log; not a reliable current-state summary by itself.

## Testing entry points
- .github/workflows/targeted-dsp.yml: manual reusable runner for existing CMake executable targets. Inputs: targets (space-separated), arguments (JSON string array), timeout_seconds. One configure/build per run, compact exit summary and raw artifacts. Newly added; execution not yet verified.
- .github/workflows/build.yml: Windows VST3 packaging on main code pushes or manual dispatch; no unrelated diagnostics.
- .github/workflows/release-audit.yml: existing broad audit; inspect coverage before using as a release gate.
- Existing historical workflows remain available until unique harnesses and active dependencies are migrated. Do not create another one-off workflow if a reusable runner suffices.

| Task | Existing executable targets to consider |
|---|---|
| Quick integrated smoke | quick_test |
| Preamp changes | preamp_test, architecture_test, jose_test, extra_test, shared_test, stock_test, evh_test (select affected tests) |
| Power/feedback changes | presence_test, tube_test, power_diagnostics, feedback_stability, bias_audit |
| CPU comparison | paired_benchmark, light_compare |
| Stability | stability_test |
| AC30 investigation | ac30_settling, ac30_isolation |
| Calibration | calibration |

These are candidate entry points, not claims of comprehensive coverage. Check each harness's actual scope and argument support before running it. For a new measurement, prefer a reusable executable with explicit model, controls, input level, rate and mode options. Preserve absolute units, baseline identity and raw data.

## Efficient development protocol
1. Identify affected circuit or shared solver and authorized scope.
2. Build once and run the smallest relevant smoke/measurement set.
3. For DSP changes compare matched baseline/trial results; broaden coverage for shared paths and numerical changes as required by AGENTS.md.
4. Report compact metrics, failures, coverage and artifact links; fetch raw logs only to diagnose anomalies. Do not treat exit status alone as tonal or numerical validation.
5. Run broad release regression before promotion, not after every unrelated edit. Retain the approved baseline and obtain user approval for DSP promotion.
6. Update this file only when durable navigation, approved state or testing entry points change; keep detailed measurements in artifacts or focused docs.

## Current infrastructure work
- Packaging and executable preflight triggers have been narrowed.
- Reusable targeted runner added; validate before relying on it.
- Historical workflow consolidation and unified release gate remain outstanding.
- Do not remove active automation dependencies or unique inline measurement harnesses without checking them first.

## Economy optimisation coverage (0.4.77)
Apply approved shared and Light CPU optimisations to Economy where applicable. Keep cheaper existing paths when they already save more CPU. Compare matched Economy waveforms, solver limits and timings before promotion. Include both two-tone and filtered white noise. Economy retains its reduced power stage. See docs/economy-0477.md.

