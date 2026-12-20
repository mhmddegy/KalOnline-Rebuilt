# Seal boss 213: direct PK victim of overrun (13)

The disposable country-2 map-3 fixture sets the owner's general state to 0x100 through quest 15032/1 after stage 4. This is not permission to enable the production seal event. The ordinary event fence is unchanged. The area precheck admits only a PK victim who is also the selected target of overrun. PK bystanders, other area skills, paired PvP and unresolved protection states remain guarded before damage.

## Acceptance and provenance

See [skill 13 instruction ranges](../reverse/SEAL_BOSS_SKILL13_DAMAGE.md) and the [original capture](../../tests/parity/traces/seal-pk-overrun-original/README.md). The reference is the existing hash-identified original capture, not a new original execution. The new tests use separately built MainSvrT.SealFixture.exe images; they do not claim that an ordinary production binary accepts the event.

All three observed the owner's state transition and quest continuation, S2C61 preparation (action 5, skill 13), S2C61 owner death (action 9), positive S2C10 damage (form 22, skill 13), and one S2C63 result (skill 13, same caster/victim, form 0, rank 1). No S2C95 or Data frame was seen in the two-second post-hit window. IDs and damage magnitude are not fixed replay inputs.

| Image | SHA-256 | Damage in this capture | Raw damage / result |
| --- | --- | ---: | --- |
| Original | D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4 | 148 | 11000A160D3B0000003100000094000000 / 0E003F0D3B000000310000000001 |
| Debug fixture | 647ECE6D6B83083FC97E13BA5C37F509CFCDA56C448101542AEBC4FAEC0E17EA | 148 | 11000A160D0C0000000B00000094000000 / 0E003F0D0C0000000B0000000001 |
| Release fixture | 02285B215D8AC18BCAB292E5C659E2BCF6A03FF677CD240796717732E5A92BB6 | 148 | 11000A160D0C0000000B00000094000000 / 0E003F0D0C0000000B0000000001 |

The original sent two movement frames (36), while each rebuilt fixture sent a single stopped frame (37). Do not infer movement equality. The diagnostic intentionally stops before retirement. Other inventories, drop behavior, other targets, skill variants, damage distributions, persistence, movement and real client interaction are not established.

## Reproduction

Set MAINSVRT_SEAL_PK=1 and MAINSVRT_SEAL_SKILL13=1 in a disposable process only. Use tests/parity/Compare-Bootstrap.ps1 with the verified reference, -ObserveNpcSealBossSummon and -CasePattern running-client-npc-seal-boss-summon. Original-only observation uses -ReferenceOnly and ends with a diagnostic stop. For each rebuilt configuration separately provide -DebugExecutable, -ReleaseExecutable, -SealFixtureDebugSha256 and -SealFixtureReleaseSha256 for the isolated seal fixtures, plus -SealFixtureComparison -SealFixtureOnly -Configurations Debug (then Release). Keep all real stage timers, image leases and preflights. The wrapper requires the bounded ordered sequence before reporting PASS.
