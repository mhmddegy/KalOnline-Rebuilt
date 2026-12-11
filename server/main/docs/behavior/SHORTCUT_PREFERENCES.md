# Persisted shortcut preferences

Main client opcode 89 reaches jump-table case 78 after subtracting 11 at `0x452EEE`. The case at `0x4556FD` requires `(playerBits & 9) == 8`, reads the mode at `0x455727`, and calls `CPlayer::Shortcut` at `0x455748`.

| Operation | Main to DataSvrT on opcode 67 | Client reply |
| --- | --- | --- |
| Mode 0 read | `bdd` with mode, persistent PID, live character ID | Opcode 103 with status 0 on a miss, or status 1 followed by 40 preference bytes |
| Nonzero mode write | `bdm` with original mode, persistent PID and exactly 40 preference bytes | Quiet |

The save branch at `0x46C0C4` uses a 40-byte binary scan. The scanner at `0x4974DF` accepts the first 40 bytes and leaves the cursor unchanged when the request ends earlier. The save handler checks that outcome and forwards the 40 bytes unchanged. The read mode uses the live character ID field at player offset `0x1C` and the persistent PID at `0x1C4`.

DataSvrT runs `SELECT [Keys] FROM Shortcut WHERE [PID] = %d` for a read and emits opcode 19 with a live ID, status, and optional bytes. The Main receiver at `0x40D5BE` resolves the live ID through the player registry at `0x450810`. The response at `0x40D61F` or `0x40D639` uses the requested character's client connection. A retired live ID produces no output. DataSvrT binds the 40 bytes for an owner-scoped update at `0x41A4DB` and falls back to a parameterized insert at `0x41A4F4`. The read query at `0x41A537` and the response at `0x41A566` or `0x41A581` use the same persistent PID and correlation fields. [DataSvrT shortcut handler](../../../DataSvrT/docs/behavior/OPCODES_66_69_MLM_SHORTCUT_GUILD_STANDARD.md)

The confirmed Clean Repack Main executable matches the active IDB at `0x452EEE–0x452F10`, `0x456684–0x456687`, `0x4556FD–0x455751`, `0x46C070–0x46C0FF`, `0x40D5BE–0x40D65D`, and `0x450810–0x45088F`. The comparison used the PE sections on disk.

The rebuilt listener assigns one live ID on successful world entry. It shares that ID with the saved-destination read and all shortcut reads in that activation. Restart and disconnect retire the ID along with the character. The original holds the live object ID from character load, and the shortcut request itself is gated on entry. The rebuilt decoder requires the exact DB reply width for each status. Runtime behavior for malformed original peer frames remains open.

Both Win32 component suites verified entered-state gating, repeated reads with the same ID, a retired ID after restart, truncated request and reply handling, and exact bytes for present and missing statuses. With both rebuilt AuthSvrT and DataSvrT configurations, Debug read and updated an existing row, and Release returned a miss and inserted a new row. The SQL audit compared all 40 saved bytes and the unchanged second character's row. Matching-original runtime verification remains pending.

DataSvrT commit `f1ec7e1` uses an operation-local ODBC statement, matching the original constructor at `0x41A480` and destructor at `0x41A593`. Both Main harnesses passed the live matrix again with those sibling builds, including the shortcut, mailbox, friend, saved-destination, and Auth failover checks.
