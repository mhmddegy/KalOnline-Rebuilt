# Ice Lance against players

The loaded class1/index32 player-target path without passive13 uses Ice-element player resistance and the existing neutral player lifecycle with Ice Lance's own power, MP and timing formulas. [Static evidence](../reverse/MAGE_PLAYER_ICE_LANCE_PREREQUISITES.md). Player-target casts with nonzero passive13 remain held until the player's slow lifecycle is reconstructed.

A guarded Original/Debug/Release two-client comparison passed a loaded rank1 case: an unflagged cast aborts, then an eligible cast clamps damage to the defender's271 HP, spends16 MP, emits the compared KO/result messages and saves the KO marker writes and retirement states. [Proof](../reverse/mage-ice-lance-player-runtime/README.md). The level9 loaded skill is synthetic and does not establish legal acquisition. Clean Win32 builds and native suites passed on the coordinated cohort.

Player slow, nonlethal/resistance/timing variants, PK-victim penalties, broader PK policies, progression, actual SQL and failure paths remain open.
