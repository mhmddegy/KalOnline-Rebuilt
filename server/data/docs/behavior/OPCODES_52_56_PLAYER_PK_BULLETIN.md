# Opcodes 52-56: Player Copy And PK Bulletin

Source evidence:

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`
- Case `52`: `0x412159`, `ReadPacket("dbdss")`, handler `CSocket_CheckNewPlayer` at `0x4193b0`
- Case `53`: `0x4121c1`, `ReadPacket("dddss")`, handler `CSocket_LoadPlayerByName` at `0x419510`
- Case `54`: `0x41221b`, `ReadPacket("dd")`, handler `CSocket_CreatePlayer` at `0x419d90`
- Case `55`: `0x41226e`, `ReadPacket("sss")`, handler `InsertPKBulletin` at `0x41a280`
- Case `56`: direct handler `CSocket_LoadPKBulletin` at `0x41a2f0`
- Insert-unique helper: `CDB::ExecuteInsertUnique` at `0x402960`

## Opcode 52: CheckNewPlayer

- Packet: `dbdss`
  - `d`: request id
  - `b`: result context byte
  - `d`: account id / UID
  - `s`: class text, echoed on success
  - `s`: requested name
- SQL order:
  - `SELECT COUNT(*) FROM Player WHERE [UID] = %d`
  - `SELECT COUNT(*) FROM Player WHERE [Name] = '%s'`
- Responses use `D2S_END` (`128`) with `dbbss`.
  - UID count `> 2`: result `3`, context byte, two empty strings.
  - name count `> 0`: result `4`, context byte, two empty strings.
  - success: result `2`, context byte, echoed class text and name.

## Opcode 53: LoadPlayerByName

- Packet: `dddss`
  - `d`: request id
  - `d`: result context
  - `d`: account id / UID guard
  - `s`: player name to query
  - `s`: display name copied into the response payload
- Primary SQL:
  - `SELECT * FROM Player WHERE [Name] = '%s'`
  - success requires fetched column `1` to equal the account id argument.
- Response packet opcode is `14`.
  - Prefix is `ddb`: request id, result context, status.
  - Missing or UID mismatch: status `6`.
  - admin column equals `1`: status `7`.
  - success: status `1`, then player field block, items, skills, quests.
- Follow-up SQL on success:
  - `SELECT TOP %d * FROM Item WHERE [PID] = %d AND ( [Info] & %d) = 0`, arguments `72`, player id, `16`.
  - `SELECT TOP 64 [Index], [Level] FROM Skill WHERE [PID] = %d`
  - `SELECT * FROM Quest WHERE [PID] = %d`
- The opcode `53` item copy packet intentionally differs from opcode `1`: IDA writes a literal int `0` at `0x419a45`, then the bound item `[Index]` word at `0x419a5c`. The rebuild keeps that evidence-backed shape separate from the opcode `1` live-load item row.

## Opcode 54: CreatePlayer

- Dispatch reads `dd`, then handler reads the remaining body.
- Handler body starts with `ReadPacket("s")` for name.
- Duplicate-name SQL:
  - `SELECT COUNT(*) FROM Player WHERE [Name] = '%s'`
  - Duplicate response: `D2S_END | D2S_ANS_NEWPLAYER` (`130`) with `db`, result `4`.
- Player body format:
  - `bbbbwIbbbbbwwwwbbdddbbb`
- Insert SQL:
  - `INSERT INTO Player ( [UID], [Admin], [Name], [Class], [Specialty], [Level], [Contribute], [Exp], [Strength], [Health], [Intelligence], [Wisdom], [Dexterity], [CurHP], [CurMP], [PUPoint], [SUPoint], [Killed], [Map], [X], [Y], [Z], [Face], [Hair], [RevivalId]) VALUES ( %d, %d, '%s', %d, %d, %d, %d, %I64d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d)`
- `ExecuteInsertUnique` original semantics from `0x402960`:
  - `0`: SQL success.
  - `1`: SQLSTATE `23000`.
  - `-1`: other SQL error.
- After a successful insert:
  - `SELECT [PID] FROM Player WHERE [Name] = '%s'`
  - item count byte, then repeated `ReadPacket("dwbddbbbbbbbbbbb")`
  - skill count byte, then repeated `ReadPacket("bb")`
  - quest count byte, then repeated `ReadPacket("wbb")`
- Insert SQL for child rows:
  - `INSERT INTO Item VALUES ( %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d)`
  - `INSERT INTO Skill VALUES ( %d, %d, %d)`
  - `INSERT INTO Quest VALUES ( %d, %d, %d, %d)`
- The rebuilt quest child insert uses the same four original values with an explicit `[PID], [Quest], [Flag], [Clear]` column list for the observed Clean Repack `Quest` table, whose trailing defaulted columns otherwise reject original four-value `VALUES` inserts.
- Final success response: `D2S_END | D2S_ANS_NEWPLAYER` (`130`) with `db`, result `1`.

## Opcodes 55-56: PK Bulletin

- Opcode `55` packet: `sss`
- Insert SQL:
  - `INSERT INTO PKBulletin VALUES ( '%s', '%s', '%s')`
- Opcode `56` response opcode: `16`.
- Load SQL:
  - `SELECT TOP %d [NameGuild], [NameCatch], [NameAssassin] FROM PKBulletin ORDER BY [Index] DESC`, argument `20`.
- IDA at `0x41a2f0` constructs a stack-local `CDB`, binds `NameGuild`, `NameCatch`, and `NameAssassin` as three `17`-byte character result columns, and fetches from that local statement.
- The character binds use the original `CDB::Bind(char*, int)` shape from `0x41b260`: clear the first byte, bind as `SQL_C_CHAR`, pass the requested size, and provide the statement indicator pointer.
- The original allocates a `CIOBuffer`, writes opcode byte `16` at header offset `2`, reserves one in-place count byte, appends rows through `PutString`, writes the WORD packet size, stores that same size into the buffer size field, and queues the buffer only when count is nonzero.
- Response body starts with one count byte. Each row appends `NameGuild`, `NameCatch`, and `NameAssassin` as original zero-terminated strings.
- Original sends only when the count byte is nonzero.

## Ownership

- Dispatch and packet parsing remain in `DBSocket.cpp`.
- Packet body reconstruction stays socket-owned because opcodes `53`, `54`, and `56` interleave SQL fetches with original packet byte layout.
- Opcode `56` uses a local `CDB` instead of the socket shared statement, matching `0x41a2f0` and preventing active cursor interference during first-session command bursts.
- Opcode `56` now also uses the direct original `CIOBuffer` write shape instead of the generic packet builder.
- `CDB::ExecuteInsertUnique` now follows the original helper contract because multiple reconstructed paths depend on its `0/1/-1` return values.

## Remaining Verification

- [ ] Golden-trace opcode `52` empty-string response bytes for duplicate/limit failures.
- [ ] Golden-trace opcode `53` `SELECT * FROM Player` column mapping against the production DBSvrT schema.
- [ ] Golden-trace opcode `54` copied item/skill/quest payloads and `CSocket::s_nIID` side effect.
- [ ] Golden-trace opcode `56` no-row buffer release/no-send behavior.
