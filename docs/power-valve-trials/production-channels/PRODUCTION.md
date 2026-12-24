# Production channel scheduler timing

Source revisions UHG c505ee7f5988b511c8aef7956d450291041d3508 and TRIDENT 9b21cc6760b0d2c5bab631726ec131daafa60c48. Local engine benchmark only. st is the UHG source tree and rack is TRIDENT. Compile harness/live.cpp per live.sh in a temporary directory with those trees copied into it. Requires Linux and CPUs 2,3,4 or a revised affinity mask.

Each row is block size, block number, serial elapsed microseconds, parallel elapsed microseconds, serial process CPU microseconds and parallel process CPU microseconds. The benchmark alternates which path runs first. 80 measured blocks per size after eight warm-up blocks. 48 kHz, short FIR 2x, mono lanes on stereo inputs, UHG Power Light Emerald 80k stereo and TRIDENT three active lanes. Compares lane outputs byte for byte. Excludes IRs, post filters, mixing, UI and host. The process clock includes background workers. Wall time is the relevant callback measure. Shared VM scheduling missed deadlines so these measurements cannot establish live safety on other machines.

Median elapsed block-time reductions at 64, 128 and 256 samples were 38.0%, 39.2% and 35.1% for UHG and 34.8%, 37.5% and 36.2% for TRIDENT. Total CPU time can rise. The UHG production mode defaults to Serial. TRIDENT defaults to Multicore off.
