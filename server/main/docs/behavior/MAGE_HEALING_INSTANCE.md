# Mage Healing Instance

Mage skill55 heals a selected registered live player on the same map by `(20 × rank + 15)%` of the recipient's maximum HP, adjusted for cooldown pacing and capped at the recipient's maximum. The caster pays configured MP plus `30 × rank`, and visible players receive a support result.

The matching Original, Debug and Release agree on a rank-1 entered two-player case: HP100/271 becomes194, the caster pays130 MP under the fixture's authored MP100 setting, both players receive the result and retire normally. [Original static evidence](../reverse/MAGE_HEALING_INSTANCE_PREREQUISITES.md), [comparison traces](../../tests/parity/traces/mage-healing-instance/README.md). The supplied configuration uses MP190; that setting, higher ranks, cooldown pacing, admission boundaries, SQL and actual client play remain unverified at runtime.
