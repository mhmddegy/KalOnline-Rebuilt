# Mage Plus Anyheal

Class1 skill22 targets a living registered player on the caster's map. It requires a weapon, sufficient mana and the original activity gates; spends configured mana plus two per rank; and broadcasts the compact targeted result. Its original amount uses caster level, effective Wisdom, rank and one rank-bounded random draw, capped before scaling by the casting interval. See [original instructions and PE hashes](../reverse/MAGE_PLUS_HEAL_PREREQUISITES.md).

The matching original, Debug and Release agree for a loaded rank1 mage healing an injured player from HP100 to its HP271 maximum, spending mana213 to172, broadcasting the result to both players and retiring normally. [Runtime traces and fingerprints](../reverse/mage-plus-healing-runtime/). This cap masks the uncapped nominal amount and random result; native arithmetic tests cover an uncapped amount and early-repeat pacing, but no matching-original process trace establishes those cases.

Self-targeting, insufficient mana, missing/invalid target, party audiences, other ranks, zero interval, SQL and actual-client use remain open.
