# Mage Ice Lance (class 1, index 32)

The loaded-skill ordinary monster path uses the original Ice element, damage bonus, MP cost and timing, and shares the existing passive13 slow owner. [Static evidence](../reverse/MAGE_ICE_LANCE_PREREQUISITES.md).

Guarded Original/Debug/Release scripted-peer runs each passed a loaded rank1 cast without passive13: preparation, 421 monster damage, Rage42, MP213→197, result packet and retirement save. Both Win32 builds and native suites passed. [Image-scoped proof](../reverse/mage-ice-lance-runtime/README.md). The level9 loaded skill is synthetic and does not establish legal acquisition.

Ice Lance with passive13 has not been independently compared at runtime; the earlier Ice3 slow proof does not extend automatically to this skill. Player targets, specialized progression/redistribution, resistance/timing variations, other ranks, actual SQL and failures remain open.
