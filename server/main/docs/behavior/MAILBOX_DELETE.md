# Owned mailbox deletion

The entered-player mailbox dispatch at `0x455864` checks `(playerBits & 9) == 8` and system mask `0x400`. Its mode-9 branch at `0x4558DF` sends decoded client opcode 92 to `CPlayer::MAILProcess`. At `0x4694DB`, the handler reads one little-endian mail ID and looks it up in the current character's mailbox cache under the mailbox lock.

The cached category checks at `0x46955B` and `0x469563` allow categories 0 and 4. The handler removes the cached record at `0x46957F`, sends DB opcode 30 with `dbdd` at `0x4695A8`, and immediately sends client opcode 68 with `bbd` at `0x4695C9`. The DB fields are mail ID, mode 6, persistent character ID, and the same mail ID. The client fields are 85, 2, and the mail ID. A cache miss or a different category skips these effects.

The hash-verified Clean Repack Main executable matches the IDB in the client case at `0x455864–0x455945`, the delete and following dispatch at `0x4694C0–0x469696`, and the cache erase helper at `0x471B80–0x471BEA`. Mode 9 in the original also reaches the mode-10 parser at `0x4695E2` after the first ID. The following parse has no second ID for an ordinary delete request. The rebuild handles the single-ID delete contract. Trailing actions and attachment claims remain open.

The hash-verified Clean Repack Data executable `DBServer - 2.exe` references `DELETE Mail WHERE [MID] = %d AND [RPID] = %d` at `0x416381`, with the string at `0x42D66C`. The rebuilt DataSvrT DB30 mode-6 receiver uses the same two predicates and sends no response to Main. [DataSvrT mail contract](../../../DataSvrT/docs/behavior/OPCODES_29_35_SOCIAL_SESSION.md)

## Rebuilt verification

Both Win32 loopback suites checked the exact DB request and client notice for categories 0 and 4. An uncached ID and a cached category-1 ID produced no delete. The deleted IDs produced neither another delete nor a read request.

Both Win32 Main harnesses passed through rebuilt Debug and Release DataSvrT and AuthSvrT. SQL audited the deletion of only the selected character's message. The audit captured the same body, read status, and one-hour expiration from the preceding read. The full catalog comparison verified the same-recipient and other-recipient sentinel rows. Matching-original runtime comparison remains open. [Fixture procedure](../../tests/unit/README.md#live-datasvrt-fixture)
