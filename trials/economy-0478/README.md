# Isolated feedback and Light experiments

From the root of this branch run bash trials/economy-0478/reproduce.sh with GCC, Python, NumPy and SciPy. This copies both revisions into a temporary directory, applies diagnostic patches there, builds the benchmark and rotates the execution order by stimulus. Each serial render is compared bit-for-bit with the first render. The DSP runs at 48 kHz, 1x, stock Legacy load, native tubes, external input immediately before the PI network.

The files old, lin, pair, light0, light1, std and max correspond to 0.4.77 Economy, the same linear model with the guarded secant feedback search, 0.4.78 Economy, current Light, experimental Light, Standard and Max. The Light experiment retains the detailed tube solve and applies Standard's 10 microvolt tolerance plus guarded feedback search. No Light changes are active in production.

Timing CSV columns are signal, power model, median and p95 thread ns/sample over 128-frame blocks after 4096 warmup frames, feedback calls, exhausted searches, final supply voltage. Timings vary substantially on the shared host. Null CSV uses RMS difference relative to Standard RMS over the final 12288 samples with no level matching, floored at -300 dB. Inputs 0–3 are 375 Hz sines of 0.05, 0.5, 2 and 8 V peak, followed by 220 + 2033 Hz, seeded bandpass white noise and a 125 Hz drive step. Models are British Gold, American White, American Diamond Vintage and Modern, British Diamond 30 and 50.

Economy reduced median residual by 12.72 dB. On the three closed-loop models feedback evaluations per sample fell from 7.10 to 3.41 with the linear search change alone and to 3.88 with the behavioural pair. The pair adds work over optimised linear. The open-loop subset showed about 42% higher mean block-median time than old Economy. These are isolated stage timings.

Light already achieved -128.07 dB median and -88.24 dB worst residual. Tightening the solve improved all 42 comparisons with 29 exact matches in the analysis window and -147.98 dB worst residual, but feedback caps increased from one to four. No reliable CPU benefit established. Keep Light unchanged. The preamp is excluded from this comparison.
