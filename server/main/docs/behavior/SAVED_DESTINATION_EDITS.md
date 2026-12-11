# Saved destination metadata edits

## Client dispatch

The MainSvrT PDB enum identifies `C2S_SETMYTELPT` as decoded client opcode `90`. `CPlayer::Process` subtracts 11 at `0x452EEE` before indexing the jump table at `0x452F0A`. Index 79 at `0x456688` selects the destination case at `0x455752`. The case requires `(playerBits & 9) == 8`, reads the one-byte mode at `0x45577C`, and calls `CPlayer::SetMyTelPt` at `0x45579D`. This path checks entered state and locale name validity directly.

The hash-verified Clean Repack executable has identical bytes to the active IDB in the dispatch instructions at `0x452EEE–0x452F10`, jump table entry at `0x456688–0x45668B`, case at `0x455752–0x4557A9`, `SetMyTelPt` at `0x46C2F0–0x46C901`, and `IsValidName` at `0x4979C0–0x497B7F`. These comparisons used the PE section mappings without running the original.

| Mode | Client payload | Main-to-DataSvrT payload on opcode `71` |
| --- | --- | --- |
| `1` | `bs` — mode, current name | `dbs` — persistent character ID, mode, current name |
| `2` | `bss` — mode, current name, new name | `dbss` — persistent character ID, mode, current name, new name |

`b` is an unsigned byte, `d` is a little-endian four-byte field, and `s` is NUL-terminated. Main takes the persistent character ID from the entered player and uses that player's saved destination tree under the character lock. [Saved destination lookup](SAVED_DESTINATIONS.md)

## Name rules and client replies

The current name scan at `0x46C312` and the new name scan at `0x46C60E` use `ScanPacket` with a 21-byte limit. The terminator must occur within that window, so a name contains at most 20 data bytes. `IsValidName` at `0x4979C0` rejects empty names. In countries 0, 1, and 2 it accepts alphanumeric bytes through the C runtime `isalnum` call and applies these multibyte checks when that call rejects a byte.

| Country | Accepted multibyte pairs |
| --- | --- |
| `0` | Lead `0xB0`–`0xC8`, trail `0xA1`–`0xFE`. |
| `1` | Lead `0xB0`–`0xF7`, trail `0xA1`–`0xFE`. Lead `0xD7` requires trail `0xA1`–`0xF9`. |
| `2` | Single-byte alphanumeric validation only. |

Other country values reject the name. An invalid current name or new name sends `S2C_MESSAGEV`, opcode `68`, with two one-byte values `{80, 0}` at `0x46C33C` or `0x46C635`. A rename to an existing destination sends the same opcode with `{80, 2}` at `0x46C6B2`. Opcode `68` is also used by the shutdown countdown with different leading values.

## Delete and rename effects

Mode `1` erases the named key. The tree helper at `0x472690` returns the number erased. Main submits opcode `71` at `0x46C5EE` when the erase count is nonzero. A valid missing name is quiet. DataSvrT deletes the `Teleport` row where `PID` and `LocName` match.

Mode `2` checks the new name for a duplicate before checking the current name. If the new name is free and the current name exists, Main inserts the same position under the new key at `0x46C76B`, erases the old key at `0x46C79D`, and submits opcode `71` at `0x46C7C2`. A valid missing current name is quiet after the duplicate check. DataSvrT updates `LocName` for the matching `PID` and old `LocName`. Both success paths are quiet on the client and the DB connection. [DataSvrT handler contract](../../../DataSvrT/docs/behavior/OPCODES_70_71_TELEPORT.md) · [Rebuilt handler](../../../DataSvrT/src/DBSvrT/net/DBSocket.cpp#L3179)

The rebuild retains the cached entry if the socket cannot queue the DB write. A queued edit updates the entered character's cache immediately and expects no acknowledgment. The cache behavior on an original DB queue failure remains unverified.

## Rebuilt verification

Both Win32 harnesses check the entered-state gate, invalid and duplicate name replies, exact opcode `71` bytes, and silence after successful and missing-name edits. The stream checks also verify that commands using the old names stay quiet after the local cache changes.

The disposable SQL trace passed with the rebuilt Debug and Release DataSvrT and AuthSvrT fixtures, with Auth failover and kick enabled. PID 4321 lost `FixtureZ` and retained the coordinates of `FixtureA` under `FixtureRenamed`. PID 5432 had both original names and retained both rows with their original coordinates. The runner waits for the SQL effects, restores the two owned fixture rows, and checks the complete catalog against the seed. DataSvrT dispatches opcodes `70` and `71` as independent jobs, so an immediate lookup on the same connection can race the mutation. [Fixture procedure](../../tests/unit/README.md#live-datasvrt-fixture) · [DataSvrT dispatch](../../../DataSvrT/src/DBSvrT/net/DBSocket.cpp#L3530)

## Creation prerequisites and acknowledgment

Mode `0` submits DataSvrT opcode `71` with `dbsbddd` at `0x46C578`. It takes the persistent PID from player offset `0x1C4`, the map byte from `0x13C`, and the pixel coordinates from `0x14C`, `0x150`, and `0x154`. The name validation is shared with modes 1 and 2.

| Original check or action | Observed result |
| --- | --- |
| Tile check at `0x46C395` and signed position checks through `0x46C3E4` | A blocked tile or a position strictly inside the excluded coordinate rectangle sends opcode 68 with `{80, 1}`. The tile check calls the map method at `0x438130` and the cell method at `0x4381C0`. The signed branches accept positions on the rectangle boundaries. |
| Exact cached name at `0x46C469` | A duplicate sends opcode 68 with `{80, 2}`. |
| Inventory operations at `0x46C485` and `0x46C49D` | Definition 509 takes priority over 510. `FindItem` at `0x45D1E0` chooses the first eligible signed IID for the selected definition. With neither available, the request is quiet. |
| Cache registration at `0x46C510` | Main stores the name and position before submitting opcode 71. |

The ordinary stacked-item path at `0x42D6E0` sends client opcode 9 with reason 9 before writing inventory persistence. It uses Data opcode 8 when the remaining quantity is positive and opcode 3 on the last unit. The rebuilt path supports loaded General stacks. It queues the inventory and destination frames together in original DB stream order, then publishes the inventory notice. A rejected local queue leaves the item and the cache unchanged. The Data operations use separate jobs, and cross-socket timing and DB-loss effects remain open. [Inventory quantity writes](INVENTORY_QUANTITY_WRITES.md)

The hash-verified Clean Repack DB reference `DBServer - 2.exe` passes opcode `23` at `0x41A80C` to the packet writer at `0x41A812`. The `dbbs` payload carries PID, mode zero, SQL success byte, and name. The original Main dispatcher matches the active IDB in this range. Opcode `22` reads a list using the activation ID at `0x40D65E`. Opcode `23` finds the registered player by persistent ID at `0x40D6DD` and invokes `OnSetMyTelPt` at `0x40D72F`.

`OnSetMyTelPt` accepts mode zero at `0x46C969` and reads the `bs` status and name at `0x46C980`. A nonzero status sends client opcode `32` with `bs` mode and name at `0x46C9A3`. A zero status sends opcode `68` with `{80, 3}` at `0x46C9BC`, then calls `LOG_ERR` at `0x46C9D7`. The callback routes by loaded PID and has no cache rollback. DataSvrT commit `3dbfebb` corrected the rebuilt insert acknowledgment to opcode `23` and verified insert success, duplicate rejection, and unchanged opcode `22` list framing in both Win32 builds with disposable SQL. [DataSvrT opcode evidence](../../../DataSvrT/docs/reverse/D2S_PROTOCOL_ENUM.md) · [DataSvrT fixture](../../../DataSvrT/tests/integration/Invoke-TeleportAckTests.ps1)

The Clean Repack Main executable matches the IDB at `0x40D6DD–0x40D74B`, `0x46C960–0x46C9E4`, `0x438130–0x4381B1`, `0x4381C0–0x438217`, `0x438220–0x438245`, `0x45D1E0–0x45D262`, `0x45DA90–0x45DB3A`, and `0x42D6E0–0x42D856`. The Clean Repack Data executable constructs a local CDB at `0x41A771` and inserts the destination at `0x41A7E5`. DataSvrT commit `123b6aa` restores the per-operation statement.

Both rebuilt Win32 harnesses exercised the Main opcode `23` receiver through the attached DB transport. They checked delivery before and after world entry, silence for an unregistered PID and unsupported mode, malformed names, both exact client outcomes, and delivery of a separate pending opcode `22` list. The unit runner checks the exact error message in `Log\*.err.log`. The rebuilt decoder accepts a single nonempty NUL-terminated name with up to 20 data bytes, matching the supported request bounds. Malformed original DB input, the Main creation trigger, and matching-original runtime behavior remain open.

The Main peer's typed create write serializes the persistent owner, validated name, map byte, and full coordinate words. Both Win32 harnesses matched the exact opcode `71` write against a synthetic peer. With both rebuilt DataSvrT configurations, a trusted fixture sent a fresh destination and a duplicate with different coordinates through the same writer. The connected client received the success and failure frames. SQL kept the first coordinates and another owner's same-name row. [Live fixture procedure](../../tests/unit/README.md#live-datasvrt-fixture)

The normal client path applies the name and positional checks, consumes one supported item, and caches the destination before the asynchronous save acknowledgment. The original list handler inserts names into the existing tree at `0x46C208`. It sends the names from the DB response in their received order. A zero-row response skips the original handler at `0x40D6A7`. The rebuilt callback also keeps the local entry when the initial list arrives late or the create acknowledgment reports failure. The confirmed Main PE matches the IDB at `0x40D65E–0x40D6DC`, `0x46C100–0x46C285`, and `0x471D20–0x471EC8`. [Surface tile attributes](WORLD_TILE_ATTRIBUTES.md)

Both Win32 component suites exercised the normal creation request on a generated unblocked tile. They verified the primary item takes precedence over a lower-IID fallback, the last unit uses the versioned delete frame, a missing item stays quiet, and the local duplicate is rejected before and after the delayed list. All four rebuilt sibling pairings verified that creating a destination at the entered position consumes exactly one owned item, returns the DB acknowledgment, and preserves another owner's same-name destination. The excluded rectangle's boundaries have static evidence. Matching-original runtime comparison remains open.

## Saved-position travel

Mode 3 enters `0x46C7CA–0x46C8EC` after the same name gate. It checks the current state's `0x100` bit and the restricted current coordinate rectangle, then searches the exact cached name. A supported request takes one unit of definition 511 before considering 512. Inventory selection and the reason-9 quantity update use the same paths as destination creation. The debit precedes destination cell validation. The source tile's creation mask does not participate.

`CPlayer::Teleport` offers the requested position on opcode 70 at `0x45CD44`. Its `bdddb` payload is the map byte, X, Y, offered Z, and zero. Opcode 22 follows with the destination map state and zero at `0x45CD6B`. `CMapObject::GetState` reads the per-map value at `0x493ECA`. The initial value is zero at `0x493F40`. `CSMap::IsOnTile` with mask zero requires a registered cell at `0x45CDE1` and `0x45CE07`. The offer stages the map and horizontal position and leaves the player in the old scene.

Client opcode 18 reads acceptance and Z at `0x453639`. A zero response preserves the staged offer. A nonzero response removes the old tile resident at `0x45CEAB`, sends opcode 55 to old-sight players at `0x45CF12`, and installs the same runtime ID at the staged map and X/Y with the response's Z at `0x45CF8A–0x45CFD1`. At `0x45D0AE`, the normal sight traversal sends the nearby players and actors to the mover. Logout or restart saves the committed position through the existing property writer.

The confirmed PE matches the active IDB in mode 3 at `0x46C7CA–0x46C8EC`, the offer and cell checks at `0x45CC90–0x45CE43`, the client acknowledgment route at `0x453639–0x453684`, relocation at `0x45CE50–0x45D0C8`, and map-state initialization and getter at `0x493E80–0x493F57`.

The rebuild stages one offer per entered socket, replaces it on another valid offer, and releases it at character retirement. Successful relocation retains the valid target, matching the original repeated-ACK behavior verified by the quest teleport profiles. The current placement remains active while the offer is pending, including for ordinary movement. The acknowledgment uses the then-current tile for old-sight removal. The original stores pending coordinates directly. Uncorrelated positive acknowledgments remain outside the supported lane and stay quiet in the rebuild; repeated acceptance after a valid offer re-runs removal and reciprocal placement with the newly supplied Z. [Retained target evidence and acceptance](QUEST_TELEPORT.md) Supported travel uses loaded General stacks and zero-state ordinary maps. Additional state, other item classes, and matching-original runtime comparison remain open.

Both Win32 component suites verified priority and fallback debits, the exact offers, an unavailable destination after debit, zero acknowledgment followed by acceptance, reciprocal removal and creation with the same ID, and the exact save frame. All four rebuilt Auth/Data pairings verified the real ticket debit, committed alias map and coordinates, and the two owned and sentinel destination rows. The same harnesses also passed the default movement lane through rebuilt Release DataSvrT.
