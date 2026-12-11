# Opcodes 72-73: Rename

Source evidence:

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`
- Case `72`: `ReadPacket("ddss")`, handler `CSocket_ChangePlayerName` at `0x41a890`
- Case `73`: `ReadPacket("ddss")`, handler `CSocket_ChangeGuildName` at `0x41aa30`

## Opcode 72: ChangePlayerName

- Dispatch packet: `ddss`
  - `d`: request id
  - `d`: player id
  - `s`: old player name
  - `s`: new player name
- Primary SQL: `UPDATE Player SET [Name] = '%s' WHERE [PID] = %d`
- The primary SQL uses `CDB::ExecuteInsertUnique`; original success is return value `0`.
- Failure response: opcode `26`, format `dbs`, success byte `0`, new player name.
- Success SQL order:
  1. `UPDATE MLM SET [Name] = '%s' WHERE [RPID] = %d AND [Relation] <> 0`
  2. `UPDATE PKBulletin SET [NameCatch] = '%s' WHERE [NameCatch] = '%s'`
  3. `UPDATE PKBulletin SET [NameAssassin] = '%s' WHERE [NameAssassin] = '%s'`
  4. `UPDATE Friend SET [FName] = '%s' WHERE [FPID] = %d`
  5. `UPDATE Mail SET [SName] = '%s' WHERE [SPID] = %d`
  6. `UPDATE Mail SET [RName] = '%s' WHERE [RPID] = %d`
  7. `INSERT INTO NameChanged VALUES (GETDATE(), 0, %d, '%s', '%s')`
- Success response: opcode `26`, format `dbs`, success byte `1`, new player name.
- The matching F5 handler constructs an operation-local CDB at `0x41A8B1` and destroys it at `0x41AA12`. The rebuilt Data72 handler now uses the same ownership; other statement and failure behavior is unchanged.
- Pending disposable acceptance: `Invoke-TeleportAckTests.ps1 -VerifyPlayerRenamePersistence` checks duplicate refusal and populated Player, MLM, PKBulletin, Friend, Mail and NameChanged success propagation, including unrelated rows. This fixture has not been run yet and does not establish concurrent or full Main interoperability.
- Response opcode evidence: original writes `D2S_GUILD_SECEDECHECK | 0x10` at `0x41a9e1` and `0x41aa00`.

## Opcode 73: ChangeGuildName

- Dispatch packet: `ddss`
  - `d`: request id
  - `d`: guild id
  - `s`: old guild name
  - `s`: new guild name
- Primary SQL: `UPDATE Guild SET [Name] = '%s' WHERE [GID] = %d`
- The primary SQL uses `CDB::ExecuteInsertUnique`; original success is return value `0`.
- Failure response: opcode `27`, format `dbs`, success byte `0`, new guild name.
- Success SQL order:
  1. `UPDATE PKBulletin SET [NameGuild] = '%s' WHERE [NameGuild] = '%s'`
  2. `INSERT INTO NameChanged VALUES (GETDATE(), 1, %d, '%s', '%s')`
- Success response: opcode `27`, format `dbs`, success byte `1`, new guild name.
- The matching F5 image SHA-256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3` was independently decoded with dumpbin. `41AA51` constructs a local CDB, `41AA6E` executes the unique update, `41AA80`/`41AAA1` reset it, `41AA96` and `41AABB` issue the propagation and history statements, `41AAD8`/`41AAF7` send the response, and `41AB09` destroys the same local object. The rebuilt Data73 now gives this command a local CDB.
- Pending `Invoke-TeleportAckTests.ps1 -VerifyGuildRenamePersistence` checks duplicate failure, success and full seeded Guild/PK rows and history. F5 v1 returned failure for an absent GID, contradicting the earlier inference that absence of a row-count call implied success; the SQL return/diagnostic was not captured. The revised fixture checks the corresponding bulletin/history side effects before claiming them. Preserve the failed v1 trace.
- Response opcode evidence: original writes `D2S_GUILD_SAMENAMECHECK | 0x10` at `0x41aad8` and `0x41aaf7`.

## Remaining Verification

- [ ] Golden-trace duplicate-name failure responses for player and guild rename.
- [ ] Golden-trace successful player rename SQL order against populated MLM, PKBulletin, Friend, and Mail rows.
- [ ] Golden-trace successful guild rename SQL order against PKBulletin rows.

Direct Data72 duplicate and success propagation now pass against Original, Debug and Release with disposable SQL; see [proof](../reverse/player-rename-sql/README.md). This does not establish SQL statement execution order or guild rename parity.

Direct Data73 duplicate/missing rejection and successful propagation pass Original/Debug/Release disposable SQL; [proof](../reverse/guild-rename-sql/README.md).
