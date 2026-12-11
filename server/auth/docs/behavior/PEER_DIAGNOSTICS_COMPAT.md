# Billing and Netmarble Connection Diagnostics

The active IDA connect, create and close paths use the following routes. The success messages use the configured address string and port.

| Event | Billing | Netmarble | Route |
| --- | --- | --- | --- |
| Connect succeeds | `Connected to <Billing> Server. (IP:%s, Port:%d)` at `0x403E55` | `Connected to <NETMARBLE> Auth Server. (IP:%s, Port:%d)` at `0x412D35` | Normal |
| Connect fails | `Can't connect to <Billing> Server` at `0x403CC8` | `Can't connect to <NETMARBLE> Auth Server` at `0x412BB9` | Error |
| Unexpected close | `Connection closed from <Billing> Server` at `0x403EC5` | `Connection closed from <NETMARBLE> Auth Server` at `0x412DB5` | Error |

The create callbacks log after posting the receive and before sending the handshake frames. The failure diagnostic runs before the failed socket is closed. Unexpected close logs before scheduling reconnect at 5,000 ms for Billing and 10,000 ms for Netmarble. Start is reused for retry, so a refused retry emits the same connect error. The stop checks at `0x403EB7` and `0x412DA7` suppress unexpected-close logging and retry during intentional shutdown.

The rebuild uses the connector for failure and unexpected-close diagnostics and logs success from the protocol-specific create callbacks. Configured connections go through the normal or error `CLog` file route. Test sockets created without a connector can exercise protocol framing independently.

The workspace PE uses the same error text. Its Billing success literal at `0x429840` appends ` from %s`. The Netmarble success literal at `0x42B0C4` has the same format as the active IDA image. See [CLog routing](CLOG_COMPAT.md) and [workspace PE provenance](../reverse/PACKED_STARTUP_EVIDENCE.md).

Run `tests/parity/compare-game-copy.ps1 -VerifyShutdown -VerifyPeerDiagnostics -Configuration Release` or select Debug. The fixture starts both loopback peers, records initial handshakes, then closes both accepted sockets and listeners. It flushes the error log until each peer has reported unexpected closure followed by a refused retry. It reopens both listeners on their original ports and reads the reconnect handshakes. After intentional shutdown, it verifies the four normal connection rows, exact error wording and absence of any additional unexpected-close errors. The [Release capture](../../tests/parity/peer-diagnostics-reference.json) preserves timestamps, assigned ports and the workspace-only Billing suffix.

## Intentional Stop

The native Billing Stop sets its stop flag and calls `closesocket` at `0x403D37`. The corresponding Netmarble call is at `0x412C19`. The calls use the existing socket options. Socket initialization sets the receive and send buffer sizes to zero, and the ordinary abortive `CIOSocket::Close` uses zero linger at `0x40EABC`. Each Stop sets the native socket handle to `INVALID_SOCKET` after close. The peer timer callbacks check their stop flags before starting another connection. See the [Stop, close, initialization and callback instructions](../reverse/peer-intentional-close.json).

The rebuilt connector marks the peer stopped, invalidates its timer generation and closes the handle without changing its linger options. It atomically invalidates the stored handle before the API call so an IOCP callback cannot close it twice. Connector detachment and release happen after the call, and pending completions retain their existing socket references. Default Windows linger permits close to finish in the background. See [Winsock closesocket behavior](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-closesocket).

The Debug and Release Win32 `-VerifyPeerFlags` loopback fixture parks the only IOCP worker and enqueues two writes on each peer. It reads the first Netmarble login request and first Billing `GAMEEND` before Stop. The two peers and a raw Winsock control all report `WSAECONNRESET` with the same zero buffer sizes, an outstanding receive and a send completion still queued. After resuming the worker, the fixture watches both listener ports for 10.5 seconds with the timer loop running and verifies no additional record, reconnect or unexpected-close diagnostic. A matching original executable is needed to compare the wire trace and concurrent handle transitions directly. See [the fixture](../../tests/parity/verify-log-flush.ps1).

## Queued retry and association failure

The Billing and Netmarble timer callbacks at `0x403E87` and `0x412D77` check the stop flag before calling Start. A retry queued before Stop can still reach its callback, which returns with the flag set. The rebuilt callback also rejects an old connector generation.

After TCP connect, native Billing and Netmarble call Initialize and return success at `0x403CE0` and `0x412BD1`, even if IOCP association fails. The shared routine emits `CreateIoCompletionPort: %d %x %x` to `ELOG` at `0x40F501`, closes at `0x40F50C`, and skips the create callback and handshake. The close callback writes the connection-closed row and schedules a retry. The timer treats the TCP Start as successful, so only the close callback schedules the next retry. See the [native retry and association instructions](../reverse/peer-retry-association.json).

Netmarble Start handles TCP refusal at `0x412BAF–0x412BC1` and `0x412BD8–0x412BE2`. It logs the connect failure, closes the candidate handle and returns zero. Only the successful branch reaches initialization at `0x412BCC`, where the new handle and pending-byte reset take effect. The timer schedules another retry at `0x412D93`. During the refusal interval the invalid static handle still selects game result 9 at `0x412E71–0x412E93`. See the [retry and association instructions](../reverse/peer-retry-association.json) and [login disassembly](../reverse/function-412e60-disasm.json).

The Debug and Release Win32 `-VerifyPeerRetryEdges` fixture drops both peers with Netmarble output outstanding and stops Billing after its retry is queued. A bound loopback socket refuses Netmarble's first timed retry. The fixture verifies the connect error, the unchanged nonzero pending-output value in Status, and exact game result 9 before and after refusal. It then starts listening and forces the next TCP connection's IOCP association to fail. Error 6, closure before the handshake and the reset to zero are verified. The following retry sends the handshake and carries a game login and its correlated reply while the Billing listener stays quiet. Matching original runtime traces remain open. See [the fixture](../../tests/parity/verify-log-flush.ps1).
