# Economy post-PI experiment

Based on 018e4dfc14c5d2c1c4a9f0eb2ba59cef78d44d03. No plugin changes. Apply only to temporary copies. From the repository root on Linux with GCC, Python, NumPy and SciPy installed run

```sh
set -e
d=$(mktemp -d)
cp Amp.h Circuits.h JoseClip.h Preamp.h SupplyNetwork.h Tubes.h Vintage.h trials/economy-0477/* "$d/"
cd "$d"
patch -p1 < pair.patch
python inputs.py
g++ -O3 -std=c++17 test.cpp -o test
./test > cpu.csv
python analyse.py
python summary.py
```

0 is current Economy, 1 adds a source knee, 2 is the proposed pair, 3 is Standard. The pair evaluates each tube once per feedback guess, using the shared tube law with interpolated slopes. It approximates screen drop and the load line locally and bends the voltage towards the available rails. It keeps the detailed grid, transformer, speaker, reservoir, bias and feedback state updates. The approximate currents driving the supply can diverge from the limited voltage under overload. Non-coupled tubes including KT88 fall back to Economy. The feedback search also changes, so CPU differences include feedback savings. No attempt to simulate a particular measured physical amp.

Each case starts fresh at 48 kHz, 1x, stock controls, Legacy load, native tubes. The test feeds volts immediately before the PI network via step(x,true). Power IDs 0,1,2,3,7,8 are British Gold, American White, American Diamond Vintage and Modern, British Diamond 30 and 50. Signals 0–3 are 375 Hz at 0.05, 0.5, 2 and 8 V peak. Then 220 + 2033 Hz, seeded 80 Hz–6 kHz bandpass white noise at 2 V RMS and a 125 Hz 7-to-0.2 V step at 300 ms. Analysis covers the last 256 ms including the step. Null is RMS difference divided by Standard RMS in dB with no alignment or gain matching. Level is absolute RMS error in dB. THD is H2–H10 in percent for sine cases only.

cpu.csv columns are signal, power, variant, median and p95 thread CPU ns/sample over 128-frame blocks after 4096 frames, feedback evaluations, exhausted solves, final supply V, and maximum absolute fallback feedback error V for the detailed route. summary.py sums case medians for all, closed, open, noise and hard sine respectively. Timings include instrumentation on a shared host. No preamp, cabinet, host processing or oversampling. Further checks needed on other loads, sample rates, tubes, high-drive feedback, aliasing and full-plugin CPU before adoption.
