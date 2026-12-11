# Sending ordinary mailbox messages

Entered client opcode `92` mode `0` reads type `0`, a NUL-terminated body of at most 512 bytes, a recipient count byte, and counted NUL-terminated recipient names of at most 16 bytes. The original reads these at `0x4688F5`, `0x46891D` and `0x468960`. Empty bodies are valid. Each name is checked by the mailbox and direct-chat lookup validator and compared with the sender name at `0x4682A1`. An invalid name or exact self name stops the loop after any earlier sends.

`CPlayer::MailSend` checks for a wallet containing at least five times the declared recipient count before each outbound request. Insufficient funds emits client opcode `68` with `{85, 6, 0}` at `0x468319`. Each eligible name queues DB opcode `30` mode `0` at `0x468554` in `dbdbbssdbwbdds` order. The sender PID is both the queue key and owner. Priority, type and all attachment and payment fields are zero. The original checks funds without deducting until the Data result.

Data replies with opcode `25` mode `1` in `dbdbbdsdbwbdd` order at `0x415AF1`. The fields are sender PID, mode, MID, type, result, recipient PID, recipient name and the original attachment fields. Data stages a plain message with status `2`, a 30-day expiry and the body bytes up to the NUL. Missing recipient, full inbox and insert failure produce results `2`, `1` and `5` respectively. Nonzero results only produce the sender's result frame.

On success Main checks the wallet again and deducts five, reason `49`, at `0x468606`. The wallet update uses client opcode `9` and Data opcode `8` for positive remainder or Data opcode `3` on exact depletion from `0x42DC3E` or `0x42DCEF`. Main sends DB opcode `30` mode `1` in `dbddbbddwdd` order at `0x4687DD`. Data publishes the staged row with status `0` for result `0`. For failed postage the finalization uses result `3` and Data deletes the stage. If the sender has retired before the successful stage reply, Main sends the short `dbddb` cancellation with result `6` at `0x40D8E4`.

Main sends client opcode `19` with `{0, result, recipientName}` at `0x46881C`. A success then sends client opcode `68` with `{85, 0, senderName}` to the loaded recipient at `0x46886A`. The lookup uses the persistent PID and includes loaded-only sessions. The notification leaves the recipient's cached summaries unchanged until the next list.

The matching Main PE and IDB agree in the client router, send, result, retirement, validation and wallet ranges. These include `0x455864–0x455945`, `0x4688CC–0x468998`, `0x468280–0x468567`, `0x468570–0x46888A`, `0x497B80–0x497C18`, `0x42DB00–0x42DD15` and `0x40D7D8–0x40D946`. The confirmed Data PE pushes its reply format at `0x415AE3`, publishes at `0x415B53` and deletes at `0x415B9D`. These comparisons are static.

## Rebuilt ownership and settlement

Main correlates the Data offer with the exact receiver name and originating entered session. It rejects truncated strings and structurally incomplete results, and retains the last 256 handled successful mail IDs so a duplicate offer cannot consume another pending send in that window. It queues the original postage and successful publish frames in one write before updating and notifying the sender, then notifies a loaded recipient. On a failed enqueue Main tries to cancel its staged mail and reports result `5` locally.

Rebuilt DataSvrT scopes stage ownership to the sending connection and character. It binds text fields, checks the sender record and recipient capacity, and captures the inserted MID. It dispatches ordinary postage and publication by sender PID. The two frames commit one wallet change and one mail publication in the same SQL transaction. It cleans up owned unpublished mail on a failed settlement, explicit cancellation or peer close. Separate wallet operations retain their established dispatch keys.

The finalization is one-way. Main can show the wallet debit and delivery before Data's transaction commits. If the transaction fails, the rebuilt database rolls back and Main reconciles its wallet on character reload. Shutdown after a Data process crash may leave a staged row. Global online currency counters, cross-stream ordering and matching-original runtime comparison remain open. [Whole attachment sends](MAILBOX_ATTACHMENT_SEND.md) have a separate send and settlement path.

## Verification

Both Win32 component suites checked mixed-result batches, the empty and 512-byte body bounds, recipient validation, aggregate postage, exact debit and depletion frames, exact sender and loaded-recipient replies, duplicate result handling, and late cancellation after retirement.

All four rebuilt Auth/Data pairings verified the exact stored body and owner IDs, one five-unit wallet debit and one status `2` to `0` publication with a 30-day expiry using DataSvrT commit `087f422`. The fixture reloaded the wallet, checked the exact postage and mail audit rows, and compared the unrelated rows with the disposable baseline. Both standalone Data builds also verified cancellation, peer-close cleanup, same-sender settlement replay and rollback of the wallet update when publication fails. [Main fixture](../../tests/unit/README.md#live-datasvrt-fixture) · [Data fixture](../../../DataSvrT/tests/integration/README.md#plain-mail-send)
