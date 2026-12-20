# Light experiments relative to 0.4.75

Run bash trials/light-0475/run.sh with GCC, patch and NumPy on Linux. Diagnostic switches are unscoped in the temporary build and the harness uses LightEngine only. No plugin changes.

light.txt first field is mask. Add 1 for quadratic x^0.4 using sqrt-spaced samples with pow fallback, 2 for 10 nA selected preamp residuals, 4 for 1e-4 V feedback and primary residuals. Second field 0 preamp, 1 full. Median paired 128-frame thread CPU percent change and pooled p95 percent change, RMS difference in dB relative to reference pooled and worst case, absolute digital peak difference, baseline and trial feedback limits. Ten cases at 48 and 96 kHz with gain changes, two-tone drive and overload. No DI, OS or host testing.

Prefer mask 5 for extended validation. Mask 7 reduced median CPU further but raised the worst full waveform error to -54.86 dB relative. Relaxing the convergence test can reduce recorded limits without increasing accuracy. Check absolute residuals against a high-precision reference before release.