# Opcodes 57-65: Guild Castle And War

Source evidence:

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`
- Case `57`: direct handler `CSocket_LoadGuildCastle` at `0x418430`
- Case `58`: direct handler `CSocket::WarInit` at `0x4185d0`
- Case `59`: `ReadPacket("sd")`, handler `CSocket::GuildSetExp` at `0x417f50`
- Case `60`: `ReadPacket("dd")`, handler `GuildAllianceSetDate` at `0x4183a0`
- Case `61`: `ReadPacket("ddd")`, handler `GuildWarInsert` at `0x418930`
- Case `62`: direct handler `GuildWarClear` at `0x4188d0`
- Case `63`: `ReadPacket("db")`, handler `GuildCastleSetTaxRate` at `0x418a50`
- Case `64`: `ReadPacket("dd")`, handler `GuildCastleSetGuild` at `0x4189c0`
- Case `65`: `ReadPacket("db")`, handler `GuildCastleSetGateLimit` at `0x418b30`

## Opcode 57: LoadGuildCastle

- No request body.
- SQL:
  - `SELECT * FROM GuildCastle`
- Response opcode is `17`.
- For each row, sends one packet:
  - `b`: row marker/count byte `1`
  - `d`: castle id
  - `d`: guild id
  - `d`: tax
  - `b`: tax rate
  - `b`: gate limit
  - if guild id is nonzero, appends `AppendGuildInfoPacket(guildId, 1, packet)` payload.
- After all rows, sends opcode `17` with `Write("b", 0)`.

## Opcode 58: WarInit

- No request body.
- SQL:
  - `SELECT * FROM GuildWar`
  - per row: `SELECT [Name] FROM Guild WHERE GID=%d`
  - per row: `SELECT [Name] FROM Player WHERE PID=%d`
- Response opcode is `18`.
- Body starts with one count byte, followed by repeated:
  - `d`: first GuildWar column
  - `d`: second GuildWar column
  - `d`: third GuildWar column / leader pid
  - `s`: guild name
  - `s`: leader name
- Original chunks at `150` rows, sends a final packet for the remaining count, and if the final count is nonzero sends opcode `18` with `Write("b", 0)`.
- Error logs:
  - `CSocket::WarInit() guild not find (gid:%d)`
  - `CSocket::WarInit() Leader not find (gid:%d)`

## Opcode 59: GuildSetExp

- Packet: `sd`
  - `s`: guild name
  - `d`: absolute exp
- SQL order:
  - `SELECT GID FROM Guild WHERE Name='%s'`
  - if found id is nonzero: `UPDATE Guild SET Exp=%d WHERE GID=%d`
- Log:
  - `LOG_DB(0, 32, 0, guildId, 0, exp, 0, 0, 0)`

## Opcodes 60-65

- Opcode `60`, packet `dd`:
  - SQL: `UPDATE GuildAlliance SET Date=%d WHERE GID1=%d`
  - Log: `LOG_DB(11, 36, allianceId, 0, 0, date, 0, 0, 0)`
- Opcode `61`, packet `ddd`:
  - SQL: `INSERT INTO GuildWar VALUES (%d,%d,%d)`
  - Log: `LOG_DB(12, 37, 0, 0, 0, guildId1, guildId2, guildId3, 0)`
- Opcode `62`, no body:
  - SQL: `DELETE FROM GuildWar`
- Opcode `63`, packet `db`:
  - SQL: `UPDATE GuildCastle SET TaxRate=%d WHERE CID=%d`
- Opcode `64`, packet `dd`:
  - SQL: `UPDATE GuildCastle SET GID=%d WHERE CID=%d`
  - Log: `LOG_DB(12, 38, 0, 0, 0, castleId, guildId, 0, 0)`
- Opcode `65`, packet `db`:
  - SQL: `UPDATE GuildCastle SET GateLimit=%d WHERE CID=%d`

## Ownership

- Dispatch and response packet construction remain in `DBSocket.cpp`.
- Castle/war mutation SQL lives in `GuildService`.
- `LOG_DB` calls remain in `CSocket`, matching the existing socket-side logging pattern.
- The rebuild snapshots outer `GuildCastle` and `GuildWar` rows before nested lookups because the current `CDB` wrapper owns one active statement; this preserves original multi-`CDB` behavior without invalidating the outer result.

## Remaining Verification

- [ ] Golden-trace opcode `57` row packet bytes, especially `AppendGuildInfoPacket` payload placement.
- [ ] Golden-trace opcode `58` chunk boundary at `150` rows and final zero-count marker.
- [ ] Confirm whether original `GuildSetExp` `ExecuteNoData` decompiler label is a type artifact; current rebuild uses row-returning execution so `Fetch()` is possible.
- [ ] Golden-trace opcode `63` and `65` byte argument widening.
