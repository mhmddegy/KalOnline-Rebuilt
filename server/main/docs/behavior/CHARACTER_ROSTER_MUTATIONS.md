# Character roster mutations

The MainSvrT IDB places deletion and restoration in the authenticated character selection state. Both cases test `(socketBits & 0x4E) == 2` before reading the request. The selected character PID is a 32-bit little-endian value. Main takes the account UID and correlation ID from the server-side socket.

## Delete

Client opcode `7` enters `CSocket::Process` at `0x49525B`, checks the socket state at `0x495264–0x49526A`, and scans `d` at `0x495285`. A zero PID exits without a request. The write at `0x4952BE` sends DB opcode `0` with format `ddd` in PID, UID, socket ID order.

Main receives DB opcode `3` at `0x40CFE0`. It reads `db` at `0x40CFF1`, finds the socket by the supplied correlation ID at `0x40CFFD`, and calls `CSocket::OnDelPlayer` at `0x40D016`.

| DB result | Original Main action |
| --- | --- |
| `0` or any unhandled value | Return without a client reply or a roster request. |
| `1` | Refresh the roster with DB opcode `33`, format `dd`, socket ID followed by UID at `0x495AEF`. This is the ordinary successful delete. |
| `2` | Queue the mentoring event to Auth as opcode `11`, format `bddbd`, values `5, 0, UID, 4, 0` at `0x495ACC`, then request the same roster refresh. |
| `3` | Send client opcode `67`, format `b`, value `103` at `0x495B06` for the guild dissolution refusal. |

DataSvrT owns the account check and soft-delete. The sibling contract describes the player UID check, the `Player` and `PlayerDeleted` changes, and the guild and mentoring cases. [DataSvrT delete contract](../../../DataSvrT/docs/behavior/OPCODE_00_DELPLAYER.md)

## Deleted roster

The sibling DataSvrT roster query sends the active list before the deleted list. DB opcode `29` carries `dbw` for socket ID, count, and row byte length, followed by up to five `dsbbb` rows in query order. Each row contains PID, a NUL-terminated name, level, class, and days remaining. The query selects deleted rows for the authenticated account.

Main dispatches DB opcode `29` at `0x40DABE`, reads the header at `0x40DADC`, finds the socket at `0x40DAEE`, and forwards client opcode `25` with `bm` at `0x40DB27`. The client payload contains the count byte and unchanged row bytes. A zero count still produces the client frame. The same path delivers the deleted list after ordinary login, restart, or successful deletion. [DataSvrT roster writer](../../../DataSvrT/src/DBSvrT/net/DBSocket.cpp#L2131)

## Restore

Client opcode `0` enters at `0x49540D`, checks the socket state at `0x495416–0x49541C`, and scans `d` at `0x495437`. The write at `0x495467` sends DB opcode `79` with format `ddd` in socket ID, UID, PID order.

Main dispatches DB opcode `30` at `0x40DB3F`, reads `db` for socket ID and result at `0x40DB56`, and finds the socket at `0x40DB68`. It sends client opcode `26`, format `b`, with the result at `0x40DB95`. For result `0`, it then queues client opcode `45`, format `b`, close reason `9` at `0x40DBB8`. That branch queues the close hint through the ordinary writer. Socket teardown and Auth logout occur through the existing disconnect path. The restore reply branch has no roster refresh.

| DB result | DataSvrT restore meaning |
| --- | --- |
| `0` | Restore completion reported by DataSvrT. |
| `1` | The account already has at least five active characters. |
| `2` | The deleted player lookup found no row. |
| `3` | The active player count query failed. |

The rebuilt sibling trusts the owner returned by its deleted-player lookup. Main requires the PID to be present in the authenticated account's validated deleted roster before forwarding a restore. It clears that list when refreshing and defers a restore received between the new active and deleted rosters. Main returns result 2 locally for a character absent from the authoritative deleted list. The sibling's own ownership check and transactional treatment of the two SQL writes remain open. [DataSvrT restore contract](../../../DataSvrT/docs/behavior/OPCODES_74_80_FINAL_TAIL.md#opcode-79-restoredeletedplayer) · [DataSvrT restore implementation](../../../DataSvrT/src/DBSvrT/net/DBSocket.cpp#L3298)

## Verification status

Both Win32 synthetic fixtures checked the exact delete and restore requests, guild refusal message, mentoring event bytes, local rejection of an active character restore, and result order on successful restore. The delayed-roster case checked that Main sends no request or result until the current deleted roster arrives, then forwards one restore. Auth remained quiet until the client closed the transport.

Both Win32 harnesses also deleted and restored a separate guildless character through rebuilt DataSvrT. The client received both refreshed rosters after deletion, and the disposable SQL audit recorded UID transitions from the fixture owner to zero and back. The final catalog matched the seeded state. Full-service Auth processing of the mentoring event, guild-side SQL behavior, and matching-original runtime comparison remain open.
