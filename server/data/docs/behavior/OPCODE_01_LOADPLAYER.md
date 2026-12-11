# Opcode 01 - LoadPlayer

Source:

- Dispatch case: `CSocket::Process(DBPACKET*)` at `0x410fa3`
- Handler: `CSocket::LoadPlayer` at `0x412b80`
- Guild append helper: `AppendGuildInfoPacket` at `0x418BA0`

## Packet

Read format: `ddddb`

IDA's current function symbol reports four integer arguments, but the call site pushes five values after `ReadPacket("ddddb")`.

| Argument | Original role |
| --- | --- |
| `nPID` | Player PID to load |
| `nLoadGID` | Guild id requested for guild payload append |
| `nUID` | Account/user id expected to own the player |
| `nId` | Request id echoed in the response |
| byte | Guild/alliance detail flag passed to `AppendGuildInfoPacket` |

## Response

Original response opcode: `4`

The handler reserves the first payload fields for `WritePacket(packet + 3, "db", nId, result)`, then appends the player payload after those five bytes.

Implemented sections:

- `SELECT * FROM Player WHERE [PID] = %d`
- Player result fields are consumed in original bind/write order: UID, skipped PID, Admin, Name, Class, Specialty, Level, Contribute, Exp, GID, then remaining stat/location fields. The rebuild must not fetch GID before Name/Class/Specialty because the original uses bound columns while the compatibility `SQLGetData` path can be order-sensitive.
- `SELECT TOP 84 [Index], [Level] FROM Skill WHERE [PID] = %d`
- `SELECT TOP 72 * FROM Item WHERE [PID] = %d AND ( [Info] & 16) = 0`
- `SELECT TOP 100 * FROM Item WHERE [PID] = %d AND ( [Info] & 16) <> 0`
- Item rows preserve the original `SELECT *` bound-column packet order. IDA binds column 2 `[IID]` into `v35` and column 3 `[Index]` into `v12` at `0x4131b6`/`0x4131c5`, then writes `[Index]` first as a word at `0x4132f9` and `[IID]` second as an int at `0x413315`. Storage item rows repeat the same order at `0x413629`/`0x413645`. The rebuild reads ODBC columns in ascending order before writing this packet order, because its compatibility `SQLGetData` path is order-sensitive while the original used bound columns.
- `SELECT * FROM Quest WHERE [PID] = %d`
- `SELECT [Relation], [Name], [RPID], [RUID], [Class], [Level] FROM MLM WHERE [PID] = %d ORDER BY [Relation]`
- `SELECT [Type],[Remain] FROM BuffRemain WHERE [PID] = %d`
- Guild payload append from `AppendGuildInfoPacket`:
  - `SELECT * FROM Guild WHERE GID=%d`
  - `SELECT a.[PID],b.[Name],b.[Contribute],a.[Class],a.[ConnectTell],a.[Date] FROM GuildMember a, Player b WHERE a.GID=%d AND a.PID=b.PID`
  - Optional `SELECT * FROM GuildAlliance WHERE GID1=%d`
  - Optional `SELECT b.Name, a.Name FROM Player a, Guild b WHERE b.GID=%d AND a.PID=b.GID`

## Ownership Decision

`CSocket` owns this implementation for now because the original interleaves SQL reads with byte-exact packet writes into a `CIOBuffer`. `PlayerService` remains available for future pure query helpers, but moving this too early would hide the original packet order and make parity harder to audit.

## Remaining Verification

- Confirm Player and Item `SELECT *` column order against the live schema/golden traces.
- `CDBConfig::s_nEvent` and `CDBConfig::s_nSystem & 4` behavior is now wired from `DBConfig.txt`; golden runtime traces are still needed.
- Compare generated opcode `4` response bytes against original runtime traces.
