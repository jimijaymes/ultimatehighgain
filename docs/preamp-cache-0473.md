# Preamp CPU audit for 0.4.73

Production parent 4eb34da3 (0.4.72). Compare cache performance against 0cf5792da1d2dc69582fb51bd29657a4cf0905c1 which isolates the Depth indexing correction. Reused the measured portions of 828957a9 and 1242db22. Retained production Koren derivatives and follower processing. No quality budget, power stage or component value changes.

## Depth correction

On Linux GCC 14.2 the old conditional array subscript gave identical outputs for all five Depth positions in EQ modes 0 and 1 in the isolated -O3 test. The -O2 reproducer crashed. A combined A/B executable also showed dual channel divergence in full mode outside Economy, despite matching separate binary renders before the mixer changes. Two baseline copies matched. Computing the index first gave the intended response at -O2 and -O3 and agreed with an independent 15-node linear solve to within 6e-13 for 40 sample checks. This could change British Diamond Dual Channel sound on affected compilers. Windows behaviour is unverified. CTest diamond_mixer_depth covers all five positions for each of four EQ modes, on a rebuild and a cache hit.

## Cache validation

Shared loaded tone port evaluates the input row on cache hits. British Diamond EQ and dual mixer update their sources and capacitor histories, while the link network and shared pot conductances reuse fixed terms. Velociraptor reuses its layout until voice, boost or Smooth changes. Bright remains live. Solver tolerances are unchanged.

GCC 14.2 -std=c++17 -O3, engine at 1x. The depth-corrected reference and combined revision gave identical raw output for 624 runs of 2048 samples each. SHA-256 4356b285f6d08076ef5181fbed7d4fd1cb4db7a15dcd7efcbdbb3399b89100fe. 26 configurations, 44.1/48/96 kHz, four mode flags, preamp and full engine. Includes two-tone drive, control changes, overload and silence. Output is the digital engine return. Reproduce on Linux from the repository root with the same compiler and flags.

```bash
set -eu
tmp=$(mktemp -d)
mkdir "$tmp/base"
git archive 0cf5792da1d2dc69582fb51bd29657a4cf0905c1 -- '*.h' | tar -x -C "$tmp/base"
g++ -O3 -std=c++17 -I"$tmp/base" tests/preamp_cache_parity.cpp -o "$tmp/base-render"
g++ -O3 -std=c++17 -I. tests/preamp_cache_parity.cpp -o "$tmp/new-render"
"$tmp/base-render" > "$tmp/base.raw"
"$tmp/new-render" > "$tmp/new.raw"
cmp "$tmp/base.raw" "$tmp/new.raw"
```

Separate 48 kHz paired benchmark alternated execution order over 256-sample blocks, one warmup and 24 timed blocks per configuration, 4992 measured pairs. All samples matched. Median paired thread CPU change was -2.24% preamp and -0.69% full. Pooled 95th percentile changed -0.67% and +0.97% respectively. Summed per-case medians changed -2.97% and +1.42%. Host timing varied materially. No reliable full-plugin speedup established. Mixer alone showed -14.95% median paired time over 200 pairs of 4096 samples with exact parity. These are local DSP measurements, excluding JUCE host, oversampling and Windows packaging.
