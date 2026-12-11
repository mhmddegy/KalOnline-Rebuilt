# Character property persistence

## MainSvrT disconnect path

`CSocket::OnClose` removes the socket and calls `Logout(0)` at `0x49471A`. Logout sends the Auth opcode 2 message at `0x495B99`, clears the UID at `0x495BA4`, and calls the one-shot player deletion at `0x495BEA`.

`CPlayer::_Create` sets the loaded registry bit at `0x458186–0x45818B`. `CPlayer::GameStart` sets the separate on-play bit after placement at `0x45844A–0x45844F`, before sending the world-entry acknowledgment. `CPlayer::OnDelete` tests that bit at `0x450E7F`. An entered character calls `SaveAllProperty(false)` at `0x4511C9`. A loaded-only character skips that save and later releases the loaded registry entry.

`CPlayer::SaveAllProperty` at `0x4586A0` writes DB opcode 2 at `0x458788` using the complete property record and a false level-changed flag. The ordinary save forwards current HP, MP, coordinates and rage directly. World entry uses the request's Z only when persisted Z is zero at `0x452F53–0x452F65`. Original regeneration and other state changes can modify those values once play has begun.

The save is followed by `EventSaveDB` and `SaveAllBuff` at `0x4511D6` and `0x4511DE`. The original event path skips an empty list at `0x4659A0`. The buff path at `0x40B980` only saves existing eligible buff nodes. The fixture has neither collection.

## DataSvrT receiver

The archived DataSvrT dispatcher takes opcode `2` at `0x410FED` and calls `CSocket::SaveAllProperty` at `0x410FF7`. The handler starts at `0x413CB0` and reads the payload at `0x413D2F` with format `dbbwIbbbbbbwwwwbbddddb`. [Archived dispatcher](../../../DataSvrT/docs/reverse/function-410f10-disasm.json) · [Archived handler](../../../DataSvrT/docs/reverse/function-413cb0-saveallproperty-decompile.txt)

The payload is 49 bytes. The DB frame adds a two-byte length and one-byte opcode, for a total length of 52 bytes. Multibyte values are little-endian. Offsets below start immediately after the opcode.

| Payload offset | Width in bytes | Field |
| --- | --- | --- |
| 0 | 4 | Character ID (`PID`) |
| 4 | 1 | Level |
| 5 | 1 | Specialty |
| 6 | 2 | Contribution (`Contribute`) |
| 8 | 8 | Experience (`Exp`, signed) |
| 16 | 1 | Guild role (`GRole`) |
| 17 | 1 | Strength |
| 18 | 1 | Health |
| 19 | 1 | Intelligence |
| 20 | 1 | Wisdom |
| 21 | 1 | Dexterity |
| 22 | 2 | Current HP |
| 24 | 2 | Current MP |
| 26 | 2 | Property points (`PUPoint`) |
| 28 | 2 | Skill points (`SUPoint`) |
| 30 | 1 | `Killed` |
| 31 | 1 | Map |
| 32 | 4 | X (signed) |
| 36 | 4 | Y (signed) |
| 40 | 4 | Z (signed) |
| 44 | 4 | Rage (signed) |
| 48 | 1 | Level changed flag |

The original handler updates the 20 `Player` columns from `Level` through `Rage` at `0x413DCC`, using `WHERE [PID] = ...`. When the update succeeds and the level changed flag is nonzero, it updates `MLM.[Level]` where `[RPID]` matches and `[Relation] <> 0` at `0x413DEE`. It then writes DB log records for level, property points, and skill points with property IDs 26, 23, and 24 at `0x413E0D`, `0x413E2C`, and `0x413E4B`. The original handler returns without a reply. [Archived handler](../../../DataSvrT/docs/reverse/function-413cb0-saveallproperty-decompile.txt)

The rebuilt sibling parses the same fields, logs `CSocket::SaveAllProperty() packet read failed` if decoding fails, and calls `PlayerService::SaveAllProperty` for the two updates. It likewise sends no acknowledgment. The inspected sibling dispatch has no position-only `Player` update. Opcode `16` handles the five base stats, property points, skill points, and contribution. Opcode `36` writes `Player.RevivalId`. Opcode `71` changes saved destinations in `Teleport`. [Sibling DB dispatch and decoder](../../../DataSvrT/src/DBSvrT/net/DBSocket.cpp) · [Sibling SQL service](../../../DataSvrT/src/DBSvrT/services/PlayerService.cpp)

## Load ordering in the rebuilt sibling

DataSvrT puts opcodes below `0x1F` on synchronized queues selected by the first payload byte. Both save opcode `2` and load opcode `1` begin with the little-endian `PID`, so a same-PID load sent after a save on the same connection runs after it. A test can wait for that load result before checking the disposable SQL catalog. A fixture-local update audit can distinguish an unchanged-value write from no write. Peer shutdown opcode `32` goes through the command queue and closes the connection. [Sibling dispatch](../../../DataSvrT/src/DBSvrT/net/DBSocket.cpp) · [Sibling queue](../../../DataSvrT/src/DBSvrT/net/SyncPacket.cpp)

## Verification scope

The rebuild keeps all save fields from the accepted DB record. It queues Auth logout, queues the property save for entered characters, and releases ownership.

Both Win32 harnesses checked the complete 52-byte outbound frame, including nonzero high experience bits and entry Z of 7. The synthetic loaded-only disconnect leaves the DB silent. The live DataSvrT test kept Z at the seeded value, waited on a same-character reload, and observed one update for restart and one for disconnect in the disposable `PlayerSaveAudit` table. All seeded SQL values remained unchanged. [Restart and exit probes](CHARACTER_EXIT.md)

The verified path covers an ordinary session with stable properties and empty event and buff collections. Both Win32 component harnesses also kept a client connected through the production listener stop, read one Auth logout and one DB save, and observed each before its peer close frame. A second listener stop produced no duplicate packets. Whole-process timing and matching-original runtime comparison remain open.
