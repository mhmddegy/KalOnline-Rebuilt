# Mailbox list

## Entry and refresh

The MainSvrT IDB identifies `S2D_MAIL=30`, `D2S_MAIL=25`, `C2S_MAIL=92`, and `S2C_MAIL=19`. The system mask `0x400` enables mailbox traffic. After world entry and the saved-destination lookup, `CPlayer::GameStart` clears the mailbox cache and submits DB opcode 30 with `dbd` at `0x458598`. The fields are persistent character ID, mode `2`, and the same persistent character ID.

The client dispatch table subtracts 11 from the decoded opcode. Index 81 at `0x456690` selects the client mailbox case at `0x455864`. It checks `(playerBits & 9) == 8` and system mask `0x400` before calling `CPlayer::MAILProcess` for mode `2`. The refresh clears the mailbox cache and submits the same DB request at `0x468B63`.

## Response and ownership

The DB reply starts with persistent character ID and mode `3`. Main reads that header at `0x40D7F7`, checks system mask `0x400`, and finds the registered player by ID at `0x40D81A`. The mode 3 loop at `0x468B6C` reads a count byte and returns silently for count zero. It logs a count greater than 50 before walking the rows.

| Field | DB row | Client row |
| --- | --- | --- |
| Mail ID, priority, category, status | `dbbb` | `dbbb` |
| Sender ID and name, recipient ID and name | `dsds` | `dsds` |
| Send time, expiry time, attachment ID | `ddd` | `ddd` |
| Attachment version | `b` | Omitted |
| Attachment index, prefix, count, payment | `wbdd` | `wbdd` |

`b` is a byte, `w` is a little-endian word, `d` is a little-endian dword, and `s` is a NUL-terminated string. Client opcode 19 starts with bytes `{1, count}` and preserves row order. Main reads the version at `0x468D2C` and moves from attachment ID directly to the word at `0x468F6D` when writing the response.

The signed attachment-ID check at `0x468D96` accepts zero and IDs no greater than the server item ID plus 100. A row above the limit aborts the whole list, logs the failure, sends client close reason `1`, and logs out the socket with reason `1`. The original also stores parsed summaries in its mailbox cache for subsequent operations.

The Clean Repack reference passed SHA-256 verification and has identical bytes to the active IDB at `0x458546–0x4585A3`, `0x456690–0x456693`, `0x455864–0x45590A`, `0x40D7D3–0x40D856`, and `0x468B11–0x469041`. These are static comparisons through the PE section table.

Rebuilt DataSvrT selects up to 50 unexpired rows for the recipient where status is 0 or 1. It first processes expired payable mail for the character, and sends opcode 25 mode 3 only for a nonempty result. The DB owns those side effects. [DataSvrT mail contract](../../../DataSvrT/docs/behavior/OPCODES_29_35_SOCIAL_SESSION.md)

## Rebuilt verification and remaining behavior

The native Win32 loopback suites verified the entry and refresh requests, the system flag and entered-state gates, and the exact client list. Unknown owners, empty lists, and truncated batches were quiet. An out-of-range attachment sent close reason 1, produced Auth logout reason 1, saved the entered character once, and released its placement. The codec tests also check the attachment threshold boundary, signed IDs, and full batch validation before output.

The first live run exposed an ODBC `HY010` fetch error when the two DataSvrT workers processed the entry requests on a shared statement. DataSvrT commit `a199a3b` restored the independent mailbox and saved-destination cursors. Subsequent live runs passed both Main harnesses against both Win32 sibling configurations with Auth failover, Auth kick, and destination editing enabled. The client received only the active recipient's eligible mail on entry and refresh. The SQL snapshot preserved every mail row, and neither DataSvrT log contained a cursor error. [DataSvrT cursor evidence](../../../DataSvrT/docs/behavior/OPCODES_29_35_SOCIAL_SESSION.md) · [Fixture procedure](../../tests/unit/README.md#live-datasvrt-fixture)

The rebuild uses the item ID from the last accepted DB version announcement. It delivers only complete batches. The mailbox body flow uses the summary cache for ownership. The additional attachment-kick state diagnostic and matching-original runtime comparison remain open. [Mailbox body](MAILBOX_BODY.md) · [Fixture procedure](../../tests/unit/README.md#live-datasvrt-fixture)
