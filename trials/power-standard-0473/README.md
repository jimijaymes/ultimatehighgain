# UHG power and Standard experiments against 1c8de91a

Isolated Linux diagnostics. Run bash trials/power-standard-0473/run.sh from this branch with GCC 14.2, patch and Python with NumPy. The runner builds in a temporary directory. No changes to production headers or plugin settings. These patches include instrumentation and are for measurement only.

## Power

In first.csv and second.csv, sum the following flags to decode a variant. Zero is the comparison engine with counters.

- 1 reuses screen voltage seeds across feedback passes within a sample.
- 2 starts the transformer primary solve at the last sample's converged estimate.
- 4 reuses the reflected load and history arithmetic across feedback passes.
- 8 predicts feedback with a bounded first difference.

The first trial found 971 screen iteration limits with flag 1. Newton steps landing exactly at the supply endpoint were being rejected. The refined pass accepts the upper endpoint when still bracketed at the rail and checks the residual again. This change applies to the refined reference too. For flag 8 it retries from the original feedback seed after six passes. The last CSV column counts primary iterations on the first pass and predictor retries on the second. Feedback passes are detailed stage calls, including one per open-loop sample. Error dB uses the RMS ratio of digital output difference to reference with a -300 dB display floor. Power cases 0–7 are British Gold, American White, American Diamond Vintage and Modern, British Diamond 30, Gold KT77, American Tight KT88 control, Godzilla with modern power. The harness selects power independently. Standard 48 kHz isolated and full, Light 44.1 and Max 96 kHz full. Two-tone bursts include overload and silence.

Prefer variant 3 for further validation. Full path median paired CPU -10.90%, screen iterations -25.60%, worst absolute output difference 1.19e-7. Two feedback limits in both variants 0 and 3, both in Godzilla. No screen or primary limits in refined variant 3. Variant 4 alone gave no clear benefit. Flag 8 increased feedback limits and worsened peak iterations on retry. Exclude KT88 from any adoption. The KT88 control has no coupled solve, so timing shifts there indicate noise.

## Standard

std.txt compares unchanged, incremental Miller, nonlinear grid, both, in that order. Rows 0–6 are British Gold 80s, Godzilla, Velociraptor boosted, American Diamond Modern, American White, American White Modern, British Diamond Dual Channel control. The last is outside the shared stage. CPU and level columns omit the reference. Level is change in digital RMS dB, THD is percent H2–H11 relative to the 1 kHz fundamental in a 40-cycle driven window. Tail is digital RMS dBFS during the quiet probe following overload. Grid counts are threshold crossings counted per stage-sample. A short window can include transient energy.

The Miller trial uses local differential gain at the previous operating point, retaining the bypass convention. It is an approximation, not a fully coupled plate-grid capacitor. The nonlinear trial uses the AC50Link 3/2 grid law in PreampStage, with existing coupling state and threshold. Neither is calibrated against physical measurements. Supply and follower changes are outside this pass.

combo.txt compares reference, power 3, power 3 plus nonlinear grid, and power 3 plus both. Row -1 pools cases 0–5. All recorded limits were feedback iterations. At 48 kHz the four counts were 0/0/2/1, at 96 kHz 10/10/12/11. Individual models can regress despite matching totals. Grid, primary and screen solves stayed within budget. Hold for feedback convergence testing. Patches do not implement a production mode selector.

All timings are paired 128-sample thread CPU measurements at engine rate, no plugin wrapper or resampling. The host is noisy. Use medians as directional, inspect tails separately, and repeat on Windows. No listening, reference circuit validation or release approval is implied.

## Detailed triode trial

detail.txt compares Standard, expanded British Diamond gain-stage Koren coverage, detailed followers, both, Max, and Max with both. Max with both is measured relative to Max. All other columns compare with Standard. First two fields are case index and full engine flag. IDs 0–5 follow std.txt, 6–8 are British Diamond architectures 0, 2 and 4, and 9 is American Tight. The follower option covers the shared and legacy followers, American White return follower, and British Diamond driver/follower tube selection. No PI or power solver change. Run at 48 kHz, 1 kHz tone, input peaks .003 and .1 for levels then .65 and silence for stress. Null is the RMS difference relative to the comparator across the whole render, with a numerical floor. Do not infer accuracy from lower distortion. Timing on unaffected control paths varied widely.

The driven British Diamond architecture 2 full engine moved from 73.94% to 70.14% THD with both, primarily due to the stage selection. Godzilla was 100.11% in both and Velociraptor moved 69.55% to 69.57%. These are heavily driven digital outputs. British Diamond needs separate listening and bias validation. No recommendation to apply all switches globally.
