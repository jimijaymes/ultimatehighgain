# British Gold Microraptor — experimental standalone architecture

Base: production v0.4.70, commit 6c8abf47dc9b6edf8fdfe1815ce73d28528355ee.
Microraptor starts from isolated rear-gang variant 70, **not** a Velociraptor
instance, subclass, voice flag, or live reference. Its circuit values, routing,
switches, parameter IDs, runtime state and architecture enum are independent.
No changes to the existing Velociraptor circuit values or routing.

## Circuit
Normal: V1 → Gain A → cold clipper → Gain B → recovery/follower → TMB → master.
Boost: V1 → Gain A → added triode → 220k series / 470k shunt → cold clipper →
Gain B → recovery/follower → TMB → master. A bypassed triode remains biased
and contributes idle supply current. The cold-clipper 470k/600pF peaker is
fixed. Gain A: 1M 10% audio, 120pF switchable. Gain B: 1M 20% audio, fixed
100pF, 100k ground-lug resistor. Shared front coupling: 4.7nF. Recovery
820 ohm / 1uF; fixed 409.966k grid return, 100k series; Smooth toggles a
470pF plate snubber only. No separate boost level or saturation controls.
The linked British Gold modern power and physical post-EQ master are retained.

The common passive network solver now optionally reduces a preceding
peaker/pot network into the grid input's Norton equivalent. No separate
triode, follower, HT supply, PI, or power solver. Existing circuits default
to the identical single network. The experimental plug-in ID and label are
distinct (Emr1 / Microraptor Trial 1); no release version bump.

## Validation
`microraptor_regression.cpp` checks independent topology, all switch states,
16 matched 48kHz sine measurements against variant 70 (100mV peak, 1kHz,
Master 10, linked modern power, EQ noon), and 48 mode/path smoke cases.
Run via CTest or a unique temporary diagnostic executable.
A separate 90s component-switch experiment is in progress, not a feature
of this first branch. A practical physical amplifier still needs verification
of switching transients, grounding, layout, component tolerances and ratings.
