# Diamond power-stage bias audit

Preserve production defaults until measured and approved.

- Diamond 30: 47/82 ohm shared cathode resistor; verify CC filtering topology before adding switch.
- Diamond 80: verify original AC80/100 schematic, four EL34s with individual cathode networks, nominal 270 ohm per tube; verify supply, transformer, PI and feedback before implementation. Symmetric parallel tubes may share a numerical state per push-pull leg only if explicitly documented.
- AC50 Mk II: verify mixed fixed/cathode bias network; Mk III: retain 2.2 V across 47 ohm target; Mk IV: verify OS/163; Modern: retain existing target.
- Compare Boutique, Marshall Classic/Modern, VHT EL34 and Rectifier EL34.
- Measure settled idle plate-to-cathode voltage, grid-to-cathode voltage, cathode voltage, per-tube plate and screen current, plate and screen dissipation, supply sag, output watts, THD and harmonics versus drive. Include sustained drive and recovery, all solver modes, and unchanged-default regression.
- No production merge until circuit values and test results are reviewed.
