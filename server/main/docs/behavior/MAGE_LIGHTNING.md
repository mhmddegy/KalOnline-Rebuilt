# Mage Lightning (class 1, index 4)

The implemented loaded-skill monster path uses the original element2 resistance and Lightning's rank-dependent MP and damage formulas. Its separate random bonus consumes a draw only when the Mage12 passive makes the upper endpoint exceed the lower endpoint. Lightning does not use the Fire-specific timing reduction or Ice post-effect. [Static evidence](../reverse/MAGE_LIGHTNING_PREREQUISITES.md).

A guarded synthetic normal-entry comparison passed against Original, Debug and Release: a loaded rank2 Mage prepared and cast Lightning against a neutral level9 monster, dealing114 damage, gaining Rage11 and reducing MP213→210. The S2C preparation/result and retirement save were compared. [Inputs and trace](../reverse/mage-lightning-runtime/README.md).

This is a bounded scripted-peer case. Learning and upgrades, passive12's random range against the original, resistance variations, other ranks, paced repeated casts, player targets, actual SQL, nonneutral secondary/fatal effects and failures remain separate. The fixture loads an existing rank; it does not claim acquisition parity.
