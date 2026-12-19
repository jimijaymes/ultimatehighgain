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
fixed. Gain A: 1M 10% audio, 120pF switchable. Gain B: 1M 20% audio,
100k ground-lug resistor, **no bright capacitor** in either voice.
Shared front coupling: 4.7nF. Recovery 820 ohm / 1uF; fixed 409.966k grid
return, 100k series; Smooth toggles a 470pF plate snubber only.
No separate boost level or saturation controls.
The linked British Gold modern power and physical post-EQ master are retained.

## 80s / 90s
A DPDT voicing selector changes two component networks only:

| Component | 80s | 90s |
|---|---:|---:|
| Boost triode grid stopper | 470k | 68k |
| Gain A input shunt | 220k | 470k |

Both voices share the 90s-style 220nF tone-stack bass capacitor (formerly 22nF).
It does not consume a switch pole. Mid cap remains 22nF, slope 39k,
treble cap 560pF. The fixed 100pF Gain B cap has been lifted globally;
the separately switchable Gain A 120pF is unchanged. No pot or stage is
moved by the voice switch. The existing Boost bypass remains distinct.
The 470k shunt is chosen over 1M to preserve cleaner low-gain behavior.
This is a reduced-switching approximation, not a VH100R schematic.

The common passive network solver optionally reduces a preceding
peaker/pot network into the grid input's Norton equivalent. No separate
triode, follower, HT supply, PI, or power solver. Existing circuits default
to the identical single network. The experimental plug-in ID and label are
distinct (Emr2 / Microraptor Trial 2); no release version bump.

## Validation
Prior 8/98 independent reference variants (cap lifted + DPDT) matched the
standalone implementation across 112 conditions. The final shared 220nF
tone-stack cap was compared to 22nF across 96 conditions, and independent
variants 113/114 (8/98 plus operation 10) provide final reference values.
At gain 3, Bright/Smooth off, 1mV peak, Master 10, 80-8000Hz, the 220nF
cap changes absolute preamp fundamental by approx +1.2dB at 80Hz,
+0.0–0.1dB at 160Hz, -0.7dB at 320Hz, -0.6dB at 640Hz, -0.25dB at
1kHz, and less than 0.05dB above 2kHz. At 100mV peak, 1kHz, preamp
fundamental drops about 2.8–2.9%; full-gain preamp THD changes by
roughly 1.3–1.6 percentage points.

`microraptor_regression.cpp` checks independent topology, all switch states,
32 pinned 48kHz sine measurements (100mV peak, 1kHz, Master 10,
linked modern power, EQ noon), and 96 mode/path smoke cases.
Run via CTest or a unique temporary diagnostic executable.
A practical physical amplifier still needs verification of switching
transients, grounding, layout, component tolerances and ratings.
