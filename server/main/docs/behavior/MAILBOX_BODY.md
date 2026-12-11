# Reading mailbox bodies

## Ownership and request

Entered clients with system mask `0x400` can send decoded mailbox opcode `92` with mode `6` and a little-endian mail ID. The dispatch at `0x455864` requires `(playerBits & 9) == 8` and accepts mode 6 at `0x4558C7`. `CPlayer::MAILProcess` reads the ID at `0x46905D` and looks it up in the player's mailbox cache. A missing ID is quiet. The cache is filled by list mode 3 and cleared when a new listing is requested.

Main submits DB opcode `30` with format `dbddbd` at `0x46910B`. The fields are mail ID, mode `4`, persistent character ID, mail ID again, cached category byte, and cached attachment ID. An ordinary message uses attachment ID zero.

DataSvrT selects the message by mail ID and recipient character ID. The mode-4 handler first marks an unread record as read. Categories 0, 1, and 4 also receive an expiration of the current Unix time plus 3,600 seconds. Categories 2 and 3 keep the old expiration. The status update is limited to unread records, and it uses mail ID and category. Main's cached ownership check precedes all of these SQL effects. [DataSvrT mail contract](../../../DataSvrT/docs/behavior/OPCODES_29_35_SOCIAL_SESSION.md)

## Replies

DB opcode `25` mode `7` carries the recipient ID in the common header. Its `dbdw` body header is mail ID, category, attachment ID, and message length. The read at `0x46926A` is followed by the declared number of raw bytes at `0x46928D`. Main checks that its mailbox cache still holds the ID. For an attachment ID of zero, `0x469382` emits client opcode `19` with `bdbdwm`. The fields are mode `2`, mail ID, category, zero attachment ID, 16-bit byte length, and the raw bytes. Reading a body leaves the cached summary unchanged.

The nonzero-attachment branch at `0x4692F6` takes the source immediately after the binary body and forwards 22 more bytes at `0x46933B` using `bdbdwmm`. The client length field still counts only the body. The hash-verified Clean Repack Data executable pushes `0x42D640` at `0x4162D0`. Its `dbdbdwmwbddbbbbbbbbbbb` format puts the item index word, Prefix byte, Info dword, quantity dword, and 11 item extension bytes after the message text. Main copies those bytes in that order. Opening the preview leaves item ownership intact. The separate claim path starts at `0x4695E2`.

DB opcode `25` mode `5` carries mail ID and result. At `0x469170`, result 1 emits client opcode `68` with `{85, 4, mailId}`. Other results remove the cached ID if present and emit `{85, 5, mailId}` at `0x46921A`. DataSvrT returns result 2 if it cannot fetch the message for the recipient.

The hash-verified Clean Repack Main executable matches the active IDB in the client case at `0x455864–0x455945`, DB dispatch at `0x40D7D8–0x40D860`, list fill at `0x468B70–0x469040`, request at `0x469041–0x469128`, failure at `0x469129–0x469226`, and reply at `0x469227–0x46939F`. These are static PE comparisons.

## Rebuilt verification

The rebuild caches the mail ID, category, and attachment ID from each complete batch and clears the cache on refresh or character release. Mode 4 sends the cached attachment ID. Mode 7 requires the recipient, mail ID, category and attachment ID to correlate with the loaded session and cache. The body codec checks the 512-byte limit and the exact metadata length. It retains the fields as raw bytes.

Rebuilt DataSvrT uses an operation-local SQL statement. Its read and status update qualify the message by recipient, mail ID, category and attachment ID. The status update requires an unread row and an existing attachment when the IID is nonzero. The SELECT explicitly projects the fields in use. These checks reject stale tuples before they can read metadata or change another recipient's message. The original Main response checks only the cached mail ID. The original Data status update uses the mail ID and a category group before its recipient-scoped body lookup.

Both Win32 loopback suites verified the owned request bytes, silence for uncached IDs, exact binary message bytes after a truncated reply, error notices, and eviction after a missing-message failure. A denial leaves the entry available for another read. The attached fixture verified the exact 22-byte extension, wrong recipient, category and attachment rejection, and a valid 512-byte body after rejecting oversized and inconsistent replies. [Fixture procedure](../../tests/unit/README.md#live-datasvrt-fixture)

Both Main harnesses read the same stored message twice through the rebuilt Debug and Release siblings. DataSvrT returned four bytes, including an embedded NUL and `0xFF`. Before each session the disposable row was unread. After the session SQL showed it marked read, an expiration one hour from the read window, and the exact original body. Both sentinel rows retained their original status, expiration, and contents.

All four rebuilt Auth/Data pairings returned the same four-byte body and exact attached item metadata twice with DataSvrT commit `0a8e008`. The SQL audit recorded one unread-to-read update and set a one-hour expiry. The complete detached item row and unrelated mail rows stayed intact. The Data peer fixture separately checked stale tuples, a missing item row, and a failed read-state write. Matching-original runtime comparisons, attachment claims, and other mailbox actions remain open.
