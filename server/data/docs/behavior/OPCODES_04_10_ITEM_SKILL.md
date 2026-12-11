# Opcodes 04-10 - Item And Skill Mutations

## IDA Evidence

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`
- Switch disassembly: `docs/reverse/opcodes-06-10-disasm.json`
- Handler decompiles:
  - `0x413f50` `CSocket::PutOnItem`
  - `0x413fc0` `CSocket::PutOffItem`
  - `0x414030` `CSocket::InsertItem`
  - `0x414120` `CSocket::UpdateItemPID`
  - `0x414200` `CSocket::UpdateItemNum`
  - `0x4142c0` `CSocket::InsertSkill`
  - `0x414390` `CSocket::SkillUp`

## Case 4 - PutOnItem

- Format: `d`
- SQL:

```sql
UPDATE Item SET [Info] = [Info] | 1 WHERE [IID] = itemId
```

No `LOG_DB` call appears in the recovered handler body.

## Case 5 - PutOffItem

- Format: `d`
- SQL:

```sql
UPDATE Item SET [Info] = [Info] & -2 WHERE [IID] = itemId
```

No `LOG_DB` call appears in the recovered handler body.

## Case 6 - InsertItem

- Format: `dwbddbbdb`
- Fields:

```text
d itemId
w index
b prefix
d info
d number
b maxEnd
b setGem
d playerId
b logType
```

The original handler checks `itemId != 0` and `abs(itemId - CSocket::s_nIID) <= 1000`. On success it updates `s_nIID`, inserts the item, and logs:

```text
LOG_DB(2, logType, playerId, 0, itemId, index, number, 0, 0)
```

The SQL sets `CurEnd` equal to `MaxEnd`; the second byte after `maxEnd` is used as `SetGem`.

## Case 7 - UpdateItemPID

- Format: `dddwbd`
- Fields:

```text
d itemId
d oldPlayerId
d newPlayerId
w index
b logType
d number
```

If `logType == 10`, the original also changes item storage/equipment flags:

```sql
-- newPlayerId != 0
UPDATE Item SET [PID] = newPlayerId, [Info] = [Info] & -5 WHERE [IID] = itemId

-- newPlayerId == 0
UPDATE Item SET [PID] = 0, [Info] = [Info] | 4 WHERE [IID] = itemId
```

Otherwise:

```sql
UPDATE Item SET [PID] = newPlayerId WHERE [IID] = itemId
```

Log:

```text
LOG_DB(3, logType, oldPlayerId, newPlayerId, itemId, index, number, 0, 0)
```

## Case 8 - UpdateItemNum

- Format: `ddwdb`
- SQL:

```sql
UPDATE Item SET [Num] = [Num] + number WHERE [IID] = itemId
```

Log is suppressed for log types `9` and `41`. For log types `25`, `12`, and `11`, log is suppressed unless `abs(number) >= 1000`.

The hash-confirmed Clean Repack PE constructs an operation-local `CDB` at `0x414221` before the SQL call at `0x41423E`. The rebuilt operation uses a local statement. The disposable fixture checks signed decrements, preservation of an unrelated row, socket silence, and visibility of the configured log reasons.

```text
LOG_DB(4, logType, playerId, 0, itemId, index, number, 0, 0)
```

## Case 9 - InsertSkill

- Format: `dbw`
- SQL:

```sql
INSERT INTO Skill VALUES ( playerId, skillIndex, 1)
UPDATE Player SET [SUPoint] = skillPoint WHERE [PID] = playerId
```

Logs:

```text
LOG_DB(0, 14, playerId, 0, 0, skillIndex, 1, 0, 0)
LOG_DB(0, 18, playerId, 0, 0, 24, skillPoint, 0, 0)
```

## Case 10 - SkillUp

- Format: `dbbw`
- SQL:

```sql
UPDATE Skill SET [Level] = [Level] + 1 WHERE [PID] = playerId AND [Index] = skillIndex
```

The player `SUPoint` update is skipped for skill index `11`.

```sql
UPDATE Player SET [SUPoint] = skillPoint WHERE [PID] = playerId
```

Logs:

```text
LOG_DB(0, 14, playerId, 0, 0, skillIndex, skillLevel, 0, 0)
LOG_DB(0, 18, playerId, 0, 0, 24, skillPoint, 0, 0) -- skipped for skillIndex 11
```

## Ownership Decision

`ItemService` owns cases `4` through `8` because they are item-table mutations. `SkillService` owns cases `9` and `10` because they mutate the `Skill` table and related `Player.SUPoint`. `CSocket` keeps packet parsing, IID validation, and `LOG_DB` emission.

## Remaining Verification

- [ ] Confirm `CSocket::s_nIID` initial value and cross-connection sharing behavior against original runtime.
- [ ] Confirm exact behavior when SQL execution fails; the recovered handlers generally ignore the return value for these cases.
- [ ] Confirm case `6` field names and `SetGem`/`CurEnd` behavior with golden packet and DB traces.
