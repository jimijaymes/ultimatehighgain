# Filtered white noise null test

Run bash tests/noise-null/run.sh from a full repository checkout with Git, GNU C++17, NumPy and SciPy. Optional arguments select baseline and candidate Git revisions. Defaults compare Light 0.4.75 with 0.4.76. Outputs go to the printed temporary path.

Seed 7476. Gaussian white noise through fourth-order Butterworth high-pass at 80 Hz and low-pass at 6 kHz. Each rate uses one identical input file for both engines. RMS levels relative to digital amplitude 1, with abrupt transitions after filtering. Silence 50 ms, -38 dB 100 ms, -24 dB 150 ms, -15 dB 100 ms, -38 dB 50 ms, silence 50 ms. Gain moves 7 to 9 and treble 5 to 7 at 250 ms. Master 4. Direct engine rate without plugin oversampling.

Case order 0–9 is British Gold 80s, Godzilla, boosted Velociraptor, American Diamond Modern, American White, American White Modern, British Diamond Dual, British Diamond HG, American Tight and Vintage. The full flag selects full amp (1) or preamp only (0). Each row uses 20 log10 of RMS difference divided by original RMS over the whole render. No delay or gain alignment. Pooled values use total sample energy, giving more weight to louder and higher-rate renders. The limits columns count exhausted feedback solves. A lower count with looser tolerance does not establish higher accuracy. This test complements two-tone and DI tests.
