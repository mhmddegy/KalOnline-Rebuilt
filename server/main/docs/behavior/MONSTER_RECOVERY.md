# Ordinary monster HP recovery

The matching Clean Repack original is `MainServer - 3.exe`, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The rebuild implements the neutral surviving ordinary monster's separate one-second recovery tick. The scoped original and rebuilt checks are recorded below. [Retaliation and AI clocks](MONSTER_RETALIATION.md)

## Tick and damage deadline

The manager callback `0x438AB0` uses timer ID 1 to visit the tick virtual at `0x438C13`, then rearms after 1,000 ms at `0x438C30`. This is distinct from the 30 ms AI scan. The real-monster tick is `0x43D140`. After its deletion guard and shared buff visit `0x40B5F0`, it locks the monster and samples `GetTickCount()`.

For the ordinary surviving branch, `0x43D1C5–0x43D1E2` tests current HP below computed maximum and unsigned `now >= recoveryDeadline`. The deadline is the dword at `monster+0x1D8`. Construction initializes it from the same sampled clock as the next-action field at `0x439057–0x439069`. The positive-damage callback `0x43EB40` reverses facing from its attacker, writes `GetTickCount()+20000` at `0x43EB69` and clears rest at `0x43EB72`. Another accepted damage event postpones recovery again. Misses follow a separate defense route and do not execute this callback.

A due recovery adds maximum HP through property selector 7, then clears all contribution entries at `0x43D1F5–0x43D1FE`. The updater `0x43B030` clamps the addition at maximum and broadcasts S2C72 `dbd {monsterRuntimeId,7,currentHp}` at `0x43B114`. The neutral frame is 12 bytes, beginning `0C 00 48`. It uses the monster's ordinary common-sight route. The tick leaves the recovery deadline unchanged; full HP suppresses subsequent notices.

The tick also contains a distinct general-state bit-1 deadline branch at `0x43D18D` for death action and deferred deletion. That branch and the shared buff effects require their own coverage. Neutral living recovery does not establish parity for them.

## Hostility ownership

`0x43F1C0` drops each contribution's player reference, clears the contribution map and writes zero to total damage at `monster+0x25C`. It does not reset the separately held target pointer at `+0x1D0` or selected maximum at `+0x260`. A recovered monster can therefore retain its target and attack/chase state even though all recorded damage shares were erased.

The next positive damage from the same target updates that selected maximum to the new contribution at `0x43D3F5`. A different contributor must exceed the retained maximum at `0x43D3BC` before replacing the target. This distinction matters for target ownership and later kill experience, and must survive recovery implementation.

## Acceptance cases and source capture

Use a surviving ordinary monster with known maximum HP. Record an accepted player hit, then move the player beyond retained sight or otherwise retire its target to keep the recovery interval observable without repeated combat. Verify no HP update before 20 seconds after the last accepted hit, then one maximum-HP S2C72 on a due one-second visit. A second hit must postpone that deadline. Keep a second entered viewer to verify common sight scope and a later viewer to verify the restored create record.

A component fixture can verify exact boundary equality and contribution reset while preserving the selected target and maximum. A later kill should use only post-recovery contributions for experience. Dead monsters, modifiers, rest, shared buff effects and timer ordering across simultaneous events remain separate cases.

[Captured IDA evidence](../reverse/monster-recovery-evidence.json) records six raw PE/IDB matches: `0x43D140–0x43D20F`, `0x43B030–0x43B127`, `0x43F1C0–0x43F25F`, `0x43EB40–0x43EC1C`, `0x438AB0–0x438C3B` and `0x438FC0–0x4390B9`. The hostility setter is included as related static evidence, with its matching range already recorded in [retaliation](MONSTER_RETALIATION.md#static-comparison).

## Matching-original runtime

The fingerprinted original passed the two-hit recovery fixture on the authored blocked chase corridor. The player dealt 24 and 29 HP damage to one 133 HP monster, then retreated from `(136,128)` to `(200,128)` after each hit and observed its chase stop. The player stayed in the monster's common sight through the recovery interval. The healing notice came 22,990 ms after the first hit and 20,462 ms after the second. The decoded frame was `0C0048160000000785000000`, carrying that run's runtime ID, selector 7 and 133 HP. The next service interval produced no duplicate update. The scripted database peer received no recovery write. The full logout save carried the retreat coordinates and player HP 149 in this sample. [Reference contract](../../tests/parity/traces/README.md#monster-recovery)

A fresh comparison passed the original and both standalone Win32 builds. The normalized contracts matched the archived original byte for byte. The restore arrived 20,500 ms after the second hit on the original, 20,475 ms in Debug and 20,536 ms in Release. It arrived after the first hit's entire 20–22 second window in all three runs. A later observer, simultaneous timer ordering, and recovery while retaining an active target remain outside this process fixture.

## Rebuilt verification

Both standard Win32 solution builds generated EXE, PDB and MAP outputs and passed all eleven native scripted groups. The new case verifies silence before the superseded deadline and one tick below the final deadline, recovery at equality, and no postponement from a miss. Near viewers receive the same full-HP frame; a later viewer receives the same ID and maximum HP in its create record. A challenger below the retained selected maximum does not steal the target. The challenger alone kills after recovery and receives 15 experience while the old contributor receives none. Exact subsequent property saves carry those balances.

The focused sibling regression in `mainsvrt-data-session-fb7eb5b4d89b4f25805de991b60d489a` passed both Main harness configurations against rebuilt Release AuthSvrT game-listener and DataSvrT peers. It verified the shared stat/Vitality, manual equipment, promotion and saved-position travel paths with exact disposable SQL audits and preserved sentinels. The dedicated recovery cases use synthetic loopback peers. Shared monster buff processing and deferred death ticks remain unimplemented.
