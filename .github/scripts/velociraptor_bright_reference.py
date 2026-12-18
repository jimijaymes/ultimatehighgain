"""Patch only the bright-cap expression in the pinned 0.4.68 reference."""
from pathlib import Path
import sys
p=Path(sys.argv[1])/'Preamp.h'
s=p.read_text()
old='const double bright=c.comparisonBrightOff?0.:n.pot==Pot::GainA?VelociraptorCircuit::gainABright:n.pot==Pot::GainB?circuit.gainBBright:0.;'
new='const double bright=c.comparisonBrightOff?0.:i==(c.voicing==VelociraptorVoicing::Nineties&&c.boost?2:1)?(velociraptorReferenceBright?180e-12:0.):n.pot==Pot::GainB?circuit.gainBBright:0.;'
assert s.count(old)==1
s=s.replace(old,new)
old='enum class VelociraptorVoicing {'
assert s.count(old)==1
p.write_text(s.replace(old,'inline bool velociraptorReferenceBright=false;\n'+old))
