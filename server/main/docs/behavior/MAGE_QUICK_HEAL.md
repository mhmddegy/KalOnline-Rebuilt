# Mage Quick Healing

Class1 skill29 targets a living registered player on the caster's map, requires a weapon, sufficient mana and the original activity gates, and heals a quarter of the recipient's maximum HP scaled by the original casting interval. It spends the configured mana cost once, does not consume RNG, and broadcasts the compact targeted skill result. The configured zero interval remains an unresolved failure case.

The matching original, Debug and Release agree for a loaded rank1 mage healing an injured player with maximum HP271: HP100 to167, mana213 to101, both result views and normal retirement. [Original instructions and PE hashes](../reverse/MAGE_QUICK_HEAL_PREREQUISITES.md); [runtime traces and image fingerprints](../reverse/mage-quick-healing-runtime/).

Early repeat pacing is covered by a focused native arithmetic test but not an original process comparison. Self-targeting, insufficient mana, missing/invalid target, overheal, party audiences, other ranks, zero interval, SQL and actual-client use remain open.
