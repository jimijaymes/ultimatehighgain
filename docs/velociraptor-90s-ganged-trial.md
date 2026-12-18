# Velociraptor 90s: ganged gain trial
Baseline: production 0.4.68, 2379131c160f0d29f5dde4b179f322d1c9ce35b2.
The default for this **trial branch** is a 1M 10% audio early gain track and
a 470k 20% audio rear shunt section sharing the same shaft. The physical
470k/470p series peaker is retained. At full rotation the shunt restores
the original 470k grid return. Boost On retains the two earlier ganged
controls and the fixed native rear divider; the additional rear section
is only in the non-boosted 90s signal path. No solver, digital scaling,
power amplifier, rail, or tone stack is changed.

The Bright switch operates across the gain control feeding the cold
clipper in both voicings and both Boost states. The unused/non-switched
80s bright cap remains at its original value (100pF in the unboosted
path, 220pF in the boosted path); no fixed Drive bright cap is added
to the 90s boosted path, as in the preceding Gain 2 bright trial.

Diagnostic-only comparison enum:
- Original: the 90s native pre-cold gain track and 470k/470k divider.
- FullPot: 1M 20% audio rear pot, 470pF across its upper track.
- LimitedShunt (default trial): 470k 20% audio rear track as variable
  grid return, with original 470k/470p fixed series branch.
The latter preserves the original maximum setting. These are physical
passive components, not digital attenuation. Only one Gain and one
Bright switch are exposed in the plugin.

The audit measures absolute speaker and preamp fundamentals, THD and
H2-H10, phase, and recovery grid signal/DC at matched calibrated input
(48kHz Standard, linked Modern power amp, reactive load I, EQ/presence
noon, master 4 except one extra high-gain master 2 point). Boost mode
must be bit-identical across the three rear configurations. The pinned
production comparison verifies original 90s Boost Off and all Godzilla
variants including Titan.
