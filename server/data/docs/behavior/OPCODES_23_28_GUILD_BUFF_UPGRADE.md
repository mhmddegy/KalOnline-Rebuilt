# Opcodes 23-28 - Guild Alliance, Buff Remain, Castle Tax, And Upgrade

## IDA Evidence

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`
- Switch disassembly: `docs/reverse/opcodes-23-28-disasm.json`
- Handler decompiles:
  - `0x4180a0` `GuildAllianceCreate`
  - `0x418140` `GuildAllianceJoin`
  - `0x415180` `SaveBuffRemain`
  - `0x418300` `GuildAllianceDelete`
  - `0x418ac0` `GuildCastleSetTax`
  - `0x414f80` `UpdateItemUpgrade`

## Case 23 - GuildAllianceCreate

- Format: `dd`
- SQL:

```sql
UPDATE Guild SET AID=allianceId WHERE GID=allianceId
INSERT INTO GuildAlliance VALUES (allianceId,0,0,0,0,0,0,0,date)
```

Log:

```text
LOG_DB(11, 33, allianceId, 0, 0, date, 0, 0, 0)
```

## Case 24 - GuildAllianceJoin

- Format: `ddb`
- SQL always starts with:

```sql
UPDATE Guild SET AID=allianceId WHERE GID=guildId
```

Slot `1..7` updates `GuildAlliance.GID2..GID8` respectively. Valid slots log:

```text
LOG_DB(11, 34, allianceId, guildId, 0, slot, 0, 0, 0)
```

Invalid slots emit:

```text
CSocket::AllianceJoin() alliance count error (aid:%d,gid=%d,count:%d)
```

## Case 25 - SaveBuffRemain

- Format: `dbdb`
- SQL:

```sql
-- updateType == 0
INSERT INTO BuffRemain VALUES( playerId, type, remain)

-- updateType == 1
DELETE BuffRemain WHERE [PID] = playerId AND [Type] = type

-- updateType == 2
UPDATE BuffRemain SET [Remain] = remain WHERE [PID] = playerId AND [Type] = type
```

No `LOG_DB` call appears in the recovered handler.

## Case 26 - GuildAllianceDelete

- Format: `d`
- SQL:

```sql
DELETE FROM GuildAlliance WHERE GID1=allianceId
UPDATE Guild SET AID=0 WHERE AID=allianceId
```

Log:

```text
LOG_DB(11, 35, allianceId, 0, 0, 0, 0, 0, 0)
```

## Case 27 - GuildCastleSetTax

- Format: `dd`
- SQL:

```sql
UPDATE GuildCastle SET [Tax] = tax WHERE [CID] = castleId
```

No `LOG_DB` call appears in the recovered handler.

## Case 28 - UpdateItemUpgrade

- Format: `ddbb`
- SQL:

```sql
-- valueType == 1
UPDATE Item SET [UpgrRate] = value WHERE [IID] = itemId

-- valueType == 2
UPDATE Item SET [UpgrLevel] = value, [UpgrRate] = 0 WHERE [IID] = itemId
```

Logs:

```text
LOG_DB(13, 46, playerId, 0, itemId, 1, value, 0, 0)
LOG_DB(13, 47, playerId, 0, itemId, 2, value, 0, 0)
```

## Ownership Decision

`GuildService` owns alliance and castle SQL, `BuffService` owns `BuffRemain`, and `ItemService` owns upgrade SQL. `CSocket` owns packet parsing, log/error behavior, and the invalid alliance-slot branch.

## Remaining Verification

- [ ] Confirm alliance slot values and guild/alliance IDs against golden guild runtime traces.
- [ ] Confirm `SaveBuffRemain` unknown update types are true no-ops.
- [ ] Confirm castle tax packet field order with original castle admin flow traces.
