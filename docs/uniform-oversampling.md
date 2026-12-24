# Uniform oversampling audition

Production mixed-rate defaults and both power editions remain unchanged.
Optional UHG_UNIFORM_OS uses full-rate preamp and power: 1/1, 2/2, 4/4,
8/8, 8/8 (Ultra). The intermediate converter is skipped. Short symmetric
halfband FIRs have 33 taps, or 49 for Ultra; delays 0, 16, 24, 28, 42 host
samples. UHG_UNIFORM_IIR instead uses existing allpass resampling with
approximate delays 0, 2, 3, 3, 3; phase delay varies with frequency.
Existing processing modes may add their own buffer delay. Cabinet processing
remains at the original rate. No amplifier circuit changes.

Build independent reference-power and improved-power plugin identities:
```
cmake -S . -B build-uniform -DUHG_BUILD_PLUGIN=ON -DUHG_UNIFORM_OS=ON -DUHG_PLUGIN_CODE_OVERRIDE=Euof -DUHG_PLUGIN_LABEL=Uniform-FIR -DUHG_EXPERIMENT_POWER_CODE=Eupf
cmake --build build-uniform --config Release --target UltimateHighGain_VST3 UltimateHighGainPower_VST3
```
Codes shown are examples; use unused codes (and a unique label) for each build.
For IIR enable UHG_UNIFORM_IIR and allocate separate identities.

UHG_SIMD_FIR is an independent opt-in SSE2 trial with scalar fallback.
Isolated 2x up/down kernel medians: long FIR scalar 104.3 ns / SSE2 60.3 ns;
33 tap scalar 10.6 ns / SSE2 12.3 ns; 49 tap scalar 15.9 ns / SSE2 19.1 ns.
Maximum difference across these three kernels 1.33e-15. Not full amp CPU.
Short FIR is faster scalar on this test machine, so SIMD stays off by default.
Full-amp SIMD (triode or power solving) is not implemented.

Validation: Light American Diamond full-rate 2/4/8x at 44.1/48/96 kHz,
allpass, FIR33 and FIR49 (27 configurations) passed finite/bounded signal
checks. Processor syntax checked; full Windows VST3, full family/quality
matrix, THD/aliasing, transients and callback deadline tests pending.
