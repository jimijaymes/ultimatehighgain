# v0.4.70 — Velociraptor 80s recovery drive

Approved predecessor: v0.4.69 (37f0445c91ec53f75cd61d7589eb5eda79526a0f).
The user approved the combination of Boost Level 9 and saturation trim 6.5. The fixed linear 1M Boost Level has its existing 22k return; the 2M audio trim is now 409.97k instead of 516.85k. No topology, solver, ganged pots, bright caps, master, power, or 90s/Godzilla changes.

88 local sine cases: 48kHz Standard, native linked modern power, load I, EQ/presence noon, master 10, Bright/Smooth off. At 100mV peak, 1kHz:

| Gain | Boost | Recovery fundamental old/new (Vrms) | Preamp THD old/new (%) |
| --- | --- | --- | --- |
| 7 | On | 7.40 / 9.76 | 50.84 / 51.92 |
| 10 | On | 28.39 / 38.67 | 54.38 / 54.54 |
| 7 | Off | 1.31 / 1.19 | 10.16 / 7.51 |
| 10 | Off | 9.42 / 8.57 | 52.45 / 51.68 |

At Gain 7, 1mV input, Boost Off: 100Hz -0.32dB, 4kHz +0.42dB relative to 1kHz versus predecessor. Boost On: +2.20dB absolute at 1kHz. This is circuit drive and spectral testing, not a listening test. The regression compares 90s with untouched v0.4.69; 80s against a pinned reference with exactly the two approved values changed.
