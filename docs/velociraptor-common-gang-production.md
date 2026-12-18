# Velociraptor v0.4.69 — approved common-gang revision

Production predecessor: 2379131c160f0d29f5dde4b179f322d1c9ce35b2 (v0.4.68).
Approved reference: trial variant 4, commit 28e90528385bd2adba64b0ff091f2ad7b4786d51,
[measurement run 50336872937](https://github.com/jimijaymes/ultimatehighgain/actions/runs/50336872937).
User approved the 120pF switch and 100k gain floor after reviewing the measured low-gain treble results.

| Circuit | Modded 80s | 90s |
| --- | --- | --- |
| Gain A | 1M 10% audio, switchable 120pF | same |
| Gain B | 1M 20% audio, fixed 100pF | same taper and track, no fixed bright cap |
| Gain B ground lug | 100k, both Boost states | 100k, both Boost states (110k total including native 10k when boosted) |
| Boost Off | Existing Gain A before cold clipper and Gain B before rear network | Gain A before cold clipper, Gain B after cold before native 470k/470pF peaker and 470k grid return |
| Boost On | Existing routing | Existing Drive and Gain positions |
| Peakers, Smooth, rails, master, power amp | Existing native values | Existing native values |

Bright defaults Off; one visible ganged Gain control remains. Off only lifts
Gain A's cap; the 80s Gain B cap is not switched. No trial selectors, alternate
1M/1M peaker, digital pad or solver changes enter production.

Measured at gain 3, Bright/Boost/Smooth Off, Master 4, EQ and presence noon,
48kHz Standard, reactive load I, 1mV peak input: compared to the same circuit
without the floor resistor, the 100k resistor changes 1kHz fundamental by
+5.13/+5.12dB (80s/90s), and the response relative to 1kHz at 4kHz by
-0.93/-0.40dB, at 8kHz by -1.71/-0.96dB. It is a relative treble reduction,
not an absolute treble cut.

The production regression compares waveform hashes and measurements
against the approved trial for both voices, both Boost/Smooth/Bright
states and all nine measured Gain positions. The existing independence
test and all 63 Godzilla/Titan waveform cases are compared against
v0.4.68, and all four processing modes and three signal paths are checked.
The historical 90s comparison remains available against its old circuit.
