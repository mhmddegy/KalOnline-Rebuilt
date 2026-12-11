# Returning a payable mailbox message

Entered clients with system mask `0x400` can send opcode `92`, mode `8` and a mail ID dword. Dispatch reaches the mode at `0x4558D3`. `CPlayer::MAILProcess` looks up the ID under the mailbox lock at `0x4693EA`. At `0x46943B` it requires cached category `1`. Missing and other-category IDs have no reply. The cached read flag does not affect this check.

The request at `0x469468` sends DB opcode `30` in `dbdd` order with the mail ID, mode `3`, recipient character ID and mail ID again. Main then erases that cached ID at `0x469483` and sends client opcode `68` with `bbd` fields `{85, 1, mailId}` at `0x4694A1`.

Data reads the mail ID at `0x415FB7`. The SQL at `0x42D440`, executed at `0x415FE7`, qualifies mail by MID, RPID, Type `1` and Status `0` or `1`. It swaps sender and recipient IDs and names, sets Type `2` and Status `0`, sets expiry to `2147483647` and clears payment. The body, attachment reference and Item row are unaffected. Data writes no reply. The Main notice confirms the local action before Data persistence is known.

The confirmed Main PE matches the active IDB in `0x455864–0x455945`, `0x4693A0–0x4694BF` and `0x471B80–0x471BD1`. The Data instructions and query string were read from the hash-verified Clean Repack Data PE. These are static comparisons.

## Rebuilt verification

Both Win32 component suites verified the exact request and immediate notice for cached category `1`, silence for other categories and uncached or truncated requests, the absence of a cached-status gate, and eviction before repeated return, read and delete requests. Retention of a nonpayable mail was checked through its next body request.

All four rebuilt sibling pairings returned the owned payable attachment through DataSvrT commit `20f4b5c`. The disposable database audit checked the complete role swap, cleared pay, reset expiry and identical attachment and body fields. The complete detached item and unrelated mail rows matched their initial records. The Data peer fixture separately verified both readable statuses, its four-byte payload guard and silence through a same-queue reply. Matching-original runtime comparison and behavior after DB write failure remain open. [Fixture procedure](../../tests/unit/README.md#live-datasvrt-fixture)
