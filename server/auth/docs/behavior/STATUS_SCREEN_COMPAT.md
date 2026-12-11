# Status Screen

`WinMain` opens the 80-column, 20-row status screen at `0x4030A2`. The Status menu command at `0x403405` kills timer 1, selects that screen, updates it immediately at `0x403415` and sets timer 1 for 3,000 ms at `0x403427`. The `WM_TIMER` branch at `0x4035C4` updates status only for timer 1. Log view cancels the timer, selects the log screen and invalidates the window.

`CStatus::Update` at `0x41D940` takes the screen lock, clears the buffer, adds these black rows in order, unlocks and invalidates with background erase.

| Row format | Counter source |
| --- | --- |
| ` Running Thread : %d` | IOCP workers executing a completion callback. The native loop increments at `0x40E6F7` and decrements at `0x40E719`. |
| ` Running DB Thread: %d` | In-flight SQL execution count from `CDB::s_nCount`. |
| ` Pending NM Auth Output : %d` | Pending bytes on the most recently initialized Netmarble socket. The count survives close and can still change on write completion. |
| ` Pending Output : %d` | Pending bytes on the most recently registered game or command socket, or zero when the registry is empty. |
| ` Pending Packet : %d` | Shared outstanding game and command packet count. |
| ` ====================` | Separator. |
| ` Total Max User: %d (%d)` | Peak total and paid user counts. |
| ` Total Current User: %d (%d)` | Current total and paid user counts. |

The leading space on each line is part of the original format. The renderer at `0x413C30` measures the selected font with `GetTextMetricsA`, draws rows with `TextOutA` at X 0, and advances by one font height. The rebuild uses that renderer for both normal paint and the fixture capture.

See [screen buffer boundaries](SCREEN_BUFFER_COMPAT.md) for the formatted width, rollover and viewport checks.

The [rebuilt GUI capture](../../tests/parity/status-screen-reference.json) records the eight GDI text draws with positions and colors. The fixture selects Status in the actual window, admits a user with a loopback relogin, checks that the count remains unchanged before the timer and observes both total counters increment at the refresh. It switches to Log, then selects Status again while a game and a command update are blocked on disposable SQL Server. The worker, DB and pending-packet rows report 2. Pending output and paid counts are zero in these captures.

## Paid User Counts

The peak row reads `CSocket::s_nMaxUser` and `CSocket::s_nMaxPayUser` at `0x41D9F4–0x41DA12`. The current row reads `CUser::Count()` and `CSocket::s_nPayUser` at `0x41DA15–0x41DA33`. Extended relogin increments paid users and updates the paid peak at `0x418F61–0x418F8E` after a new UID insert. Extended logout decrements the paid count for the stored user type at `0x418890–0x4188A3`. Game socket close calls ordinary `LogoutAll` at `0x416776`, which removes owned users and leaves the paid counter intact. See the [IDA instructions](../reverse/status-paid-users.json).

The Debug and Release Win32 `-VerifyPaidUserStatus` fixture uses a real loopback game listener with System mask `0x04` and records six enhanced metafiles from the hidden window's Status renderer. It checks both paid-user lines for text, black color, X 0 and placement on the seventh and eighth rows. Selecting Status shows both rows at `0 (0)`. They remain at `0 (0)` after two paid relogins and one free relogin, until timer 1 is dispatched. The refresh shows both rows at `3 (2)`. Resending the free UID with a paid type leaves both rows at `3 (2)`. Explicit paid logout shows current `2 (1)`, then game socket close shows current `0 (1)`. The peak stays at `3 (2)`. See [the fixture](../../tests/parity/verify-log-flush.ps1).

The Release runner previously received `Access is denied` at launch. All three modes launched and passed on rerun. A differential with a matching native executable remains open.

## Game and command pending output

`CServer::Add` passes the shared list sentinel to `CLink::Insert` at `0x413E1B`, which inserts the new socket immediately before the sentinel. `CServer::PendingWrite` starts with zero at `0x413F46`, walks from the oldest socket and replaces the return value at `0x413F81` on each iteration. `CStatus::Update` adds that result at `0x41D9BD`. When a socket is removed, the next refresh uses the last remaining socket. See the [registry and status instructions](../reverse/server-pending-output.json).

The Debug and Release Win32 `-VerifyPendingOutputStatus` fixture registers real game and command loopback clients in both orders and holds the only IOCP worker after their initial responses have drained. It queues 41 bytes on the earlier socket and verifies the Status row stays at zero while the newer socket is idle. It then queues 17 bytes on the newer socket, closes that socket and closes the earlier socket, observing 17, 41 and zero on successive refreshes. See [the fixture](../../tests/parity/verify-log-flush.ps1).

## Netmarble counters

`CStatus::Update` reads `CNMSocket::s_socket` through `CIOSocket::PendingWrite` at `0x41D991`. The getter at `0x414150` reads offset `0x68` regardless of the socket handle. The writer adds each buffer's byte length at `0x4131CF`, and the successful full-write callback subtracts that length at `0x40EE43`. Socket close and Netmarble Stop leave the field alone. Netmarble initialization resets it at `0x412C9F` before the next handshake. The receive job posted at `0x412E4C` runs `CNMSocket::Process` and releases its buffer without altering the game and command `Pending Packet` counter. See the [instruction spans and counter references](../reverse/netmarble-status-counters.json).

Native Start passes the replacement handle to the static socket at `0x412BCC`. Initialization clears pending output at `0x412C9F` and associates the handle at `0x412CF6`. The opcode 1001 handshake call at `0x412D55` increments that same socket's pending bytes at `0x4131CF` before `WSASend` at `0x413232`. Status reads the static socket at `0x41D98C` throughout this sequence.

The rebuild publishes its new socket for Status after a successful TCP connect and before IOCP association. The new socket starts with zero pending bytes, including when association fails. Status retains a reference through close so that a late completion can still update its count. The game login route checks that the socket is open. See [the reconnect fixture](PEER_DIAGNOSTICS_COMPAT.md#queued-retry-and-association-failure).

The Debug and Release transport unit test verifies that the closed peer survives the caller's final release and is destroyed when a replacement socket is published. [Unit test](../../tests/unit/ConfigTests.cpp)

The Debug and Release retry fixture also verifies that a refused TCP connection preserves the previous nonzero Status value and that game login returns result 9 during the refusal interval. The value resets when TCP connects on the next attempt.

The Debug and Release Win32 loopback fixture holds one IOCP worker after posting a Netmarble receive job, then queues three 256-byte writes. The Status menu shows one running worker, 768 pending output bytes and zero game or command packets. The timer refresh preserves 768 through close, then shows 512 after the late write completion. The replacement uses the normal TCP connector. A fixture callback refreshes Status just before Winsock submits the replacement handshake and observes 256 bytes, then 512 with a [game login queued behind it](NETMARBLE_TRANSPORT_COMPAT.md#game-login-during-replacement-handshake). After both sends complete the row shows zero. See `-VerifyNetmarbleStatus` in [the fixture](../../tests/parity/verify-log-flush.ps1).

The workspace PE's status routine around `0x41B92F` adds `Game Server connected` and `CmdSocket Size` before the separator. It shows `Total Max User`, `Today Max User` and `Current User` after the separator, with no paid counts in those format strings. The rebuild follows the active IDA rows. The exact screen dimensions and rendering on a runtime matching the active IDA image still need a screenshot comparison.
