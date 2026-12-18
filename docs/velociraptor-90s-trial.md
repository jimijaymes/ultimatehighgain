# Velociraptor 90s comparison (isolated trial)

Base: verified production v0.4.67, merge 0a0c8dd12013b79cfc6a14b0532cd786984277f4.
Scope: issue #21, revised Boost Off/On only. Do not promote without listening and approval.

Reference reviewed: Laney VH100R overdrive/output sheet, drawing 2385 / 9079_4, 26 April 1995, in https://el34world.com/charts/Schematics/Files/Laney/Laney_vh100.pdf#page=4 ; VH100R operating instructions block diagram page 18. The original incorporates additional switching, drive/recovery stages and a dedicated output section. This is an inspired voicing using the agreed experimental component targets, not a claim of complete schematic transcription. The available schematic rendering is not legible enough to independently certify every component value.

## Circuit choices

- Modded 80s is the untouched production topology and default selector.
- 90s: first plate 100k, cathode 2.7k/680nF, 68k input stopper, intrinsic 47pF plate capacitor. First plate's effective 2.35nF coupling is stamped into the next stage's input, where StageSpec models coupling.
- Keep production boost triode (100k/2.7k/680nF) and switch routing, Cold 100k/10k, 110k stopper, recovery 100k/820R, 100k series attenuation; retain 2M trim fixed at 5.
- No pre-cold peaking capacitor in 90s, including Boost On. Preserve switched resistive attenuation rather than bypassing it. Put the 470k/470pF peaker and 470k shunt at the post-cold recovery input. Shunt is at the pot input for peaker-before-pot, otherwise parallel with the grid return. This is the deliberate routing difference from Modded 80s, which relocates the second peaker under certain switches.
- Smooth Off/On retains production 500pF cold and 470pF boost-stage snubbers, plus 470pF recovery snubber when Smooth On; 47pF first plate cap is intrinsic to 90s only.
- 33k slope, 470pF treble, 220nF bass, 22nF mid. Preserve the Velociraptor rail dropper, reactive load, physical master, pot tapers, shared solver and British Gold power amp. No added Tight mode because the approved production architecture has a fixed Feel load.
- Normal listening retains the 220pF Gain A cap for both voices; Gain B is 100pF in Modded 80s and disconnected (0pF) in 90s in every Boost/Smooth state. The ganged pot tracks and post-cold peaker are unchanged. Diagnostic comparison explicitly lifts both caps, with native-bright drive rows and a separate native-response sweep at gains 2, 6 and 10 (100Hz, 1kHz, 4kHz, 8kHz).
- Separate experimental plugin ID Ev90 and trial label avoid overwriting v0.4.67 production.

## Test setup

48 configurations / 24 paired comparisons total (two voicings, six gain positions 1/2/4/6/8/10, Boost Off/On, Smooth Off/On), 48kHz, TMB & Presence 5, physical Master 4, Standard solver, British Gold Modern linked power, Reactive Load I, no cabinet. Input voltage calibrated at guitar input as peak; preamp-only volts recovered from the existing 30V/-8dB monitor calibration. Full amp preamp voltage and speaker terminal voltage are physical model nodes; digital output is separately recorded.

Absolute small-signal fundamental RMS and phase (1mV peak, 50Hz to 10kHz, two-second settling to accommodate the larger bass cap); drive and H2-H10 (20/100/250mV peak at 1kHz); four selected IMD products at 300/400/1500/1800Hz from 700/1100Hz tones of 35mV peak each; RMS and peak voltage, phase and compression via drive sweep. Frequencies beyond Nyquist are not measured (their bins remain zero). Match 90s RMS to the Modded 80s preamp RMS at 100mV by adjusting the actual master, noting residual or unreachable matches. Measure transient recovery from a 0.7V peak overload against a time-matched continuous 0.1V input reference.
