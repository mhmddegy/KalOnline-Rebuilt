# Knight Thunder against players

The loaded class0/index3 Thunder path uses the original neutral player eligibility, blocking, defense and lifecycle together with Thunder's physical bonus, timing and MP cost. [Static evidence](../reverse/PLAYER_THUNDER_PREREQUISITES.md).

A guarded Original/Debug/Release two-client comparison passed for a rank2 neutral case: an unflagged cast aborts, then a flagged caster prepares and hits a level9 class0 defender for126, spending12 MP. Both result audiences, retirement saves and a loaded-only readback are checked. [Proof](../reverse/knight-thunder-player-runtime/README.md).

An earlier three-image run saw a natural Release miss followed by a successful hit; each observed frame and resulting MP/save were validated, but the full contracts differed and the failed comparison is retained. Matched misses and blocks, varied defenses and ranks, lethal/PK-victim penalties, wider duel/guild-war rules, actual SQL and failures remain open.
