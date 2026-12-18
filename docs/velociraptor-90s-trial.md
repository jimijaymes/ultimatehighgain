# Velociraptor 90s comparison (validated trial record)

Base: verified production v0.4.67, merge 0a0c8dd12013b79cfc6a14b0532cd786984277f4.
Scope: issue #21, revised Boost Off/On only. User approved promotion of both Velociraptor voicings and the revised Titan on 19 December 2026.

Reference reviewed: Laney VH100R overdrive/output sheet, drawing 2385 / 9079_4, 26 April 1995, in https://el34world.com/charts/Schematics/Files/Laney/Laney_vh100.pdf#page=4 ; VH100R operating instructions block diagram page 18. The original incorporates additional switching, drive/recovery stages and a dedicated output section. This is an inspired voicing using the agreed experimental component targets, not a claim of complete schematic transcription. A higher-resolution browser inspection subsequently verified the component values and relay routing described below.

## Circuit choices — verified schematic revision

- Modded 80s retains the production topology and default selector; user correction: fixed 2M audio saturation trim at 7/10 (516.85k effective), instead of prior 5/10 (200k). The 90s R13 return remains 470k without extra trim.
- Original Laney service drawing 2385 (page 4) verified at 200%: C3/C2 = 4.7nF each (2.35nF in series), R3 = 1M to ground, R4 = 220k series, V1A 100k/2.7k/680nF and 68k grid stopper, C4 47pF from plate to cathode (model retains existing 47pF plate-snubber approximation).
- In 90s, ganged Gain A = Drive (active only in Boost On), Gain B = Gain (always feeds V2A cold clipper). Both original physical tapers retained. R4 is stamped after R3 shunt and before the pot, using the shared passive branch reduction including the pot bright-cap history. R8 = 1M to ground after V1B C6 (22nF). VR2 has 10k series at its lower leg (R17). No added shunts or separate fixed Boost Level.
- Boost triode V1B 100k/2.7k/680nF, 68k stopper; V2A 100k/10k, 68k stopper, no cathode bypass. V2B 100k/820R, no cathode bypass; C9 22nF, R12/C10 470k/470pF, R13 470k grid return. Remove inherited 200k saturation-trim load, 100k rear series pad and rear pot. No pre-cold peaking capacitors.
- Keep existing Smooth plate-snubber settings (500pF cold, 470pF boost; recovery adds 470pF with Smooth On) as intentional Velociraptor mods, not stock VH100R. Retain 33k slope, 470pF treble, 220nF bass, 22nF mid; common tone stack/master and linked power configuration remain unchanged (including original pot values/tapers, which are not an exact Laney transcription).
- Listening bright: 220pF Drive A only, active with Boost On; Gain B remains disconnected. Modded 80s retains both caps. Diagnostic comparison explicitly lifts both caps, with native-bright drive rows and native-response sweeps.
- Historical trial used experimental plugin ID Ev90; release 0.4.68 uses its own production identity.

## Test setup

48 configurations / 24 paired comparisons total (two voicings, six gain positions 1/2/4/6/8/10, Boost Off/On, Smooth Off/On), 48kHz, TMB & Presence 5, physical Master 4, Standard solver, British Gold Modern linked power, Reactive Load I, no cabinet. Input voltage calibrated at guitar input as peak; preamp-only volts recovered from the existing 30V/-8dB monitor calibration. Full amp preamp voltage and speaker terminal voltage are physical model nodes; digital output is separately recorded.

Absolute small-signal fundamental RMS and phase (1mV peak, 50Hz to 10kHz, two-second settling to accommodate the larger bass cap); drive and H2-H10 (20/100/250mV peak at 1kHz); four selected IMD products at 300/400/1500/1800Hz from 700/1100Hz tones of 35mV peak each; RMS and peak voltage, phase and compression via drive sweep. Frequencies beyond Nyquist are not measured (their bins remain zero). Match 90s RMS to the Modded 80s preamp RMS at 100mV by adjusting the actual master, noting residual or unreachable matches. Measure transient recovery from a 0.7V peak overload against a time-matched continuous 0.1V input reference.
