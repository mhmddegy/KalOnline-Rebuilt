# Archer Shot (class 2, index 3)

The supplied skill configuration gives Shot minimum level 5, MP 16 and delay `3000 0 0`. The implemented learned-skill monster path retains the original rank-dependent MP cost `16+3*rank`, interval `3000-100*rank`, dexterity-based physical bonus and double contribution. It uses the regular skill preparation, monster damage, MP notice and S2C63 paths. [Original instructions and boundaries](../reverse/ARCHER_SHOT_PREREQUISITES.md).

Both Win32 builds and native suites passed. A guarded normal-entry comparison using a synthetic level-2 archer with a loaded rank-1 Shot, a bow, and an ordinary level-2 monster passed on the matching Original, Debug and Release images. Each successful first cast caused exactly 74 HP loss, Rage+7, MP157→138, the same normalized attack result and a retirement save with MP138. [Image hashes and trace](../reverse/archer-shot-runtime/README.md).

This is a bounded scripted-peer comparison, not a real client or SQL test. Learning and upgrading Shot, preparation, invalid targets, miss, cooldown boundaries, higher ranks, party contribution, nonneutral secondary damage, other monster kinds and player targets need separate verification. The level-2 fixture supplies a saved rank intentionally; it does not demonstrate that level-2 learning is permitted.
