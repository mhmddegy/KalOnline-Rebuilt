# Opcodes 36-39: Event And Guild Checks

Source evidence:

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`
- Case `36`: `0x4119a7`, `ReadPacket("db")`, handler `CSocket::SaveRevivalPt` at `0x417480`
- Case `37`: `0x4119e5`, `ReadPacket("db")`, handler `CSocket::EventSave` at `0x4174f0`
- Case `38`: `0x411a2a`, `ReadPacket("db")`, handler `CSocket_CheckEventPlayerName` at `0x417620`
- Case `39`: `0x411a6f`, `ReadPacket("db")`, handler `CSocket_GuildCreateSecedeCheck` at `0x417700`

## Opcode 36: SaveRevivalPt

- Packet: `db`
  - `d`: `PID`
  - `b`: `RevivalId`
- SQL:
  - `UPDATE Player SET [RevivalId] = %d WHERE [PID] = %d`
- Ownership: dispatch in `DBSocket.cpp`, SQL in `PlayerService::SaveRevivalPoint`.
- Guarded Debug and Release disposable SQL acceptance passed: `Invoke-TeleportAckTests.ps1 -VerifyRevivalPointPersistence` sends values 4, 10, and 0 for one seeded player and observes each update through a fixture-only trigger. It also checks another player, other Player columns, and absence of a reply. Opcodes in this range dispatch independent commands, so a later reply is not a completion fence. [Proof](../reverse/revival36-sql/README.md). This covers rebuilt Data persistence; Main selection has separate parity evidence.

## Opcode 37: EventSave

- Packet prefix: `db`
  - `d`: `PID`
  - `b`: event row count
- Tail: repeated `bd`
  - `b`: event type
  - `d`: `nF1` value
- SQL:
  - `SELECT COUNT(*) FROM Event WHERE PID=%d AND Type=%d`
  - if existing: `UPDATE Event SET nF1=%d WHERE PID=%d AND Type=%d`
  - else: `INSERT INTO Event VALUES (%d,%d,%d)`

## Opcode 38: CheckEventPlayerName

- Packet prefix: `db`
  - `d`: request id
  - `b`: event code
- For event code `3`, tail reads `s` player name.
- SQL:
  - `SELECT [UID] FROM Player WHERE [Name] = '%s'`
- Response:
  - opcode `8` (`D2S_EVENT`)
  - format `dbbbd`
  - success status `9`, missing-player status `6`
- F5 SHA256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`: dumpbin confirms local CDB construction `417667`, literal-name SQL `417693`, fetch `4176A2`, response `4176CF`, destruction `4176E1`. On missing/error the original loads its output UID from an uninitialized local at `4176B2`; its failure UID bytes are not a stable parity contract.
- The rebuild uses a command-local CDB and parameterizes the name. Quoted and SQL-shaped names intentionally differ from the original raw interpolation; missing/error replies retain the rebuild's initialized UID zero. Pending `Invoke-TeleportAckTests.ps1 -VerifySponsorLookup` records raw responses and checks ordinary, quoted, SQL-shaped and missing inputs plus unchanged Player rows. Runtime acceptance remains pending.

## Opcode 39: GuildCreateSecedeCheck

- Packet prefix: `db`
  - `d`: requester/player id
  - `b`: candidate count
- Tail: repeated `d` candidate player id
- SQL:
  - `SELECT Date FROM GuildMember WHERE GID=0 AND PID=%d`
  - if cooldown is expired or `System` flag bit `0x100` is set: `DELETE FROM GuildMember WHERE PID=%d`
- Response:
  - opcode `9` (`D2S_GUILD_CREATE_SECEDECHECK`)
  - format `ddd`
  - blocked: requester, blocked candidate PID, secede date
  - clear: requester, `0`, `0`

## Remaining Verification

- [ ] Golden-trace response bytes for opcodes `38` and `39`.
- [ ] Confirm the original `CDB::Bind`/`ExecuteNoData` interaction for opcode `39` against a live trace.
- [ ] Confirm `System` flag bit `0x100` with original `DBConfig.txt` samples.

Data38 direct Original/Debug/Release disposable SQL controls and intentional safe-binding differences are recorded in [proof](../reverse/sponsor-lookup-sql/README.md).
