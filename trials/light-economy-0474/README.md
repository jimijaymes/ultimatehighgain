# Light and Economy trials on 0.4.74

Run bash trials/light-economy-0474/run.sh with Linux, GCC, patch and NumPy. Diagnostic patches only. The harness selects LightEngine or Engine with Economy enabled. The diagnostic switches are thread-local and must be scoped to those modes before any production use.

Rows are mode (0 Light, 1 Economy) and path (0 preamp, 1 full). Columns are baseline, lookup only, selected 5 nA current tolerances only, combined. Fast uses linear interpolation, quad uses three neighbouring samples and the matching polynomial derivative. Each reuses the existing powerSoft table for Koren softplus terms. The 5 nA trial relaxes selected 0.1 nA residual tests. No other circuit changes.

48 kHz, seven configurations (80s, Godzilla, boosted Velociraptor, Diamond Modern, White, White Modern, British Diamond Dual), 96 blocks of 128 frames each with alternating variant order. Sine steps, overload, quiet probe and silence. Thread CPU timing in the engine only. Worst relative RMS waveform error is across configurations, referenced to corresponding baseline render. Driven RMS is the final 40 cycles before overload. These are short tests on a noisy shared host. Repeat on Windows, with oversampling and guitar DI before adoption. Quadratic lookup alone is closest to baseline. Light full p95 increased 1.57% in this run.
