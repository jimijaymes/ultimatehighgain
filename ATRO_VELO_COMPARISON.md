# Atrociraptor / Velociraptor preamp comparison
Pinned UHG 0.4.83 baseline 841828329462f415884686c997fc2765b0c536cb and Atrociraptor trial revision e8d0dff4432fd1cfcff2ac63d35c4d34f47faea7. Preamp only, no cabinet, power amp, oversampling, gain matching, speaker load, or production code changes. Both models use their native pot tapers, loading and fixed trims; Atrociraptor recovery is 3/10. Velociraptor Bright is off, retaining native fixed second-gang cap in 80s. 400V feed, 48kHz, master and TMB 5.
 
Build and run:
```sh
g++ -std=c++17 -O3 -pthread atro_velo_comparison.cpp -o /tmp/atro_velo
/tmp/atro_velo gain
/tmp/atro_velo frequency
```
168 gain/THD cases (7 configurations x both Smooth positions x 100/300mV peak x six gain positions; 1kHz, 0.2s settle and 0.1s measurement) and 392 frequency cases (same configurations x both Smooth positions x 1/100mV x gain 5/10 x 80/100/250/500/1000/2000/4000Hz; 0.5s settle and 0.2s measurement). All 560 completed finite/nonzero. H2 and H3 percentages are relative to fundamental, not to total RMS. At 1kHz THD includes H2-H20. At other frequencies harmonic sum limited to <=20 and below Nyquist; for frequency comparison use fundamental, not THD. Driven fundamental ratios reflect frequency-dependent saturation, not a linear EQ curve. No aliasing assessment.

Main observations at 100mV/1kHz, Smooth off: Normal/Crunch/German THD at gain 5 = 24.7/35.0/39.2%; Velociraptor 80s off/on = 1.9/38.1%; 90s off/on = 1.1/55.5%. At gain 10, H2/H3: Normal 40.9/22.2%, Crunch 33.9/27.5%, German 16.2/39.1%, Velociraptor 80s on 11.2/40.5%, 90s on 11.7/42.6%. At gain 5, German H2/H3 = 33.2/15.6%; Velociraptor 80s on = 3.9/34.7%. German diverges strongly at mid drive but approaches the Velociraptor odd-dominant profile at full drive.

Small-signal normalized fundamental (1mV, gain 5): Atro German 80Hz=-22.2dB, 4kHz=-3.4dB; Velo 80s on -16.8/+2.0dB, Velo 90s on -13.0/-0.6dB. Atro Crunch has the fullest low-mid and smoothest treble (250Hz +2.2dB, 4kHz -11.7dB). Under full clipping fundamental response largely converges, but the harmonic distributions remain different. No listening claim or full amp response inferred.
