# Mage healing persistence contract

The rebuilt normal-entry self and targeted heals persist the resulting current HP and caster MP during ordinary character retirement. In the synthetic disposable-catalog case, both actors start at HP 200/271 and reach 271; the caster spends MP 213 to 201 to 191. Both actors cold-load with those values, their learned skills and inventory intact. Unrelated seeded character, item, skill and state rows remain unchanged.

This contract is verified for Main Debug and Release against Data Debug and Release with the dedicated Auth fixture. The healing amounts are capped and therefore do not independently distinguish the effective-Wisdom formula or random rolls. It is a rebuilt interoperability result, not a matching-original SQL comparison. [Receipts, fingerprints and fixture scope](../reverse/mage-healing-composed-sql/README.md); [static and matching-original scripted-peer evidence](MAGE_HEALING.md).
