# Microraptor 90s minimal-switch research

Diagnostic overlay only, never apply this patch to production. The unmodified
Microraptor 80s source is the independently implemented base in this branch.
Only Microraptor's own component settings are changed by the overlay; the
existing Velociraptor and shared solvers are unchanged.

From this branch, run in a unique external directory:

```bash
tmp=$(mktemp -d)
cp ./*.h "$tmp/"
cp docs/microraptor-90s-research/{check.cpp,run.py} "$tmp/"
(cd "$tmp" && patch -p1 < "$OLDPWD/docs/microraptor-90s-research/microraptor-90s-switches.patch")
g++ -std=c++17 -O3 -pthread "$tmp/check.cpp" -o "$tmp/check"
printf '%s\n' "$tmp" > "$tmp/build-dir"
for set in sweep tune bright last final; do python "$tmp/run.py" "$set"; done
python "$tmp/run.py" shortfocus 0 47 49 59 67 78 90
```

The diagnostic model IDs 0/2 are the fixed Microraptor normal/boost modes;
the harness retains historical labels but capMode >= 100 selects the
independent Microraptor path, variant = capMode - 100. Mode ID 1/3 turns
Bright on. The sweep sets a physical-network overlay only, not a new
numerical solver.

Promising two-pole variants:
- 82: lift fixed 100pF Gain B bright cap; switch the boost grid stopper
  from 470k to 68k.
- 105: same but 100k stopper.

Promising three-pole variants:
- 97: variant 82 plus front shunt 220k to 1M.
- 98: variant 82 plus front shunt 220k to 470k.

At Gain 3 normal (1mV peak) variant 82 differs from the production 90s
normalized 1kHz response by no more than 0.73dB over 80Hz–8kHz; at Gain 7
boosted, no more than 0.71dB. Absolute small-signal gain is lower by
2.04dB normal / 9.14dB boosted at 1kHz. Saturated 100mV Gain 7 fundamental
is +1.1dB versus production 90s. The three-pole variant 98 reduces the
small-signal boost level deficit to 6.52dB and normal level excess to 0.61dB;
the tonal shape remains within 1.65dB in the measured range.

No 90s circuit is promoted to the plug-in yet. Each network change is
a conceptual independent switch pole, not a physically verified hardware
layout or switching/transient validation.
