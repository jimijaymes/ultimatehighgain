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


## Follow-up SIMD trial
Symmetric long FIR pair reduction plus SSE2 compared to scalar non-symmetric
and symmetric scalar, with per-thread CPU timing:
- long FIR: 88.2 ns (original scalar), 55.3 ns (symmetric scalar),
  38.8 ns (symmetric SSE2).
- 33/49 tap FIR remain scalar, since the previous short SIMD kernel was slower.
- Maximum error relative to original 1.33e-15. Opt-in remains off by default.
The SIMD-only audition also supports a separate improved-power build identity.

`uniform_cpu_compare.cpp` benchmarks matched full amp short FIR mixed and
uniform rate at 44.1/48/96 kHz. The optional argument enables the improved
power edition (48 kHz only). Columns: sample rate, engine, model (0 Diamond,
1 Velociraptor, 2 Emerald), preamp rate factor, power rate factor, FIR taps,
ns/host sample (thread CPU median of three blocks), peak and RMS. Synthetic
two-tone input, gain .75/master .5, one mono lane, no IR or GUI. Not a DAW
meter or whole lineup test; CPU is hardware/settings dependent.

The measured CSVs are `uniform_cpu_reference.csv` (72 cases) and
`uniform_cpu_power.csv` (36 cases); both use matched short FIRs and one
serial amp. No GPU or host processing included. Timing varies, so apparent
cost savings in individual runs need repeat verification.

`uniform_alias_compare.cpp` gives a separate coherent sine FFT proxy for the
reference edition (Light, 48 kHz, 1700/5000 Hz, gain .75/master .5).
`uniform_alias_reference.csv` records energy outside DC and integer harmonic
bins relative to harmonic energy, last 4800 samples after 9600 settling.
This includes nonharmonic dynamics, numerical noise and aliasing, and does not
measure alias components coincident with in-band harmonics. It is not
a pure alias measurement. Both tones show the greatest gain at 2x uniform;
higher ratios yield more circuit-dependent benefit.

## Production 0.4.89

Both independent UHG editions now use the shared full-rate path by default.
The OS selector is 1x (bypass), 2x (default), 4x; selectable short FIR or
the existing HIIR-style polyphase allpass. One interpolation before the
full amplifier and one decimation afterwards. No intermediate conversion.
Cabinet and existing diagnostic signal-check modes remain host rate.
FIR converter delays 0/16/24 samples; IIR approximate 0/2/3 samples.
Normal buffered processing retains its existing separately reported delay.
Long FIR symmetric SSE2 is enabled on supported x86 builds, with scalar
fallback; short filters remain scalar (faster in measured trials).
The earlier numbered releases and benchmark CSVs retain the mixed-rate
reference. No circuit/transformer/supply values or solver algorithms changed.
