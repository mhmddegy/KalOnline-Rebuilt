# Opcode 02 - SaveAllProperty

Source:

- Dispatch case: `CSocket::Process(DBPACKET*)` at `0x410fed`
- Handler: `CSocket::SaveAllProperty(char*)` at `0x413cb0`

## Packet

Opcode `2` does not call `ReadPacket` in the dispatch switch. The switch passes raw payload pointer `dbpacket + 3` directly to `SaveAllProperty`.

Handler read format:

`dbbwIbbbbbbwwwwbbddddb`

| Field | Meaning from SQL use |
| --- | --- |
| `d` | `PID` |
| `b` | `Level` |
| `b` | `Specialty` |
| `w` | `Contribute` |
| `I` | `Exp` / 64-bit integer |
| `b` | `GRole` |
| `b` | `Strength` |
| `b` | `Health` |
| `b` | `Intelligence` |
| `b` | `Wisdom` |
| `b` | `Dexterity` |
| `w` | `CurHP` |
| `w` | `CurMP` |
| `w` | `PUPoint` |
| `w` | `SUPoint` |
| `b` | `Killed` |
| `b` | `Map` |
| `d` | `X` |
| `d` | `Y` |
| `d` | `Z` |
| `d` | `Rage` |
| `b` | Level-change flag |

## SQL

Primary update:

```sql
UPDATE Player SET [Level] = %d, [Specialty] = %d, [Contribute] = %d, [Exp] = %I64d, [GRole] = %d, [Strength] = %d, [Health] = %d, [Intelligence] = %d, [Wisdom] = %d, [Dexterity] = %d, [CurHP] = %d, [CurMP] = %d, [PUPoint] = %d, [SUPoint] = %d, [Killed] = %d, [Map] = %d, [X] = %d, [Y] = %d, [Z] = %d, [Rage] = %d WHERE [PID] = %d
```

When the final flag is nonzero:

```sql
UPDATE MLM SET [Level] = %d WHERE [RPID] = %d AND [Relation] <> %d
```

Original logs when that flag is set:

- `LOG_DB(0, 18, PID, 0, 0, 26, Level, 0, 0)`
- `LOG_DB(0, 18, PID, 0, 0, 23, PUPoint, 0, 0)`
- `LOG_DB(0, 18, PID, 0, 0, 24, SUPoint, 0, 0)`

## Ownership Decision

`PlayerService` owns the SQL update because this opcode is pure player-state persistence after packet parsing. `CSocket` keeps the raw payload parsing and compatibility log emission because those are packet/protocol-facing concerns.

The original constructs a handler-local `CDB` at `0x413D3A`. The rebuild supplies a local cursor to `PlayerService` for this request. During Main's character restart, save opcode 2 and roster opcode 33 can run concurrently on the same DataSvrT socket. Sharing the socket statement caused an ODBC `24000` fetch failure in the roster. The rebuild now gives both handlers their own cursors.

Both Win32 DataSvrT builds passed the disposable MainSvrT restart and roster suite with two workers. Three runs checked the save and refreshed rosters, the final SQL state, and the absence of `24000` fetch errors.
