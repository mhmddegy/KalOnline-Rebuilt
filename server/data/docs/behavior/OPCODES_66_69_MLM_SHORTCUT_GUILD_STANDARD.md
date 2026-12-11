# Opcodes 66-69: MLM, Shortcut, Guild Standard

Source evidence:

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`
- Case `66`: `ReadPacket("db")`, handler `CSocket_ProcessMLM` at `0x415240`
- Case `67`: `ReadPacket("bd")`, handler `CSocket_ProcessShortcut` at `0x41a450`
- Case `68`: `ReadPacket("ddd")`, handler `CSocket_CheckGuildStandard` at `0x4191c0`
- Case `69`: `ReadPacket("ddd")`, handler `CSocket_UpdateGuildStandard` at `0x4192d0`

## Opcode 66: ProcessMLM

- Dispatch packet prefix: `db`
  - `d`: player id
  - `b`: mode
- Mode `0` body: `ddbsbb`
  - SQL: `INSERT INTO MLM VALUES ( %d, %d, '%s', %d, %d, %d, %d)`
- Mode `1` body: `d`
  - SQL: `DELETE FROM MLM WHERE [PID] = %d AND [Relation] = %d AND [RPID] = %d`
  - fixed relation argument: `4`
- Mode `2` body: none
  - SQL 1: `DELETE FROM MLM WHERE ( [PID] = %d AND [Relation] IN ( %d, %d, %d)) OR ( [Relation] = %d AND [RPID] = %d)`
  - SQL 2: `DELETE FROM MLM WHERE [PID] IN ( SELECT [RPID] FROM MLM WHERE [PID] = %d AND [Relation] = %d) AND [Relation] = %d`
- Mode `3` body: `d`
  - SQL 1: `UPDATE MLM SET [RPID] = [RPID] + %d WHERE [PID] = %d AND [Relation] = %d`
  - On no data: `INSERT INTO MLM VALUES ( %d, %d, '', %d, 0, 0, 0)`
- Mode `4` body: `s`
  - SQL 1: `UPDATE MLMMsg SET [Msg] = '%s' WHERE [PID] = %d`
  - On no data: `INSERT INTO MLMMsg VALUES ( %d, '%s')`
- Mode `5` body: `bd`
  - SQL: `SELECT [Msg] FROM MLMMsg WHERE [PID] = %d`
  - Response opcode `8` (`D2S_EVENT`), format `dbbbs`.

## Opcode 67: ProcessShortcut

- Dispatch packet prefix: `bd`
  - `b`: mode
  - `d`: player id
- Save mode (`mode != 0`) body: `m` length `40`
  - Original binds the 40-byte blob as parameter 1.
  - SQL 1: `UPDATE Shortcut SET [Keys] = ? WHERE [PID] = %d`
  - On `SQL_NO_DATA`: `INSERT INTO Shortcut VALUES ( %d, ?)`
- Load mode (`mode == 0`) body: `d` request id
  - SQL: `SELECT [Keys] FROM Shortcut WHERE [PID] = %d`
  - Success response opcode `19`, format `dbm`, length `40`
  - Miss response opcode `19`, format `db`

The hash-verified Clean Repack `DBServer - 2.exe` (SHA-256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`) constructs a stack `CDB` at `0x41A480` with a call to `0x4026C0`. The update call at `0x41A4DB` and the insert fallback at `0x41A4F4` receive that object at `[ebp-0x1C]`. The load path binds its result on the same object at `0x41A525`, and the destructor call at `0x41A593` passes that object to `0x4026F0`. The rebuilt handler likewise keeps a `CDB` for one invocation, so an adjacent packet on a different dispatch worker has a separate statement and parameter bindings.

## Opcodes 68-69: Guild Standard

- Opcode `68` packet: `ddd`
  - request id, guild id, standard high bits
  - SQL: `SELECT [Standard] FROM Guild WHERE ( [Standard] & 0xff00) = %d`
  - Response opcode `20`, prefix `dd`: request id and count, followed by one byte per fetched standard.
- Opcode `69` packet: `ddd`
  - request id, guild id, standard
  - SQL 1: `SELECT COUNT(*) FROM Guild WHERE [Standard] = %d`
  - If count is zero: `UPDATE Guild SET [Standard] = %d WHERE [GID] = %d`
  - Response opcode `20`, format `dbdd`: request id, success byte, guild id, standard.

## Database Wrapper Note

- `CDB::ExecuteNoData` now treats `SQL_NO_DATA` as `false`, matching original `0x402b20`.
- Shortcut save uses bound binary parameters so SQL text remains `?`-based like the original `CDB::BindParam` call.

## Remaining Verification

- [ ] Golden-trace MLM mode `3` and mode `4` `SQL_NO_DATA` insertion paths.
- [ ] Golden-trace shortcut binary parameter update/insert and load response bytes.
- [ ] Golden-trace guild-standard opcode `68` response count and byte list.
- [ ] Confirm whether opcode `67` response name should remain `ProcessShortcut` or map to a broader original D2S symbol family.
