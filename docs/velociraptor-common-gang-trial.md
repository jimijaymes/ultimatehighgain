# Common 1M/1M Velociraptor gain trial (diagnostic only)

Pinned production: 2379131c160f0d29f5dde4b179f322d1c9ce35b2 (v0.4.68).
No change to default controls, UI, plugin identity, solver, rails or power amp.
The diagnostic harness selects the new circuits explicitly; do not promote until
the measured results have been reviewed and the user approves.

- Retain physical Gain A = 1M 10% audio; Gain B = 1M 20% audio in all modes.
- Modded 80s retains existing routing, trim and peakers (including Smooth).
- 90s Boost Off: Gain A is pre-cold, Gain B is after cold before the original
  470k/470pF series peaker and 470k recovery grid return. Existing shared solver
  models the pot's actual loading and its output impedance; no digital gain pad.
- 90s Boost On: keep original Gain A/Drive and Gain B/pre-cold routing.
- Both voices: add 0, 47k or 100k to Gain B ground lug, in both Boost states.
  Preserve native 10k VR2 return in 90s boosted path.
- Bright switch on physical Gain A: 0 or 120pF. Retain fixed 100pF Gain B cap
  in 80s; no fixed Gain B cap in 90s. Native series peakers remain separate.
- Additional 90s-only variant: 1M series / 1M return and 220pF peaker,
  including Boost On; both native and compensated versions compared.
- Original production waveforms, plus original with both gain bright caps
  lifted, are separate diagnostic baselines.

Voice IDs 0=Modded 80s, 1=90s, 2=Vintage bright native 4.7nF, 3=Vintage
bright 100pF, 4=80s Reduced (low input, native bright mode). Variant 0=production,
1=production caps lifted, 2/3/4=common gang with 0/47k/100k, 5/6/7=90s
compensated with 0/47k/100k. Reference amps use Classic power and their native
preamp circuit; Vintage uses only Bright volume, physical master enabled at 4
and Normal at zero; Velociraptor uses linked Modern power. All EQ/presence noon.
48kHz, Standard, reactive load I. 24 exact stepped test frequencies 20Hz–20kHz
at 1mV peak; gain 1/2/3/4/5/7/8/9/10; master 4. At every point also measure
1kHz at 20/100/250mV, and master 2 at 100mV on high gains. Record preamp and
speaker fundamental Vrms, phase, THD/H2–H10 within Nyquist, recovery grid
voltage and DC. Full-gain differences compared to pinned production; waveform
parity for untouched Godzilla and production-default Modded 80s paths.
Matched knob positions/input, not matched output level. Normalise to 1kHz
separately during analysis; matched-output follow-up may use physical master.
