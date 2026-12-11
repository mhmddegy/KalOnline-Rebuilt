# Opcodes 11-17 - Storage, Quest, Property, And Item XValue

## IDA Evidence

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`
- Switch disassembly: `docs/reverse/opcodes-11-17-disasm.json`
- Handler decompiles:
  - `0x414460` `CSocket::PutInStorage`
  - `0x414520` `CSocket::PutOutStorage`
  - `0x414600` `CSocket::InsertQuestFlag`
  - `0x414690` `CSocket::UpdateQuestFlag`
  - `0x414720` `CSocket::SaveSpecialty`
  - `0x4147b0` `CSocket::UpdateProperty`
  - `0x414aa0` `CSocket::UpdateItemXValue`

## Case 11 - PutInStorage

- The hash-confirmed Clean Repack PE constructs a local `CDB` at `0x414481` and releases it at `0x41450A`. The rebuilt handler uses the same statement lifetime.
- Format: `dddbd`
- Fields: `itemId`, `playerId`, `accountId`, `updateType`, `number`
- SQL:

```sql
-- updateType == 0
UPDATE Item SET [PID] = accountId, [Info] = ( [Info] & 2097128) | 16 WHERE [IID] = itemId

-- updateType == 1
UPDATE Item SET [Num] = [Num] + number WHERE [IID] = itemId
```

Log:

```text
LOG_DB(5, 15, playerId, accountId, itemId, 0, 0, number, updateType)
```

## Case 12 - PutOutStorage

- The hash-confirmed Clean Repack PE constructs a local `CDB` at `0x414541` and releases it at `0x4145E2`. The rebuilt handler uses the same statement lifetime.
- Format: `ddbd`
- Fields: `itemId`, `playerId`, `updateType`, `number`
- SQL:

```sql
-- updateType == 0
UPDATE Item SET [PID] = playerId, [Info] = [Info] & -17 WHERE [IID] = itemId

-- updateType == 1
UPDATE Item SET [Num] = [Num] - number WHERE [IID] = itemId

-- updateType == 2
DELETE FROM Item WHERE [IID] = itemId
```

Log:

```text
LOG_DB(6, 15, playerId, 0, itemId, 0, 0, -number, updateType)
```

Both rebuilt Win32 configurations passed a mode-zero deposit and withdrawal of a five-unit item in disposable SQL. The audit verified the exact flag masks, change of owner, unchanged quantity and unrelated row, socket silence, and both reason-15 info records. [Fixture procedure](../../tests/integration/README.md#whole-storage-transfers)

## Paired General stack transfers

Main's `CItemGeneral::StorageIn` at `0x42D180` and `CItemGeneral::StorageOut` at `0x42D460` establish four adjacent frame orders. The active Main IDB agrees with the confirmed Clean Repack Main PE across `0x42D180–0x42D456` and `0x42D460–0x42D669`. The original Data handlers apply the mode-specific statements above independently.

| Transfer | First write | Second write |
| --- | --- | --- |
| Merge into storage | DB11 mode 1 credits the account-owned destination at `0x42D25C` | DB8 decreases the character's source at `0x42D294`, or DB3 deletes it at `0x42D2DC` |
| Split into storage | DB6 inserts the account-owned row at `0x42D348` | DB8 decreases the character's source at `0x42D377` |
| Merge into inventory | DB8 credits the character-owned destination at `0x42D51B` | DB12 mode 1 decreases the account's source or mode 2 deletes it at `0x42D56A` |
| Split into inventory | DB12 mode 1 decreases the account's source at `0x42D5DC` | DB6 inserts the character-owned row at `0x42D61B` |

DB6, DB8 and DB3 carry item reason 15. DB6 uses prefix zero, default durability, the source version and `Info & 0x88`, plus the storage bit for deposits. DB3 carries the consumed quantity, the version shifted left by eight and two zero audit fields. The inventory merge and storage merge predicates compare index and `Info & 0x88`, with version equality in country 2. [Main instruction evidence](../../../MainSvrT/docs/behavior/STORAGE_TRANSFERS.md#partial-and-merged-general-stack-evidence)

Rebuilt Main enqueues each pair in original frame order on one connection. Rebuilt Data holds a complete prefix until it can inspect the next frame, including when a TCP read ends inside the pair. It routes a recognized pair to the character PID bucket and uses one local SQL transaction. The transaction verifies `Player.UID`, source and destination ownership, storage state, quantities, index and state masks. It preserves existing extension fields on quantity changes and initializes the new row's unused fields to zero. The original audits follow the successful commit in frame order. Neither frame has a reply.

Rebuilt Data discards a standalone nonzero storage mode, reason-15 insert or positive reason-15 DB8 credit when it cannot form a pair. An unrelated next frame remains eligible for normal dispatch. The wallet fee uses a generic DB8 decrease or DB3 delete and remains an independent IID-keyed write after the sender's storage frames. A malformed stream has no correlation token to distinguish an unpaired inventory debit from a fee. Whole mode zero retains IID-keyed processing. A read on another bucket can observe earlier state until its relevant queue drains. SQL failure leaves the pair unapplied, while the one-way legacy wire leaves Main without a settlement acknowledgement. Matching-original runtime behavior for these differences remains open.

Both rebuilt Win32 configurations passed disposable SQL tests for the four transfer types, depletion by DB3 and DB12 mode 2, fragmented TCP intake, exact rows and field preservation, another account's sentinel, an independent wallet fee, and original audit fields. The fixture forced a constraint error after a destination credit and a duplicate IID after a source decrease. Both errors rolled back the first write and produced no audits. [Fixture procedure](../../tests/integration/README.md#paired-stack-storage-transfers)

## Cases 13 And 14 - Quest Flags

- Format: `dwbb`
- Fields: `playerId`, `quest`, `flag`, `clear`

Case `13` inserts:

```sql
INSERT INTO Quest VALUES ( playerId, quest, flag, clear)
```

Clean Repack schema compatibility:

```sql
INSERT INTO Quest ([PID], [Quest], [Flag], [Clear]) VALUES ( playerId, quest, flag, clear)
```

The original SQL at `0x414646` supplies four values. The observed Clean Repack `Quest` table has trailing non-null columns `QuestTime`, `QuestRepeat`, and `MonsterCount` with defaults, which requires a column list for SQL Server to apply those defaults.

Case `14` updates:

```sql
UPDATE Quest SET [Flag] = flag, [Clear] = clear WHERE [PID] = playerId AND [Quest] = quest
```

Both log:

```text
LOG_DB(7, 16, playerId, 0, 0, quest, flag, clear, 0)
```

## Case 15 - SaveSpecialty

- Format: `db`
- SQL:

```sql
UPDATE Player SET [Specialty] = [Specialty] | specialty WHERE [PID] = playerId
```

Log:

```text
LOG_DB(0, 17, playerId, 0, 0, specialty, 0, 0, 0)
```

## Case 16 - UpdateProperty

- Initial format: `db`, then the remaining payload is passed into `UpdateProperty`.
- Supported property types:
  - `0`: one byte, `Strength`
  - `1`: one byte, `Health`
  - `2`: one byte, `Intelligence`
  - `3`: one byte, `Wisdom`
  - `4`: one byte, `Dexterity`
  - `23`: word, `PUPoint`, then reads the next property type byte and continues
  - `24`: word, `SUPoint`
  - `30`: word, `Contribute`

Each successful update logs:

```text
LOG_DB(0, 18, playerId, 0, 0, propertyType, value, 0, 0)
```

For Strength allocation, original Main writes one opcode `16` with `dbwbb {PID, 23, remainingPoints, 0, Strength}` at `0x454373`. The confirmed Data PE reads the points at `0x414935`, updates `PUPoint` at `0x41494A`, reads the next selector at `0x41498E`, and updates `Strength` at `0x41482B`. The two statements and audits occur in that order. The write is silent on the Data connection. [Main allocation evidence](../../../MainSvrT/docs/behavior/STAT_ALLOCATION.md)

Both rebuilt Win32 variants passed a disposable SQL trace using `dbwbb {7137, 23, 1, 0, 60}` and an adjacent opcode `1` reload for PID 7137. The exact reload response and SQL confirmed that two available points and base Strength 59 changed to one point and Strength 60. The trace checked an unrelated character's stats, socket silence and both info audits in order. Matching-original runtime verification remains open. [Fixture procedure](../../tests/integration/README.md#chained-strength-allocation)

## Case 17 - UpdateItemXValue

- Format: `ddbbb`
- Fields: `itemId`, `playerId`, `propertyType`, `xValue`, `clearInfoFlag`
- SQL property map:
  - `9`: `XHit`
  - `10`: `XDodge`
  - `15`: `XDefense`
  - `27`: `XAttack`
  - `28`: `XMagic`

Log:

```text
LOG_DB(9, 21, playerId, 0, itemId, propertyType, xValue, 0, 0)
```

If `clearInfoFlag` is non-zero,the original passes `UpdateItemInfo` Info64,clear mode,and the address of propertyType. The archived IDA says its consumer format is `b`,but matching F5 has an empty literal42CA7C and does not consume that reason. The exact clear-reason field is unresolved. Data17's recognized property SQL and unconditional9/21audit now pass strict Original/Debug/Release failure/byte/unknown/foreign-IID checks. [Current statement and runtime scope](DATA17_STATEMENT_OWNERSHIP.md).

## Ownership Decision

`ItemService` owns storage and item X-value SQL. `QuestService` owns quest flag SQL. `PlayerService` owns specialty and property-column SQL. `CSocket` owns packet parsing, chained property-tail parsing, original log order, and the `UpdateItemInfo` follow-up from case `17`.

## Remaining Verification

- [ ] Confirm case `16` chained `PUPoint` behavior with original packet traces.
- [ ] Confirm update-type values other than `0`, `1`, and `2` are intentionally SQL no-ops but still logged.
- [ ] Confirm `UpdateItemXValue` follow-up `UpdateItemInfo` uses the property type byte as the clear reason in all original traces.
