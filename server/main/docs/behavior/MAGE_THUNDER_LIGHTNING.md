# Mage Thunder Lightning (class 1, index 42)

The existing single-target skill path now handles the lightning selector, rank-dependent power and configured MP + 8 per rank. See the [static analysis](../reverse/MAGE_THUNDER_LIGHTNING_PREREQUISITES.md) and [11 matching IDA/PE ranges](../reverse/MAGE_THUNDER_LIGHTNING_IDA_BYTES.json).

## Guarded run, 2026-12-17

Use tests/parity/Compare-Bootstrap.ps1 with the documented reference, Debug and Release paths and the switches `-VerifyMageThunderLightning -VerifyMageThunderLightningPlayer -CasePattern 'running-client-mage-thunder-lightning*'`. Three separate contracts passed on all three images. These were canonical working-tree images, including pending changes elsewhere; both Win32 builds also passed 45 checks via Invoke-ConfigTests.ps1. Both emitted the existing C4459 warning in ItemModifierConfigTests.cpp.

- Level 9, intelligence 60, fixed 100 magic, 1,272-HP monster: rank 1 debits 38 MP (213 to 175), rank 2 debits 46 (213 to 167). Bound the actual damage to 548-1,038 and 623-1,263 respectively; checked Rage against floor(damage/10) and the retirement save before normalizing those random values. Bound actor IDs and checked the load calendar before normalizing them.
- Rank 1, two entered clients: compare preparation, MP, capped 271 HP loss, knockout, retirement, Auth logout and a scripted caster reload. No production account, real client or SQL service is part of these cases.
- Not established: identical random sequences, timing boundaries, rank 2 against players, non-neutral runtime resistance and passives, or real-client and SQL persistence.

### SHA-256 of tested images and normalized contracts
- MainOriginal: D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4
- MainDebug: 31BFBB08C7850B7F67C0535FB34F61EFFD07AA1E5D2A80E81C066CB88BA435A9
- MainRelease: BDAC62C2DC0128BEFB8F70E06B26FBD7D344711FC42162F7558CA34E1D592583
- running-client-mage-thunder-lightning: 79958B2696C43FDF69CA9FD748EE7BE2EB4E826E429F3D6838813437FB10C7B5
- running-client-mage-thunder-lightning-player: FA02906327E30A0FC776292191A6A47FF1A8CDDD801843B83539556D4FE91AD2
- running-client-mage-thunder-lightning-rank2: 8D0FC597A03ECFDD124111CB15A75C7F9D9DAAD0DA6C4D378C7EF28C29B40818
