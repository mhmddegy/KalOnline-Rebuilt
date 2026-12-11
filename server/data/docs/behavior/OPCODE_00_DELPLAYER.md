# Opcode 00 - DelPlayer

Source:

- Dispatch case: `CSocket::Process(DBPACKET*)` at `0x410f6a`
- Handler: `CSocket::DelPlayer(int nPID, int nUID, int nId)` at `0x412820`

## Packet

Read format: `ddd`

| Argument | Original role |
| --- | --- |
| `nPID` | Player PID to delete |
| `nUID` | Account/user id expected to own the player |
| `nId` | Request id echoed in the answer packet |

## Behavior

1. Query `SELECT [UID], [GID] FROM Player WHERE [PID] = %d`.
2. Continue only when a row exists and returned `UID` equals packet `nUID`; otherwise answer with result `0`.
3. If player has a guild:
   - If `nPID == nGID`, treat the player as guild leader.
   - For leaders, reject with result `3` when the guild owns or allies with a `GuildCastle` row, or appears in `GuildWar`.
   - Otherwise dissolve the guild with secede date `time(NULL) + 259200`.
   - For non-leaders, secede the member with secede date `time(NULL) + 259200`.
   - Write outbound packet opcode `0x0c`, format `dd`, values `nPID, nGID`.
4. Soft-delete the player with `UPDATE Player SET [UID] = 0 WHERE [PID] = %d`.
5. Insert `PlayerDeleted` row and emit `LOG_DB(0,4,nPID,nUID,0,0,0,0,0)`.
6. Clean MLM relation data:
   - If `SELECT COUNT(*) FROM MLM WHERE [PID] = %d AND [Relation] = 2` is greater than zero, delete descendant relation rows and set result `2`.
   - Delete non-zero MLM relations and `MLMMsg` for the player.
7. Write answer packet opcode `0x03`, format `db`, values `nId, result`.

## Implemented Caveats

- Original uses local `CDB` instances and `Bind`; current scaffold uses the connected `CDB` wrapper with `Fetch()` / `GetInteger()` and `Reset()` between statements.
- Original `CSocket::Write(D2S_PROTOCOL, format, ...)` is represented by `WriteOriginalPacket()` for currently needed `b` and `d` formats.
- Exact original `LOG_DB` output routing remains pending.
