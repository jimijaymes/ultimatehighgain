# Power solver reuse in 0.4.74

Baseline 1c8de91a. Reuse the last primary voltage between samples and both screen voltages within a single feedback solve. The numerical guesses are bracketed and the upper rail is rechecked at cutoff. No feedback prediction, load cache or preamp changes. Economy and legacy KT88 bypass the new seeds.

GCC 14.2 -O3 -std=c++17 on Linux. Compile tests/power_seed_regression.cpp twice with -I pointing to each revision, using separate temporary build paths. Stdout contains 12 configurations x 4 modes x 6144 native digital output doubles. Stderr records case, mode, rate, feedback limits and maximum final-pass screen and primary residuals. Standard and Economy at 48 kHz, Light at 44.1 and Max at 96. Two-tone bursts with overload and silence. Maximum absolute delta 1.187e-7, aggregate RMS difference -165 dB relative to baseline. Economy and KT88 identical. Coupled residuals below 1e-7 V screen and 1e-5 V primary. Both builds reached feedback limits once each in Godzilla Light and Max and American Grey power with British Gold preamp in Max. Outstanding at baseline. No claim of Windows or host validation.

Trial c5d2636f variant 3 measured 10.9% lower median paired full engine CPU with instrumentation. Host results may differ.
