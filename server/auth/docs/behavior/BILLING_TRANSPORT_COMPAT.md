# Billing Frame Transport

## Workspace PE Comparison

The [held-audit replay](../../tests/parity/billing-shutdown-reference.json) uses disposable SQL Server and loopback Billing and Netmarble peers. Both builds complete Netmarble 1001/1053/1054 and send Billing startup opcodes 12 and 4. The login request and success reply between Auth and Billing use opcode 1 in the workspace PE and opcode 8 in the active IDA build. In the unpacked workspace image, the call at `0x405330` passes 1 to the writer, and slot 0 of the table at `0x40562D` dispatches incoming opcode 1. Both admit synthetic UID 8001. The workspace EXE returns a 22-byte game reply with an extra zero byte at the end for this fixture. The rebuild returns the 21-byte active IDA `ddbbdd` reply.

With the login audit held, both executables commit the same logout row. The rebuild sends Billing opcode 2 with the admitted account and session. The workspace EXE sends no game-end frame in the observed interval, then sends opcode 4 when asked to shut down and closes about five seconds later. The rebuild closes with no additional Billing frame. Both finish the held login audit after the fixture releases it and retain identical SQL row values. See [shutdown evidence](../reverse/STARTUP_SHUTDOWN.md#pending-netmarble-and-billing-work).

## Active IDA Transport

Billing connection, refusal and unexpected-close diagnostics use the recovered `CLog` routes. See [peer diagnostic text and ordering](PEER_DIAGNOSTICS_COMPAT.md).

The live IDA type export for `BILLINGPACKET` and `CBillingSocket::OnRead` at `0x403EE0` establish a fixed 196-byte record. The receive loop defers each complete record and retains any partial tail. Each job retains the receive buffer and posts the record's address as the completion value. The job calls the static dispatcher and releases the buffer, then returns to the spin-locked free list. The 20-byte job uses the same pointer slot for the active buffer and free-list link. Pool teardown deletes the cached jobs. See the [receive-pool routines](../reverse/billing-receive-pool.json).

The rebuild closes the receive socket if allocating or posting a job fails and releases the buffer reference on a failed post. The native receive loop does not check either result. The rebuilt fixture forces closure after scheduling two complete replies on a single IOCP worker, observes peer EOF, and verifies that both jobs still consume their pending accounts. Original runtime behavior during shutdown with queued replies remains open.

The native create callback at `0x403E30` starts receiving, then writes opcode 12 followed by opcode 4. Both writes zero the record, store the opcode in network byte order at offset 0, write `kal` at offset `0x08`, and store BillingGameNo in network byte order at `0xAC`. See `0x404528` and `0x40460C`.

The login request call at `0x4042C7` sends opcode 8. Its write branch at `0x4046BE` writes the session at `0x28` (32 bytes), BillingCCode at `0x48` (4 bytes), the signed UID as decimal text at `0x4C`, the account at `0x60`, dotted-decimal IPv4 at `0x88`, and BillingGameNo at `0xAC`. Fixed-width session and country fields may fill the entire field. The rebuild checks that account and IP strings fit their fields. The original copies them without explicit length checks.

The dispatcher at `0x404380` decodes the opcode in network byte order. Opcodes 3, 5 and 6 have no state change in that dispatcher. Opcode 8 decodes the signed result at offset 4 and looks up the pending entry by the account at offset `0x60`. It removes the entry before checking the result. A nonzero result is silent. A zero result resolves the game socket by the stored socket ID and calls `CSocket::OnBillingLogin` at `0x417FE0`. Unmatched replies and replies for closed game sockets are discarded. The rebuild also discards an account field without a terminator.

The [dispatcher default at `0x4044CB`](../reverse/function-404380-disasm.json) calls `LOG_ERR` with `invalid packet type at CBillingSocket::Process Type(%d)` and the decoded opcode as a signed integer. The rebuilt Debug and Release Win32 loopback fixtures send opcodes 3 through 7 and opcode 9 before an opcode 8 rejection. Both verify dispatcher rows for 4, 7 and 9 in that order, no writer diagnostic, and a single retried request after the rejection consumes the pending entry.

Ordinary `CSocket::Logout` at `0x418434` sends opcode 2 for a matching user with System bits `0x08` and `0x80` set. The write fills session, country, account, IPv4 and game number at the same offsets as opcode 8. User number and all other fields remain zero.

### Writer reachability

The active IDA image has four references to the static writer at `0x404500`, all direct calls. The two startup calls pass 12 and 4, the login request passes 8, and the logout call passes 2. The scan for either writer's absolute address found no stored address to supply an indirect call. The transport overload at `0x4047E0` has one reference, from the successful encoding path at `0x4047B3`. See the [call instructions, references and jump-table bytes](../reverse/billing-writer-reachability.json).

Opcode 6 at `0x40463B` would encode the network-order result, session, account and IPv4. The writer default at `0x404774` would release the buffer and log the unsupported opcode without submitting a record. Both branches have zero statically identified application callers. In the receive table, opcode 6 jumps directly to the epilogue at `0x4044DC`, and unsupported opcodes take the receive diagnostic. The opcode 8 receive branch calls the game login completion, whose game writes use the separate Auth protocol. The rebuild exposes the four observed Billing send operations. Native matching-runtime comparison of those operations remains open.

The [ordinary logout routine at `0x418310`](../reverse/function-418310-disasm.json) writes database log category 8, subtype 1 at `0x41835F` before looking up the active user. The audit uses the request's IPv4, port, elapsed time and logout reason. When both the client ID and owning game socket match, the stored user's Type bit `0x08` enables `LOG_NORMAL("[Logout] UID:%d, Time:%d, Server:%d")` at `0x4183F2`. `GAMEEND` uses the stored account, session and login IPv4 and follows the text row when enabled. The caller passes an extra `HO` argument, which the opcode 2 writer never reads.

The rebuilt loopback fixture substitutes for ODBC and verifies audit arguments and timing for both matched and mismatched requests. Wrong owner and wrong client ID leave the user active without a text row or `GAMEEND`. A matching ordinary logout writes one text row for Type bit `0x08`. With that Type bit clear, it still sends the byte-exact `GAMEEND`. Extended logout sends neither. The original runtime comparison remains open.

The [Billing send queue at `0x4047E0`](../reverse/function-4047e0-disasm.json) adds each buffer's size to pending bytes under the socket lock. It submits the first buffer immediately and appends every subsequent buffer intact. A synchronous submission error retains the queue and drops the posting reference. It logs `CBillingSocket::Write %x(%x) err=%d` except for the pending result and Winsock errors 10038, 10054 and 10053. The Billing vtable at `0x42D908` points to `CIOSocket::OnIOCallback` at `0x40EB60`, so completion and follow-up submission use the shared callback path.

The rebuilt loopback fixture queues three 196-byte login records at the first completion, verifies FIFO delivery and separate completions, checks pending bytes fall from 588 to zero in 196-byte steps, and observes peer EOF after graceful closure. A separate unconnected socket verifies the Billing error row and retained pending bytes after a synchronous submission failure.

The transport loopback tests compare all bytes of both startup records, an opcode 8 request and the opcode 2 logout. They cover fragmented and coalesced replies, a negative result, initial refusal and five-second reconnect. The application starts Billing before Netmarble with System bits `0x08` and `0x80`. Concurrent close under a queued send and original runtime comparisons remain open.

## Netmarble Billing Login

- The Netmarble success dispatcher selects Billing for System bit `0x80`. At `0x404043` an unavailable peer gives game result 9 before opening the DB statement. The DB path at `0x404075` binds a long age, then UID and Type in order. It retries the account select after a successful insert. DB failure gives result 0, below-cutoff age gives 7, and Type bit `0x02` gives 5. These Billing replies carry zero UID, including the blocked-account case at `0x40417C`. The [insert-failure branch at `0x404323`](../reverse/function-404020-disasm.json) logs `OnLoginNM() Can't insert for a duplicate ID. (%s)` before replying with result zero.
- The entry carries game socket ID, client ID, UID, peer IPv4, port and account Type.
- [`0x417FE0`](../reverse/function-417fe0-disasm.json) admits the user with the reply's account and session. The original user constructor at `0x415C50` uses a 13-byte account and a 32-byte session plus terminator. The rebuild bounds the account copy to 12 characters. A duplicate active UID evicts the old user, logs the duplicate at `0x41815F`, and queues opcode 4 to the displaced client before result 4 to the current client. It uses the same `inet_ntoa` conversion order as local Netmarble. A successful insert sends result 1 at `0x4182A1`, writes the screen-only admission row at `0x4182C0`, then writes database log category 8, subtype 0, with host-order IPv4, port and Type.
- The loopback test covers the Netmarble-to-Billing handoff, unavailable peer, blocked/underage/failed DB replies, silent pending duplicate and Billing rejection, retry, successful admission, and duplicate eviction. It substitutes the DB outcome. Compare the real ODBC flow using the disposable fixture procedure.

The focused loopback fixture with substituted lookups verifies that audit follows game reply submission, and checks the kick, duplicate result and normal-log rows. The [disposable ODBC mode](../../tests/parity/verify-billing-pending.ps1) confirms the Billing request contains the UID assigned during account insertion and reselect. It verifies a successful peer reply produces the expected game admission and persisted audit. An unavailable peer, blocked and underage accounts, and a SQL-rejected insert produce the expected game replies. Matching original SQL and rendered admission text remain open.

### Reply Timing During a Held Billing Audit

The active IDA image submits the game reply at `0x4182A1` and calls `LOG_DB` at `0x4182EE`. Debug and Release Win32 `-VerifyNetmarbleAccountsOdbc` hold the insert for the synthetic Billing admission on a SQL Server application lock. The fixture confirms the wait through SQL Server request and lock metadata, reads the exact 21-byte success reply on the game connection and confirms the audit is still waiting. It then releases the lock and checks the committed row with the other admission audits. Matching-original runtime timing remains open. See the [IDA completion instructions](../reverse/function-417fe0-disasm.json) and the [disposable fixture](../../tests/parity/verify-billing-pending.ps1).

Pending accounts now live in one process-wide map, and startup schedules the five-second sweep when both Billing System bits are set. The [loopback fixture](../../tests/parity/verify-billing-pending.ps1) uses two Billing sockets to verify that peer replacement preserves a pending account and that a rejection on the second socket consumes it. With known fixture deadlines, it also verifies expiry on the first and second sweeps.

The active IDA insertion leaves `m_dwTick` unwritten. The rebuild marks that deadline as unknown and retains those entries through sweeps until a matching reply or process teardown. The packed workspace PE uses a global UID-keyed map and writes a 30-second deadline. Native expiry on fresh and reused allocations remains unverified. See the [expiry evidence](../reverse/BILLING_EXPIRY_EVIDENCE.md).

### Pending account keys

The native tree uses `StrCmp::operator()` at `0x404C60`, which returns `strcmp(a, b) < 0`. Both insertion and reply lookup compare account bytes case-sensitively and stop at the first NUL. At `0x404222` an exact duplicate keeps the existing record. The branch at `0x4042D3` releases the lock and frees the rejected record without sending a Billing request or game reply. The receiver looks up the packet account at offset `0x60` through `0x404407` and erases a matching record before checking the result. See the [key comparison, insertion and lookup instructions](../reverse/billing-pending-account-keys.json).

The native pair constructor copies the account pointer at `0x40560F`. The caller at `0x413052` takes that pointer from the Netmarble packet's `USERINFO`. The rebuilt map owns a string copy of the account. Native key lifetime during receive-buffer reuse remains open for runtime comparison.

The [rebuilt loopback fixture](../../tests/parity/verify-billing-pending.ps1) submits two accounts that differ only by case, then repeats the first spelling with a different client ID and UID. In Debug and Release Win32 it verifies distinct Billing requests, a silent exact duplicate, a silent unmatched spelling, and game replies for the original client IDs and UIDs. It also checks that a byte after the account terminator has no effect on matching.

### Session creation and rollback

`CBillingSocket::CreateSession` at `0x403F70` rejects a negative `CoCreateGuid` result and requires `StringFromGUID2` to return 39. It scans to the wide NUL, keeps characters accepted by `iswalnum`, converts each through `wctomb` and writes the session terminator at offset `0x20`. The opcode 8 request carries the 32 hexadecimal bytes in its fixed-width session field. See the [session instructions](../reverse/billing-session-creation.json).

The account enters the pending map before session creation. A failure erases the inserted entry at `0x404250`, releases the lock at `0x40425A` and submits an `A2S_LOGIN` reply at `0x404278`. The `ddbbdd` payload contains the original client ID followed by zero UID, result, type, expiry and company. The writer is reached only after session creation succeeds.

The [Debug and Release Win32 loopback fixture](../../tests/parity/verify-billing-pending.ps1) substitutes the two Windows calls in the fixture build. It verifies both failure replies byte for byte, no Billing request, and removal of the pending record. A retry of the same account uses a fixed GUID and the real Windows formatter, checks all 32 session bytes, and completes game login. The active-IDA runtime comparison remains open.
