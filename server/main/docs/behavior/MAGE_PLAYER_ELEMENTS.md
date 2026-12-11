# Mage Ice and Lightning against players

Neutral player-target Ice3 without passive13 and Lightning4 use the original player eligibility/lifecycle path with their own elemental resistance, MP, timing and damage formulas. [Static evidence](../reverse/MAGE_PLAYER_ELEMENTS_PREREQUISITES.md). Ice with passive13 is still held for player targets while its player slow lifecycle remains unresolved.

Guarded Original/Debug/Release two-client comparisons passed for each loaded rank2 skill: the unflagged cast aborts, then a flagged caster prepares and hits a level9 class0 defender. Ice deals87 and reduces MP213→207; Lightning deals83 and reduces MP213→210. The traces compare both recipients, retirement saves and a loaded-only caster readback. [Image-scoped proof](../reverse/mage-player-elements-runtime/README.md). The fixture's inherited label “Fire2 rank” denotes a raw S2C16 list; the packet bytes identify the actual Ice3 or Lightning4 rank2.

These scripted-peer cases do not establish SQL persistence, skill acquisition, player slow, Lightning passive12's random range, resistance variation, lethal hits, other PK policies, paced casts or failure/concurrency behavior.
