# Quadratic Koren softplus, 0.4.75

Baseline ce5af639. Standard, Light and Economy select a shared 32769-double table in the engine step and preamp-only path. Evaluate softplus on the negative half with three-point quadratic interpolation and use the derivative of the same interpolant. Max retains the analytical evaluation. No solver tolerance changes. The narrower 8192-interval experimental table added one feedback exhaustion each in Standard and Light and was replaced.

GCC 14.2 Linux -O3 -std=c++17. Compile tests/koren_mode_render.cpp with -I pointing to each revision into separate temporary paths. Stdout is digital engine output in native doubles. Stderr logs mode, case, rate, full path flag, block, thread CPU ns and cumulative feedback limits. Cases cover 10 configurations at 44.1/48/96 kHz in preamp and full paths, 128 frames per block, gain and treble change, two-tone drive, overload and silence. No host resampling or Windows validation. Max bit-identical. Feedback limit totals Standard 3 to 3, Light 3 to 3, Economy 1 to 0, Max 4 to 4. These baseline limits remain outstanding. CTest koren_lookup checks the approximation and scope restoration.

Separate binaries showed considerable timing drift even on Max. Alternating the analytical and lookup paths in one process gave these local results. Columns are mode (0 Standard, 1 Light, 2 Economy), path (0 preamp, 1 full), median paired CPU and pooled p95 changes in percent, relative RMS error in dB, absolute peak difference and feedback limits.

```
0 0 cpu%,p95% -9.93 -11.91 err dB pooled/worst -159.81 -144.13 peak 2.594e-07 limits 0.0 0.0
0 1 cpu%,p95% -5.16 -3.16 err dB pooled/worst -126.22 -111.76 peak 5.984e-05 limits 3.0 3.0
1 0 cpu%,p95% -10.47 -14.17 err dB pooled/worst -160.57 -144.13 peak 2.181e-07 limits 0.0 0.0
1 1 cpu%,p95% -4.03 0.21 err dB pooled/worst -126.3 -111.76 peak 5.984e-05 limits 3.0 3.0
2 0 cpu%,p95% -9.85 -14.86 err dB pooled/worst -160.57 -144.13 peak 2.181e-07 limits 0.0 0.0
2 1 cpu%,p95% -4.76 -3.39 err dB pooled/worst -119.09 -108.58 peak 0.0002869 limits 1.0 0.0
```
