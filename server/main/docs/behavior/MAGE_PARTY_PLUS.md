# Mage Healing Party Plus

Mage skill57 heals eligible nearby party members or the caster when solo. One cast computes `550 + floor(8 × caster level / 11) + random(0..100)`, then applies cooldown scaling and each recipient's maximum-HP cap. The caster pays configured MP plus `15 × rank`. Each recipient's visible healing effect uses S2C10 form10; the cast also sends a support result.

The matching Original, Debug and Release agree on the recorded rank-1 two-member party scenario. It verifies the shared random amount's valid range, recipient and packet order, HP and party projections, MP, result and retirement; the random amount is normalized only after validation. [Static evidence](../reverse/MAGE_PARTY_PLUS_PREREQUISITES.md), [traces](../../tests/parity/traces/mage-party-plus/README.md). Uncapped HP, solo behavior, early cooldown pacing, larger parties, SQL and actual client play remain open. Skill58 is covered separately by [Healing Party Instance](MAGE_PARTY_INSTANCE.md).
