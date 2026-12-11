# Fire Explosion against players

The loaded class1/index33 player-target path uses Fire-element player resistance and the existing neutral player lifecycle with Fire Explosion's own power, MP and timing formulas. [Static evidence](../reverse/MAGE_PLAYER_EXPLOSION_PREREQUISITES.md).

A guarded Original/Debug/Release two-client comparison passed a loaded rank1 case: an unflagged cast aborts, then the eligible cast clamps damage to the defender's271 HP, spends20 MP, emits the compared KO/result messages and saves the KO marker writes and both retirement states. [Proof](../reverse/mage-explosion-player-runtime/README.md). The level9 loaded skill is synthetic and does not demonstrate legal acquisition. Clean Win32 builds and native suites passed on the coordinated cohort.

Nonlethal and varied resistance/timing cases, PK-victim penalties, other PK policies, skill acquisition, actual SQL and failure paths remain open.
