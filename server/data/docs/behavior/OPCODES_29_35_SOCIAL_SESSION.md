# Opcodes 29-35 Social/Session Slice

Source evidence:

- `docs/reverse/opcodes-29-35-disasm.json`
- `docs/reverse/function-415500-decompile.txt`
- `docs/reverse/function-415790-decompile.txt`
- `docs/reverse/function-4168c0-decompile.txt`
- `docs/reverse/function-416e20-decompile.txt`
- `docs/reverse/function-40b810-decompile.txt`

## Opcode 29: ProcessFriend

- Dispatch address: `0x4117dd`
- Original read format: `db`
- Rebuilt owner: `CSocket::ProcessFriend` plus `services::FriendService`
- IDA target: `CSocket_ProcessFriend` at `0x415500`

Implemented modes:

- [x] Mode `0`: read tail `ds` and insert the owner PID, friend PID, and bound name. The original insert call is at `0x41557D`.
- [x] Mode `1`: read count `b`, then repeated `d`, execute `DELETE Friend WHERE [PID] = %d AND [FPID] = %d`.
- [x] Mode `2`: read name `s`, look up a nonzero-UID player by the bound name using the database collation, and respond on opcode `24` with `dbds`. The original query is at `0x4155BF` and the reply is at `0x4155E8`.
- [x] Mode `3`: execute `SELECT TOP 30 [FPID], [FName] FROM Friend WHERE [PID] = %d`, respond opcode `24` with `dbb` plus repeated `d/s` pairs only when count is nonzero.

Notes:

- Original `ReadPacket`/`WritePacket` format `s` is null-terminated in this handler, so `PacketReader::ReadCString` was added separately from the existing length-prefixed `ReadString`.
- Modes `0` and `2` own their statements locally, following the original stack `CDB` construction at `0x415529`. In the rebuild, both names bind as ANSI `VARCHAR` input values. SQL diagnostics for these statements show a parameter marker in the statement text.
- The optional rebuilt Win32 loopback fixture checks the exact lookup response for an active name containing an apostrophe and the PID-zero result for an inactive name. It verifies the stored spelling, owner PID, friend PID, and another owner's row with the same friend PID. [Fixture invocation](../../tests/integration/README.md#friend-name-binding)
- The dispatch mask check against `dword_43D974 & 0x40` is documented but not yet modeled because the feature-mask owner/config source has not been recovered.

Remaining verification gates:

- [ ] Capture original packet bytes for modes `2` and `3` and compare rebuilt responses byte-for-byte.
- [ ] Recover and model the original packet feature mask that gates case `29`.
- [ ] Verify SQL error/log behavior when `Friend` inserts or deletes fail.

## Opcode 30: MailUpdate

- Dispatch address: `0x41182c`
- Original read format: `dbd`
- IDA target: `MailUpdate` at `0x415790`

Current rebuilt state:

- [x] Dispatch reads the request key, mode, and player ID in that order, then passes the player ID and remaining payload to the handler. The original dispatch at `0x41182c` reads all three fields and passes the third field to `MailUpdate` at `0x41187c`. The mode 4 body query at `0x4160c5` and both reply branches at `0x416315` and `0x41633c` use that player ID. A loopback fixture with distinct mail and player IDs verified the stored body and the recipient-mismatch reply.
- [x] Placeholder stored procedure side effects are avoided; guessed mail SQL no longer runs under this opcode.
- [x] Modes `0` and `1`: offer, publish, or cancel ordinary plain mail and whole or split General attachments, with zero or positive price. [Ordinary mail evidence](#modes-0-and-1-ordinary-plain-mail) · [Attachment send evidence](#modes-0-and-1-unpaid-whole-attachment-send) · [Priced attachment evidence](#positive-price-whole-attachment-send) · [Stack send evidence](#whole-and-split-stack-attachment-send)
- [x] Mode `2`: expire/return old pay mails, list up to 50 live mails, and emit response opcode `25` with original `dbb` header plus repeated mail summary rows.
- [x] Mode `2` uses a local statement for the expiry update and list query. Original `CSocket::MailUpdate` constructs a stack-local `CDB` at `0x4157C2`. The mode passes it to the update at `0x415C13` and the query at `0x415D3B`, then fetches from it at `0x415D66`.
- [x] Mode `3`: return one mail to sender.
- [x] Mode `4`: open/read mail, update status/expiry, fetch `Msg`, optionally append item data from `Item`.
- [x] Mode `6`: delete one recipient mail.
- [x] Modes `7` and `8`: offer, finalize, or release an ordinary detached attachment with or without payment, and redeem the resulting category `3` proceeds. [Zero-price claim evidence](#modes-7-and-8-ordinary-detached-attachment-claim) · [Payable claim evidence](#payable-claims-and-category-3-proceeds) · [Proceeds redemption evidence](#category-3-proceeds-redemption)

### Modes 0 and 1 ordinary plain mail

The hash-verified Clean Repack `DBServer - 2.exe` (`F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`) passes `bbssdbwbdd` from `0x42D004` to the mode 0 reader. It looks up the recipient by name at `0x415852` and counts all rows for the recipient with `TimetE` greater than the current time at `0x4158C0`. A count of 100 returns result `1`. Unknown recipient returns `2`. The insert at `0x4159E5` stages type `0` in status `2` with a 30-day lifetime. It binds the binary body at `0x415995` and reads the inserted identity. The writer at `0x415AF1` sends opcode `25`, mode `1`, and format `dbdbbdsdbwbdd`, with result `0` for a pending mail and `5` if it could not allocate a mail ID.

The sender pays five units for each successful ordinary offer at Main `0x468606`. `CItemMoney::UpdateNum` writes DB opcode `8` with the signed decrement at `0x42DC3E`, or opcode `3` with the previous quantity and three zero dwords at `0x42DCEF` when the wallet is depleted. The next mode 1 writes `dbddbbddwdd` at `0x4687DD`. The original Data handler reads `dbbddwdd` after the common header at `0x415B27`. Flag `0` publishes and logs group `14`, reason `48`. Nonzero flags cancel the pending send. When Main has already retired the sender, `0x40D8E4` emits the shorter `dbddb` cancel with flag `6`. Each recipient in a client batch receives its own offer and result.

The rebuild binds both bounded names and the body, validates the sender ID and name against the same `Player` row, and retains the database collation and supplied recipient spelling. The recipient row serializes the inbox count and insert for ordinary sends. The inserted `Mail.MID` comes directly from the insert, including when an insert trigger creates another identity. Pending rows stay in status `2` and belong to a DB connection, sender, MID, and recipient. Multiple MIDs can wait for one sender.

The ordinary offer, the exact reason-49 five-unit debit, and plain settlement use the sender's queue. The validated debit belongs to the next settlement on that connection and queue. Mode 1 commits the owned wallet change and pending row publication together, then emits both original audit records. Replay and mismatched settlement discard a staged debit without changing a different pending row. Full flags `3` and `5` and late short flag `6` cancel an owned draft. Flag `5` is the rebuilt Main's fallback for a local queue failure. Connection close removes its pending rows. Other-category settlement excludes type `0` to protect the pending ordinary rows.

Both Win32 builds verified exact replies, bound names and bodies, inbox limits, a multi-recipient sequence, a second sender and connection, duplicate handling, exact depletion with a nonzero stored SetGem, all cancellation forms, and rollback after a forced publication failure. The final legacy settlement remains one-way, so a failed transaction can leave a client-facing success or an optimistic wallet change visible until refresh. Recovery of status-2 drafts after a DataSvrT process crash and matching-original runtime comparison remain open. [Fixture invocation](../../tests/integration/README.md#plain-mail-send)

### Modes 0 and 1 unpaid whole attachment send

The same Clean Repack Data mode 0 stage stores type `1` with status `2`, IID, version, prefix, count, and payment. The unpaid branch at `0x41593A` sets a two-day lifetime. For the whole existing item, the item index in the mail summary stays `0` and the IID remains set. Main sends a separate opcode `7` at `0x426C86` with `dddwbd`, carrying IID, old sender PID, new PID `0`, actual item index, reason `50`, and count `1`. The original Data write at `0x4141A4` changes the item PID. Main sends reason-49 postage of 100 units after detaching the item, and then sends the full mode 1 settlement at `0x4687DD`. The original mode 1 Data operation publishes the row at `0x415B53` and logs group `14`, reason `48` at `0x415B86`.

The rebuild binds the names and body using the same transaction-backed offer as plain mail. It stages unpaid type `1` with an existing positive IID, index `0`, and one unit. The scoped source must still belong to the sender and match its prefix, version, and item count. It uses the observed non-billing trade mask `0x88` and excludes inventory states `0x11` for equipped or stored items. Only one attachment draft per sender can occupy a DB connection. The sender queue orders the offer, reason-50 detach, reason-49 debit, and mode 1 settlement, preserving the original frames and discarding orphaned scoped writes.

The scoped finalizer checks the sending connection, MID, recipient, and attachment. One SQL transaction verifies the captured item fields, clears the source PID, debits or deletes a distinct wallet with the exact five- or hundred-unit shape for its mail category, and publishes the scoped draft. For a successful attachment send it logs the original group `3` detach, group `4` debit or group `1` depletion, and group `14` mail records after commit. Authorized cancel flags `3`, `4`, and `5`, the short flag `6`, and a failed transaction clean the scoped draft. The fallback uses observed legacy draft ownership to distinguish overlapping attachment write shapes. Currency attachments, other legacy variants, the alternate billing trade gate, and matching-original runtime comparison remain open.

Both Win32 builds verified the exact staged and published rows, other sender and connection attempts, replay, all four blocked item bits, item metadata retention, exact wallet depletion, and rollback when publication fails after two item writes. The detached row yielded exact preview and claim offer bytes. The existing one-way settlement and crash-recovery limitations documented for plain mail also apply to attachments. [Fixture invocation](../../tests/integration/README.md#mailbox-attachment-send)

### Positive-price whole attachment send

The Clean Repack Data PE (`F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`) selects the type `1` lifetime at `0x415921–0x41593A`. It adds `0x2A300` for zero Pay and `0xE10` for nonzero Pay. The same mode `0` insert stores Pay and the opcode `25`, mode `1` offer echoes it. The mode `1` handler publishes the mail without modifying the stored Pay or expiry. Its group `14`, reason `48` audit includes the quoted price from settlement.

The same scoped transaction supports positive signed prices for whole existing items. It preserves the exact Pay from stage through offer and publication, and requires that value on full publication and cancellation requests. The original retired-sender short cancellation uses the connection, sender and pending MID. Postage remains 100 units for the seller. The purchased item price is collected later during the recipient's claim. The detached item keeps its stored fields and the published mail can enter the payable-claim path.

The disposable fixture verifies the one-hour expiry and unchanged Pay after publication, price-mismatched requests, replay, every cancel form, and rollback after a forced publication failure. It also verifies the detached item's payable claim offer and preserves the existing independent two-day unpaid case. Matching-original runtime comparison remains open. [Fixture invocation](../../tests/integration/README.md#mailbox-attachment-send)

### Whole and split stack attachment send

Main selects summary index zero for the whole source count or the actual item definition index for a split at `0x4684BC–0x4684D9`. The draft and offer carry the source IID in either case. The confirmed Data PE stores IID zero when the index is nonzero at `0x4159B1–0x4159BE`. On settlement Main's `CItemGeneral::UpdateNum` writes opcode `7` at `0x42D7D4` for a whole stack, with old sender PID, owner zero, actual index, reason `50`, and quantity zero. A remaining source writes opcode `8` at `0x42D769` with source IID, sender PID, actual index, negative transferred quantity, and reason `50`. Both write the ordinary hundred-unit postage and finalize using the source IID, summary index, transferred quantity, and exact Pay. The publication audit keeps the source IID even when SQL stores zero for the generated item.

The rebuild stages the sender-owned source and checks the split definition or exact whole count against `Item`. A split stores the 16-bit index using the signed SQL `smallint` representation. The sender's queue orders either source operation with postage and mode `1`. One SQL transaction rechecks the item fields, detaches the whole source or decrements the split source, charges postage, then publishes the draft. A source count change that crosses the original whole/split decision fails closed. Same-shape splits may use a changed source count if enough units remain for a positive remainder. The scoped rollback preserves the source and postage when publication fails.

Both standalone Win32 builds verified exact stage offers and publication metadata for a whole unpaid stack and a priced split. The fixtures cover the wire quantity zero on a whole stack, rejection of mismatched split shape, replay, quantity changes, atomic rollback, body-only split preview, and both reason-50 audit forms. Matching-original runtime comparison remains open. [Fixture invocation](../../tests/integration/README.md#mailbox-attachment-send)

### Mode 3 return to sender

The hash-verified Clean Repack `DBServer - 2.exe` (`F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`) constructs the handler-local `CDB` at `0x4157C2`. The mode 3 branch pushes format `d` from `0x42D43C`, reads the mail ID at `0x415FB7`, then pushes the SQL at `0x42D440` and executes it on that statement at `0x415FE7`. It updates only the specified MID with the recipient from the third request header field, type `1`, and status `0` or `1`. It swaps the sender and recipient IDs and names, sets type `2`, status `0`, expiration `0x7FFFFFFF`, and pay `0`, and then returns without writing a reply. The item row and the mail's attachment reference are unchanged.

The rebuild uses a statement local to mode 3 and accepts exactly one DWORD after the common header. Both Win32 builds verified the complete SQL changes for owned unread and read mail, including the attached item, and preserved mail in another category, status, or inbox. Short and excess tails left the eligible row unchanged. Each request was quiet through a mailbox-list response on the same command queue. Matching-original runtime comparison remains open. [Fixture invocation](../../tests/integration/README.md#mailbox-return-to-sender)

### Mode 4 attachment preview

The Clean Repack `DBServer - 2.exe` with SHA-256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3` constructs the handler-local `CDB` at `0x4157C2`. Mode 4 updates the read state at `0x41605D` or `0x41608E`. The reader binds 512 binary bytes at `0x4160C0`, queries the body by MID and recipient, and checks for an attachment at `0x416100`. For an attached item it fetches the IID at `0x41621C`. The writer at `0x4162DE` takes opcode `25` and `dbdbdwmwbddbbbbbbbbbbb` from `0x42D640`. The 22 bytes after the message carry the item index as a word, prefix as a byte, Info and quantity as dwords, and eleven bytes in the order MaxEnd, CurEnd, SetGem, XAttack, XMagic, XDefense, XHit, XDodge, Protect, Special, Scale. No item row is written. The attached branch sends no body if the item fetch finds no row.

The rebuild uses a local statement, an explicit item projection, and exact recipient, MID, category and IID predicates on both the read-state update and the body lookup. The update also requires an existing referenced item. A body reply requires recorded read status `1`, including on repeat reads. A tuple mismatch or an update failure that leaves the row unread uses mode `5` result `2`. An otherwise eligible mail with an absent referenced item stays unchanged and receives no reply. Original mode 4 uses a broader read-state update and selects item metadata by IID alone. These stricter rebuilt predicates keep foreign and stale requests from changing mail or returning an attachment.

Both Win32 builds passed a disposable SQL and loopback fixture with exact binary body and preview bytes, repeat reads, a one-hour expiry window, stale item and category checks, a foreign recipient, an absent item, and a failed read-state update. The item rows retained their owners and fields. Matching-original runtime comparison is pending. [Fixture invocation](../../tests/integration/README.md#mailbox-attachment-preview)

### Modes 7 and 8 ordinary detached attachment claim

The hash-verified Clean Repack `DBServer - 2.exe` (`F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`) reads mode 7's MID and IID at `0x4163AE`. It reports busy for status `3` and writes that status at `0x4164A2` for the recipient's type `1`, `2`, or `3` mail with `TimetE > 3`. At `0x416706` it writes DB opcode `25`, mode `11`, with `dbddwdbddbbbbbbbbbbb` from `0x42D7C4`. The item data repeats the IID after the index and precedes the item prefix, flags, count, and eleven extension bytes.

The original mode 8 reads `dbbddwbd` at `0x4167A7`. The abort branch resets status to `1` at `0x416854`. The success branch clears attachment and payment fields, sets type `0`, status `1`, and expiration to current time plus 86,400 seconds at `0x4167F3`, then logs group `14`, reason `51` at `0x416830`. Ownership is separately written by opcode `7` at `0x4141A4` and logged at `0x4141CA`. Main's ordinary existing-item insert at `0x426BB8` sends the claimant PID as both old and new PID because its in-memory item was initialized for the claimant. The detached SQL owner is `0`, following Main's reason-50 send at `0x426C86`.

The rebuild reserves a positive MID and IID within one DataSvrT process for one connection and one recipient. It accepts an existing detached item with one unit and type `1`–`3` mail in status `0` or `1` with zero payment. The full reply uses an explicit item projection and preserves the index's low word for signed and unsigned column values. Busy requests use result `3`, and unavailable tuples use result `2`. The rebuilt reservation leaves SQL status at `0` or `1` and releases on connection close. The original records status `3` in SQL.

The rebuilt mode 8 trusts the reserved connection and rechecks the recipient, attachment, eligible status, zero payment, and captured item and summary fields inside one SQL transaction. On success it updates the detached item owner and finalizes its mail together. A qualifying reason-51 opcode `7` remains present on the Main wire and has no independent SQL effect. The claimant's queue orders the advisory and mode `8`. The commit logs the original group `3` and `14` records once. The short abort, matching full abort, and full all-zero absent-player abort release the reservation and reset status to `1` on the still-eligible tuple. An authorized request whose SQL transaction fails releases the reservation without an ownership or mail change. Wrong connections, malformed flags, and mismatched summaries leave a valid reservation intact.

Both Win32 builds passed the direct disposable fixture for exact offer bytes, a signed index spelling, duplicate and foreign connection checks, advisory packets before and after finalization, disconnect release, all three abort forms, and rollback when the second update failed. The wire remains one-way at finalization. A failed transaction can leave the granted item visible in Main until the session reloads from SQL. Matching-original runtime comparison, multiple DataSvrT processes against one catalog, expired legacy reservations, and generated items outside the proceeds contract remain open. [Fixture invocation](../../tests/integration/README.md#mailbox-attachment-claim)

### Payable claims and category 3 proceeds

Main's positive-price claim checks the wallet at `0x469713` before requesting mode `7`, then rechecks before accepting the item. For a remaining balance, `CItemMoney::UpdateNum` at `0x42DC3E` writes opcode `8` with reason `51` and a signed debit. Exact depletion writes opcode `7` at `0x42DCB8`, moving the wallet to PID `0` and carrying zero in the final quantity field. Data's PID update at `0x4141A4` leaves the wallet's persisted quantity and other fields intact. Its quantity update at `0x41423E` applies the signed delta. Main calls `MailSend` for category `3` at `0x469B03` with the cached seller name, empty body, and price as quantity, followed by the original mode `8` settlement at `0x469C35`.

The confirmed Data executable skips the inbox limit for category `3`. It sets status `0` and expiration `0x7FFFFFFF` at `0x41593C`. The proceeds row carries buyer as sender and seller as recipient, priority `0`, version and prefix `0`, and payment `0`. A remaining wallet uses proceeds IID `0` and index `31`. A depleted wallet supplies its existing IID and uses index `0`. The original mode `0` handler writes the group `14`, reason `48` proceeds audit at `0x415AA3` and returns silently. The category `1` claim still produces the existing mode `11` offer and ordinary conversion in mode `8`.

The rebuilt mode `7` captures the price and seller from the owned single-item category `1` mail. The claimant's queue orders modes `7` and `8`, the reason-51 wallet write and the category-3 proceeds request. Data stages the latter two for the same connection and claimant. Finalization requires the reserved MID, purchased IID and seller, validates the buyer and seller names against their Player rows, and rechecks the captured price. The distinct wallet must belong to the buyer, have the wire index and the appropriate balance, and be outside account storage. One transaction transfers the purchased item, applies the wallet debit or detachment, inserts the seller proceeds and converts the purchased mail, in that order. It emits the corresponding four original audit records after commit.

Both Win32 builds verified partial and exhausted wallet forms, exact metadata and audit order, foreign and stale inputs, short and full aborts, and rollback when original-mail conversion fails after the other three changes. Type-3 writes without the matching claim stay quiet and make no changes. The legacy finalization still has no acknowledgment, so a failed transaction can leave optimistic changes visible in Main until reload. Matching-original runtime comparison remains open. [Fixture invocation](../../tests/integration/README.md#mailbox-payable-claim)

### Category 3 proceeds redemption

The hash-verified Clean Repack PE sends a short opcode `25`, mode `11` from `0x416732` for generated proceeds with IID `0`. The format `dbdd` carries recipient, mode, MID and IID. A positive detached IID uses the full `dbddwdbddbbbbbbbbbbb` offer at `0x416706`. The quantity and version of an existing source come from its item row. The generated quantity and currency index `31` come from the mailbox summary.

Main's merge at `0x45DE51` updates a wallet with the same currency definition using opcode `8`, `ddwdb`, and the positive quantity with reason `51`. `CItemMoney` reaches `CItem::Erase` through its vtable. For a positive IID that call sends opcode `3`, `ddwdbddd`, with the source item IID, seller PID from initialization at `0x42681F`, source index and quantity, reason `51`, item version shifted eight bits, and two zero dwords. The SQL source is still detached at PID `0`. The generated form erases only its temporary item. A seller without a matching wallet gets opcode `7` with the existing IID and both PID fields equal to the seller at `0x42DAA9`, or opcode `6` with a fresh generated IID at `0x42DAEA`. The new IID comes from `CItem::NewIID` at `0x4273B0` and the original Data validation at `0x41406B` permits a distance of 1,000 from the last IID. Mode `8` converts the mail and writes the final audit at `0x416830` in all four forms.

The rebuild reserves generated proceeds by MID and detached proceeds by MID and positive IID. It verifies exact category `3` terms and captures the reason-51 item writes in the seller's queue. A merge credits the seller's matching wallet within the signed quantity limit. A detached merge also deletes the exact source using its persisted quantity and version. The no-wallet forms either retain the source IID and metadata or insert a new wallet with the original zero defaults. Allocation advances the Data IID tracker after commit. Item changes and mail conversion use one SQL transaction, followed by the original group `4`, `1`, `2` or `3` item records as applicable and group `14` conversion record.

Both standalone Win32 builds verified all four forms, exact short and full offers, same-key silence, wrong peer and source checks, overflow and allocation-window rejection, replay, and rollback when mail conversion fails after the wallet credit and source deletion. Matching-original runtime comparison, generated IIDs after signed wrapping, and other item-class merges remain open. [Fixture invocation](../../tests/integration/README.md#mailbox-proceeds-redemption)

Remaining verification gates:

- [x] Mode `0` now uses original-style `CDB::BindParam` for `[Msg]` before the recovered `INSERT ... [Msg])VALUES (..., ?)` SQL. Evidence: `0x415995`, `BindParam(&v105, 1u, 1, -2, -3, 0x200u, 0, Str, 512, &pcbValue)` after `pcbValue = strlen(Str)`.
- [x] Mode `4` now uses original-style `CDB::BindCol` for `SELECT [Msg]` into a 512-byte binary buffer. Evidence: `0x4160c0`, `BindCol(&v105, -2, v50, 512, &StrLen_or_Ind)`.
- [ ] Confirm response opcode `25` against live original traces for every direct `D2S_GUILD_CREATE_SECEDECHECK|0x10` call.
- [ ] Compare all mode `0..8` SQL text, packet bytes, and error branches against original runtime traces.
- [ ] Golden-trace mail `[Msg]` binary edge cases, especially ODBC indicator values and any truncation/null behavior outside the observed 512-byte path.

### Claiming a whole or split General stack

The confirmed Data PE writes the existing-item mode-`11` reply at `0x416706`, including the detached row's persisted quantity. For an IID of zero, it writes only the recipient, mode, MID and zero IID at `0x416732`, using `dbdd` from `0x42D7DC`. Main reads the index, prefix, quantity and version of the generated stack from its cached mail row at `0x46998E`. The finalization at `0x469C35` still carries the original mail summary and its zero IID.

Main's General insertion at `0x45DE10` uses one of three inventory paths. A new stack uses opcode `6` and an allocated IID, an existing detached IID uses owner opcode `7`, and a merge credits an owned stack on opcode `8`. The merge erases an existing detached source with opcode `3` at `0x426AB6`. A temporary source with IID zero needs no erase. These inventory writes use reason `51`. The merge predicate at `0x42D860` compares the item definition and Info mask `0x88`, and compares versions in country 2.

The rebuilt Data service accepts a generated category-`1` or returned category-`2` stack with a nonzero definition index and a positive quantity. A detached stack must match its persisted quantity. Reason-`51` item writes and settlement use the claimant's queue and are scoped to an owned reservation. The same SQL transaction commits the inventory change, any payable wallet debit and proceeds, and the original mode-`8` mail conversion. An allocated IID advances the Data cursor after commit. Neutral generated stack inserts use zero prefix, Info and version. Additional generated item metadata and matching-original runtime behavior remain open. [Stack claim fixture](../../tests/integration/README.md#mailbox-stack-attachment-claim)

The Debug and Release Win32 direct fixtures verified exact generated and detached offers, both merge forms, new allocation, existing-IID transfer, rollback after both merge writes, and a paid generated stack. The prior single-item, payable and proceeds claim fixtures passed in the same catalogs. Validation covered the full affected item and mail rows, expiry windows and post-commit audit order.

## Opcode 31: Default Path

- [x] Confirmed no explicit case. It routes to the original invalid-packet path.

## Opcode 32: WriteCallback

- Dispatch address: `0x411886`
- Original target: `CIOSocket::WriteCallback(ulong)` at `0x40b810`
- [x] Rebuilt dispatch calls `Close()`, matching the recovered callback effect.

Remaining verification gates:

- [ ] Recover whether original invokes additional completion-key/accounting behavior before close.

## Opcode 33: Login

- Dispatch address: `0x411896`
- Original read format: `dd`
- IDA target: `CSocket::Login` at `0x4168c0`

Current rebuilt state:

- [x] Dispatch parses `requestId` and `accountId`.
- [x] Sends active character list response as opcode `0` with original `dbw` header: request id, count, row-payload byte length.
- [x] Uses recovered active character SQL and row order: `PID`, `Name`, `Class`, `Level`, `GID`, five stats, `Face`, `Hair`, equipped item count, and up to 13 equipped item indexes.
- [x] Sends deleted character list response as opcode `29` with original `dbw` header and row order: `PID`, `Name`, `Level`, `Class`, `DayLeft`.

Recovered SQL:

- `SELECT TOP %d [PID], [Name], [Class], [Level], [GID], [Strength], [Health], [Intelligence], [Wisdom], [Dexterity], [Face], [Hair] FROM Player WHERE UID = %d ORDER BY [Level]`
- `SELECT TOP 13 [Index] FROM Item WHERE [PID] = %d AND ( [Info] & %d) = %d`
- `SELECT TOP 5 PlayerDeleted.PID, Name, [Level], Class, DayLeft = 14-datediff(dd, DeletedTime, getdate()) FROM PlayerDeleted, Player WHERE PlayerDeleted.UID = %d AND PlayerDeleted.PID= Player.PID ORDER BY DayLeft DESC`

Login SQL trace routing:

- The original logs these three normal login/list SQL strings through `LOG_ERR`, so they appear in the red/error color on the main screen even when the queries succeed. Evidence: active player list at `0x4169f0`, equipped item list at `0x416b50`, and deleted player list at `0x416cb3`. Actual ODBC execute failures still use the `CDB::Execute` `SQL:%s:%s:%s` diagnostic path from `0x4028e1`.

The archived handler constructs query-local cursors at `0x416914`, `0x416B2E`, and `0x416C45`. The rebuilt handler collects the active rows before querying equipped items, so a single local cursor serves its sequential queries. It keeps the roster cursor separate from the concurrent property-save handler. [Property save cursor ownership](OPCODE_02_SAVEALLPROPERTY.md)

Remaining verification gates:

- [x] Original uses `CDBConfig::s_nEvent < 2 ? 5 : 3` for the active slot limit; rebuilt now loads `s_nEvent` from `Country` in `DBConfig.txt`.
- [ ] Compare opcode `0` and opcode `29` login response bytes against original runtime traces, especially the `dbw` payload length field.

## Opcode 34: NewPlayer

- Dispatch address: `0x4118d3`
- Original target: `CSocket::NewPlayer(char *)` at `0x416e20`

Current rebuilt state:

- [x] Dispatch preserves raw payload pointer/size.
- [x] Parses original `dsdbbbbbbbb` payload.
- [x] Implements class validation and result `2`.
- [x] Implements per-UID player count validation and result `3`.
- [x] Implements `ReservedName` validation and result `6`.
- [x] Implements duplicate `Player.Name` validation and result `4`.
- [x] Implements stat-point sum validation and result `5`.
- [x] Inserts `Player` using recovered column list and SQL shape.
- [x] Fetches new `PID`, logs `LOG_DB(0, 2, ...)`, inserts base skills `0`, `1`, `11`, event skill `62`, class-1 skill `4`, seeds quest `9001`, and writes success response `dbdb`.
- [x] Original seed quest SQL at `0x4172b8` is `INSERT INTO Quest VALUES(%d, 9001, 1, 0)`. The rebuild uses an explicit `[PID], [Quest], [Flag], [Clear]` column list on the Clean Repack schema so SQL Server can apply defaults for trailing `QuestTime`, `QuestRepeat`, and `MonsterCount`.

Known packet tail from decompile:

- `dsdbbbbbbbb`: request id, name, UID, class, five stat bytes, face, hair.

Known validations:

- Class must be `0..2`.
- Player count limit depends on original event config.
- Reserved names and duplicate `Player.Name` are rejected.
- Stat validation depends on recovered class base-stat table.

Remaining verification gates:

- [x] Confirm numeric value of `D2S_ANS_NEWPLAYER`; assembly pushes literal opcode `2`.
- [x] Recover `dword_43C4D8` class base-stat table; IDA renamed to `g_classBaseStatsAndCreateHpMp`.
- [x] Recover `g_denoHP_0` / `g_denoMP_0`.
- [x] Recover `g_rtCreate` spawn rectangles and `g_nCreate`.
- [x] Rebuild `CDBConfig::s_nEvent` loading path from `CDBConfig::Open`; original assigns it from `Country`.
- [ ] Compare all error/success response bytes and inserted values against original runtime traces.

Recovered constants:

- `D2S_ANS_NEWPLAYER = 2`
- `g_classBaseStatsAndCreateHpMp`: class `0` base stats `{18,16,8,8,10}`, class `1` `{8,10,18,16,8}`, class `2` `{14,10,8,10,18}`.
- `g_denoHP_0 = {10,14,13}`
- `g_denoMP_0 = {13,10,12}`
- `g_rtCreate` rectangles:
  - `{257064,257961,257381,258397}`
  - `{256806,259175,257135,259598}`
  - `{257135,259191,257590,259562}`
  - `{257590,259203,257907,259573}`

## Opcode 35: InitCodepage

- Dispatch address: `0x4118e7`
- Original read format: `bdwbddbbdds`
- Original target: `init_codepage(uint)`

Current rebuilt state:

- [x] Dispatch consumes the complete original format.
- [x] Only the first byte is applied to `CSocket::codepage_`, matching the original call argument.

Remaining verification gates:

- [ ] Recover whether `init_codepage` affects a global codepage/conversion subsystem instead of per-socket state.
