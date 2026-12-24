# Feedback solver and channel scheduling trials

UHG 0.4.90 and TRIDENT 0.1.19 baseline. The grad candidate became UHG 0.4.91 and TRIDENT 0.1.20. All other variants remain experiments. Linux AMD EPYC, g++ 14.2, -O3 -ffp-contract=off -pthread -std=c++17. No Windows host or cabinet convolution. These runs measure engine DSP, with variable shared-host scheduling.

## Solver

outer.csv uses ten rounds of randomized 48 kHz 2x CPU timings. See parent folder for model IDs and method. Median paired full DSP and power CPU savings across feedback models were 4.74% and 8.33% for grad, 5.48% and 8.97% with fixed load reuse, 6.14% and 11.67% for outer. The fixed load contribution remains difficult to distinguish. The outer candidate uses the previous grid sensitivity and instantaneous loaded valve derivatives to predict a first feedback correction, with the original bounded secant safeguards. It remains experimental.

wider.csv has 288 matched runs per variant, 768 warm-up and 1024 measured host samples, both power editions, three detailed qualities and three drive/rate settings. IDs 0 through 4 are in the parent README. IDs 5 through 15 select unlinked PowerModel values 0 through 10. Worst relative RMS change was -133.02 dB for grad and -122.62 dB for outer. The baseline and grad hit the iteration limit 29 times each, outer 28. All outputs were finite. The relative errors compare against production. They do not measure physical fidelity.

## Parallel processing

For grad/stereo.csv the UHG Light Power edition runs independent Emerald stereo engines at 80k with one worker for the right channel in the experimental low-latency path. tri/lanes.csv uses TRIDENT 0.1.19 and trigrad/lanes.csv uses the derivative candidate with the existing optional multicore scheduler and all three amps. For all three files the columns are block size, block index, serial wall microseconds, parallel wall microseconds, serial process CPU microseconds and parallel process CPU microseconds. CPU counters include worker overhead and can be noisy over short blocks. Each run compares the outputs byte for byte. 80 measured blocks per size at 48 kHz 2x FIR. Threads allowed on logical CPUs 2,3,4. UHG median elapsed reductions were 37/43/44% for blocks 64/128/256, TRIDENT candidate 20/19/30%. Missed deadlines occurred even with parallelism, so no new parallel mode is enabled. The UHG test worker uses a timed condition-variable wait and is a prototype only.

pairfull.csv runs separate push and pull valve evaluations within each primary residual in a real amp, using a busy-waiting helper on a two-CPU affinity mask. Columns are threaded flag, repetition, model, edition, mode, full wall ns/frame, power wall ns/frame and output checksum. Median paired power-time ratios versus serial were 1.62, 1.33 and 1.73 for Velociraptor, Emerald and White. Checksums matched. Other compilations overlapped part of the run. The per-iteration synchronisation cost is high.

## Reproduction

Use the parent instructions in a temporary directory, then overlay this folder there. Make tri from the 0.1.19 TRIDENT tree and trigrad from the same tree with derivative.patch applied inside core. Run outer.py and threadpair.py. Use harness/inter.cpp in each solver folder as in the parent instructions, then run compare_outer.py and outer_report.py. Compile harness/wider.cpp with -Ibase, -Igrad and -Iouter separately and call each executable with its folder/w.bin and 1 as arguments, redirecting stdout to folder/w.csv. Run export.py. Compile harness/lanes.cpp with -Igrad for UHG, or with -DTRIDENT and -Itri or -Itrigrad. Compile harness/pairfull.cpp with -Ithreadpair. See lane_report.py and pairreport.py for summarising the timing CSVs. All executable paths should be in a temporary build directory.
