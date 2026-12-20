# DSP modelling and solver policy

## Development entry point
Read [PROJECT_STATE.md](PROJECT_STATE.md) first for current navigation and reusable test entry points. Prefer targeted source retrieval, compact measurement summaries and existing runners; expand coverage when the physical modelling and validation policy below requires it. Do not recreate historical context or scan unrelated workflows by default.

This policy applies to all existing and future UHG amplifier models, trial implementations and production changes.

## Shared physics, circuit-specific topology

- The amplifier-specific inputs are the actual circuit architecture, component values, tube types/characteristics, supply network, bias, switching, transformer and feedback topology. Do not fork the numerical implementation merely because the amplifier name or channel changes.
- Maintain common reusable implementations for triode and power-tube current laws, grid conduction, coupled driver/cathode followers, passive network/coupling and loading, clipping devices, phase-inverter and power-grid coupling, and supply/feedback solving. A distinct physical topology may assemble these primitives differently.
- When implementing a new amplifier, start with the currently approved shared implementations and circuit-specific values. Do not resurrect obsolete approximations or invent a parallel solver without a documented reason.
- When the user explicitly requests and approves adoption of a better shared modelling method, audit all relevant existing amplifier paths and migrate applicable paths within the authorized scope. A request to test, compare, research or identify a better method is not authorization to change production. Record any justified exception (different physical behaviour or measured accuracy/performance constraint); do not leave accidental family-specific legacy solvers.
- When asked to implement or improve a solver, prefer the most physically accurate validated method that meets the real-time CPU and stability requirements. Do not automatically replace an approved solver merely because a more accurate or faster alternative is found. Keep existing approved solver choices unless the user explicitly authorizes a change. Reuse and improve existing optimized solvers; a more expensive reference solve may be used for offline validation. Economy/Standard/Max may use different numerical accuracy budgets when explicitly validated, not arbitrary amplifier-specific physics.
- Keep circuit component changes separate from solver changes so their effects can be isolated. Do not compensate for a modelling or routing defect by arbitrary gain scaling, HT changes, or clipping thresholds.

## Approval and validation

- Experimental solvers and provisional component/current-law values are not approved merely because a CI job succeeds. Compare against the authorized production baseline and a converged reference or credible physical evidence. Verify DC operating points, absolute voltage/current bounds where applicable, KCL/residuals, grid current/loading, frequency/phase response, harmonics/THD/IMD, transient and overload/recovery behaviour, and numerical stability.
- Use matched controls, signal levels, sample rates, oversampling, load and supply conditions; compare both isolated blocks and full amplifiers with their native feedback. Record measurement nodes and units. Distinguish speaker voltage/power from normalized digital output. Verify channel routing and bypass parity.
- Benchmark processing cost at representative and worst-case settings across affected amplifier families, including supported accuracy modes. Evaluate convergence and spikes, not only average CPU. Prefer optimized shared algorithms over duplicate implementations.
- Preserve the authorized production baseline while testing. Report regressions, provisional assumptions, and coverage gaps. Promote only validated changes after user approval; version production builds for A/B comparisons.
- Keep a record of the approved common solver, affected paths, validation results and any exceptions when migrating or adding a model.

Current work on coupled cathode followers, PI port loading and passive mixers is experimental; no new solver is designated approved by this document.


## Mandatory diagnostic build paths
Never compile diagnostic executables into the repository root (especially `-o audit`, since `audit/` is a tracked directory). In GitHub Actions use a unique executable path under `$RUNNER_TEMP`, e.g. `g++ -std=c++17 -O3 test.cpp -o "$RUNNER_TEMP/uhg_test"` and execute `"$RUNNER_TEMP/uhg_test"`. For local shell tests use `mktemp -d` and build inside that directory. Check existing paths before creating any workflow. Verify compilation and execution status before reporting results. Apply this rule to every new or modified diagnostic workflow, including automated audits.

## Master volume topology (user requirement)
No generic digital master attenuation anywhere in the simulated amplifier signal path, hidden or visible. Each master must be modelled at its actual circuit position with its component resistance, taper, loading and coupling. Non-master-volume circuits must bypass generic master attenuation entirely, in every processing mode. Optional masters on NMV amps require an explicitly approved physical circuit model. Digital Output remains separate after the amplifier simulation. Audit full, split, preamp-only and economy paths; preserve circuit-specific masters and validate gain structure before release.
