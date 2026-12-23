# Full power-stage comparison, 23 Dec 2026

**Experimental only; do not promote to main.** Production: UHG 0.4.82, commit `74eb3099bd0e3bb1992ffaeac3721205aaabcfce` (guarded feedback predictor approved in Light, Standard and Max). Trial parent: `9059017fd8dad243f515ca99ff26be9d50284600`, plus Partridge-inspired iron assigned to American Tight. Both engine implementations were compiled together in separate namespaces from the verified exact production headers and trial headers. No production bypass replacement.

## Method

- AMD EPYC 9V74, GCC 14.2.0, C++17 -O3 -DNDEBUG -pthread; 48 kHz host, mono, serial 4x preamp / 2x power FIR mixed-rate DSP; no cab IR, GUI, host or worker overhead. CPU is thread nanoseconds per host sample and % of one real-time core at 48 kHz, not a DAW meter. Wall timing and worst 128-sample block are included.
- 28 model configurations, all 11 power model enums; selected channels/rectifiers/tube options, not all possible preamp combinations. Master 0.05 and 0.85, gain and gain 2 0.45, default EQ/control values, reactive load I. For CPU: 0.06 peak-scale 82/221/892 Hz multitone. Three interleaved runs per setting, 2400 warmup / 2432 timed samples, median thread time; short windows can be noisy. Longer recheck: 8192 samples x five interleaved repeats on 11 selected outliers/key Velociraptor cases.
- Variant 0 = real production, 1 = detailed transformer only, 2 = physical supply only, 3 = both. Quality 0 = Standard; 1 = Light via actual LightEngine; 2 = Max. Existing feedback predictor enabled throughout, Light uses its original tolerance, Standard/Max use original tighter tolerance. Economy bypasses these physical trials and was not benchmarked.
- Standard tone: 40/80/1000/8000 Hz, 0.06 peak input, 0.20 s warmup / 0.10 s observation; harmonic THD through H10 below Nyquist (8000 Hz is bandwidth-limited). Fundamental is normalized digital output, not watts; flux is primary flux linkage in V*s. Sidebands at f +/- 100 Hz, not a measurement of audible noise floor. At low master the preamp may still be driven into distortion. Note fixed-bias screen rail changes and idle plate current separately.
- Additional Standard direct PI-input test: 80 Hz and 1 kHz, 0.25, 1, 4, 16, 32 V peak input, five representative power configurations, production / iron only / full. This isolates the power-stage drive curve but does not separate PI, tubes and iron. No listening assets.

## Results

672 CPU rows, 22 longer CPU recheck rows, 896 Standard tone rows, 150 isolated drive rows, 28 calibration rows. All finite. Short test median full vs production CPU overhead: Standard +1.11% low / +1.49% high; Light +2.34% / +2.12%; Max +1.26% / +0.44%. Longer repeated high-master Velociraptor 80s: Standard -2.1%, Light +3.4%, Max ~0%; smaller than timing variability in some cases. Boutique HG SS -0.7%, Boutique HG valve +4.0%, SLO-style +2.9% on recheck (Standard, high). Rare feedback-iteration exhaustion occurred in both variants; verify residuals, worst-case drive, transients, aliases, stereo routing, and longer stability before promotion.

At 80 Hz high master, AC50 Modern +1.02 dB fundamental, 3.03 -> 1.59% THD; AC50 MkIII -0.71 dB, 17.40 -> 13.59%; AC30 SS -4.39 dB, 26.48 -> 20.08%, but 40 Hz THD 31.32 -> 61.77%; Mini -3.80 dB and 16.60 -> 54.33% THD (reject generic small-iron profile). American Tight -0.04 dB, 9.96 -> 9.65%. Boutique full supply increased idle plate voltage ~22/36 V (SS/valve); require DC dissipation calibration rather than approve it. Most other idle plate voltages were matched; fixed bias unchanged except explicit AC50 MkIII reference bias, hence screen voltage changes shift current.

The drive sweep shows AC50 Modern 80 Hz at 1 V PI input 1.28 -> 0.49% THD, at 16 V 12.71 -> 18.40%; AC30 is too compressed even at lower direct drive, requiring a smoother physically fitted core curve. Mini primary still 8k in this dataset, so do not treat this as a validated Mini reference.

## Profiles and limitations

- Full nonlinear magnetizing branch inside same-sample feedback solve; leakage and lumped winding/copper/core losses for reference profiles. Anhysteretic magnetization model, not a measured hysteresis fit. Marshall and Rectifier 100W Hammond-inspired trial profile uses measured 1 V / 1 kHz series L anchor (~8.85 H), not identical to initial internal magnetizing L (~9.74 H); White/Grey use user target ~18.5 H SLO-style provisional profile; Tight uses same Partridge-inspired high-headroom iron as AC50 Modern, 50 H initial / 150 H peak, 6.5 mH leakage; primary load unchanged. Rectifier vintage/modern share iron by test assumption. Classic AC50s share 22/45 H initial/peak and 18 mH leakage. Boutique shares DC30-inspired core with existing EL34 pair, 4k load, not four EL84s. Other unmatched iron remains provisional generic.
- AC30 trial 15 H choke, estimated 500 ohm DCR, switch 22/44 uF (both modelled nodes), SS 32 uF comparison. Owner's manual confirms 22/44 uF switch, 50/82 ohm cathode bias; service manual confirms 15 H choke. AC30CC rows in this first test held existing 47 ohm bias and used separately calibrated source peaks; this is a controlled component comparison, not a full physical switch test using a common HT source. Follow-up must hold source fixed and include both bias settings. Sources: https://www.voxshowroom.com/ct/manuals/AC30CC_series.PDF and https://el34world.com/charts/Schematics/Files/Vox/Vox_ac30cc_service_manual.pdf .
- AC50 MkIII 3 H / estimated 116 ohm / 32 uF; MkII/IV 8 H, same iron; Modern 8 H, 50 uF reservoir, 32 uF screen. Other choke values are provisional. Tight/Mini screen topologies not established: retain native screen conditioning, only reservoir model active. Tight retains existing KT88 stage, not independently proven ultralinear tap circuit. Mixed-rate preamp rail is not dynamically cross-coupled to the power engine; downstream load estimate is not a complete node-by-node rectifier/preamp simulation. Boutique uses Stray Cat 325 VAC peak reference; other supply peaks matched production idle voltage except MkIII schematic-informed separate reference.
- Do not normalize away level differences. No automatic promotion; no complete release regression or hardware validation. Native feedback and matched signal chain used.

## Reproduce

From a checkout of this experimental commit, use a unique temporary build directory. Append a unique harmless comment to each trial header to prevent GCC from coalescing identical pragma-once headers from the two directories.

```sh
D=$(mktemp -d)
mkdir "$D/production" "$D/trial"
for f in Amp.h Preamp.h Circuits.h Tubes.h JoseClip.h Vintage.h SupplyNetwork.h MixedRate.h CabinetMix.h CabinetRouting.h CabinetPolisher.h; do
  git show 74eb3099bd0e3bb1992ffaeac3721205aaabcfce:"$f" > "$D/production/$f"
  cp "$f" "$D/trial/$f"
done
cp SupplyTrial.h TransformerTrial.h "$D/trial/"
for f in "$D"/trial/*.h; do printf '\n// Separate namespace copy for paired audit.\n' >> "$f"; done
cp full_power_compare.cpp full_power_cpu_recheck.cpp full_power_drive_sweep.cpp "$D/"
cd "$D"
for t in full_power_compare full_power_cpu_recheck full_power_drive_sweep; do
  g++ -std=c++17 -O3 -DNDEBUG -pthread "$t.cpp" -o "$D/$t"
  "$D/$t" "$D"
done
```
