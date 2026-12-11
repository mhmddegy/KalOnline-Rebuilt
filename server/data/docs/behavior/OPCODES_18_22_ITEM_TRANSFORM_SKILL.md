# Opcodes 18-22 - Item Durability, Prefix, Transform, Info, And Skill Redistribute

## IDA Evidence

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`
- Switch disassembly: `docs/reverse/opcodes-18-22-disasm.json`
- Handler decompiles:
  - `0x414c20` `UpdateItemCurEnd`
  - `0x414cb0` `CSocket::UpdateItemPrefix`
  - `0x414d60` `CSocket::UpdateTransformItem`
  - `0x414e10` `UpdateItemInfo`
  - `0x415070` `CSocket::SkillRedistribute`

## Case 18 - UpdateItemCurEnd

The isolated follow-up restores original414C20 local CDB ownership across update and audit. Both Win32 configurations compile and all four ordinary Main57 real-peer persistence/reload pairings pass exact12 endurance writes/24 total mutations. Direct matching-Original DB18 failure/held-SQL/concurrency and other handlers' ownership gaps remain unresolved. [Exact scope and evidence](CUREND_STATEMENT_OWNERSHIP.md).

- Format: `ddb`
- SQL:

```sql
UPDATE Item SET [CurEnd] = curEnd WHERE [IID] = itemId
```

Log:

```text
LOG_DB(9, 23, playerId, 0, itemId, curEnd, 0, 0, 0)
```

## Case 19 - UpdateItemPrefix

- Format: `ddbb`
- Fields: `itemId`, `playerId`, `newPrefix`, `clearInfoFlag`
- SQL:

```sql
UPDATE Item SET [Prefix] = newPrefix WHERE [IID] = itemId
```

Log:

```text
LOG_DB(9, 27, playerId, 0, itemId, newPrefix, 0, 0, 0)
```

If `clearInfoFlag` is non-zero, the original calls `UpdateItemInfo(itemId, playerId, 64, 0, reason=255)`.

## Case 20 - UpdateTransformItem

- Format: `dddbb`
- Fields: `itemId`, `playerId`, `exp`, `level`, `levelUp`
- SQL:

```sql
-- levelUp != 0
UPDATE Item SET [Num] = exp, [MaxEnd] = level WHERE [IID] = itemId

-- levelUp == 0
UPDATE Item SET [Num] = exp WHERE [IID] = itemId
```

Log occurs only when `levelUp != 0`:

```text
LOG_DB(10, 29, playerId, 0, itemId, exp, level, 0, 0)
```

## Case 21 - UpdateItemInfo

December1 erratum: archived IDA strings below describe reconstructed intent. Matching Original F5 has NUL at42CA7C instead of `b`,and an empty literal42CA4C instead of Protect UPDATE. InfoAND SQL is intact,but the Original parser leaves the clear audit-reason destination untouched; one retained trace logs0 rather than supplied10. This is unresolved,not a portable0 rule. Rebuilt short-reason/Protect checks do not prove these Original semantics. [Exact discrepancy](../reverse/data17-original-clear-discrepancy.json).

The isolated protection99 follow-up restores the matching Original's handler-local CDB lifetime across both SQL operations and audit. Exact SQL/parsing/logging is preserved; both new images compile but runtime acceptance is pending. [Wire fields,ownership evidence and scope](PROTECTION99_DATA_INTERFACE.md).

- Format: `dddb`, then tail depends on set flag.
- Set branch tail: `wddb`
- Clear branch tail: `b`

Set branch:

```sql
UPDATE Item SET [Info] = [Info] | info WHERE [IID] = itemId
UPDATE Item SET [Protect] = protect WHERE [IID] = itemId -- only when info & 0x40
```

Clear branch:

```sql
UPDATE Item SET [Info] = [Info] & ~info WHERE [IID] = itemId
```

Logs:

```text
LOG_DB(9, 44, playerId, 1, itemId, info, wordValue, value3, value4)
LOG_DB(9, 44, playerId, 0, itemId, info, reason, 0, 0)
```

The original emits `LOG_ERR("CSocket::UpdateItemInfo() Protect Number Error ...")` if `((info & 0x40) == 0 || !protect) && (info & 0x7FF00) == 0`.

## Case 22 - SkillRedistribute

- Format: `dbbw`
- SQL:

```sql
-- skillLevel != 0
UPDATE Skill SET [Level] = skillLevel WHERE [PID] = playerId AND [Index] = skillIndex

-- skillLevel == 0
DELETE Skill WHERE [PID] = playerId AND [Index] = skillIndex

UPDATE Player SET [SUPoint] = skillPoint WHERE [PID] = playerId
```

Logs:

```text
LOG_DB(0, 30, playerId, 0, 0, skillIndex, skillLevel, 0, 0)
LOG_DB(0, 18, playerId, 0, 0, 24, skillPoint, 0, 0)
```

## Ownership Decision

`ItemService` owns item SQL for cases `18`, `19`, and `20`; case `21` remains in `CSocket` for now because the original interleaves packet-tail parsing, protect validation, optional `Protect` SQL, and log/error behavior. `SkillService` owns skill redistribute SQL for case `22`. `CSocket` owns packet parsing, `LOG_DB`, and cross-handler calls.

## Remaining Verification

- [ ] Confirm case `19` clear reason `255` with runtime traces.
- [ ] Confirm transform `exp`/`level` names against gameplay traces; IDA only proves column usage.
- [ ] Move `UpdateItemInfo` SQL into `ItemService` only if doing so does not obscure the original packet-tail behavior.
