# Economy optimisation audit for 0.4.77

0.4.76 already shares the configuration caches, tone-stack, mixer, Koren softplus and Light stage selection with Economy. Extend the Koren power lookup to both Economy entry points and use the Light 100 microvolt feedback stopping threshold in the reduced loop. Keep the reduced power path. It bypasses the detailed primary, tube and screen solves, so their seeds are unnecessary. No change to preamp tolerance or the iteration cap.

Compared four variants on Linux GCC 14.2 -O3. Rotating order, 128-frame blocks, thread CPU, ten configurations from tests/koren_mode_render.cpp, 44.1/48/96 kHz. For filtered white noise use audit/filtered-noise-0476 tests/noise-null/noise.py and Economy with gain and treble changed at the first block boundary at or after 250 ms. No host oversampling. Positive savings below mean faster processing.

| Full engine stimulus | Lookup only | Feedback only | Both | Both worst relative RMS difference |
|---|---:|---:|---:|---:|
| Two tones | 6.61% | 0.75% | 5.01% | -97.57 dB |
| Filtered noise | 5.86% | 1.75% | 6.63% | -106.66 dB |

Both reduced preamp median time by 9.66% and 9.48% respectively. Full engine pooled p95 time fell 2.06% and 10.93%. Timing is directional. Feedback limits for baseline, lookup, feedback, both were 0/0/0/1 on two tones and 14/17/1/1 on noise. All occurred on Vintage. A relaxed threshold can reduce limit counts without improving accuracy. The two remaining hits were at 44.1 kHz two-tone and 48 kHz noise. No nonfinite output observed.

Separate production render against 1c2a4b73 using tests/koren_mode_render.cpp matched Standard, Light and Max exactly, and all Economy cases matched the selected trial. Windows plugin and listening checks outstanding.
