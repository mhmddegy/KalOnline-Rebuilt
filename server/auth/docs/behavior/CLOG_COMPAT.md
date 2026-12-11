# CLog Compatibility

The active IDA `CLog::AddV` at `0x410820` formats the message before taking the log screen lock. It writes the message and color to the log screen under that same lock, then writes the file row for severity 1 or 2. After releasing the lock, it invalidates the window with background erase only when the log screen is selected. `WinMain` at `0x403094` opens that screen at 200 columns by 50 rows. See the [IDA disassembly](../reverse/CLOG_DISASSEMBLY.md).

| Entry point | Type | Screen COLORREF | File |
| --- | ---: | --- | --- |
| `LOG_INFO` at `0x410B10` | 0 | `0x00FF0000` | Screen only |
| `LOG_NORMAL` at `0x410B40` | 1 | `0x00000000` | `AuL\YYMMDD.log` |
| `LOG_ERR` at `0x410B70` | 2 | `0x000000FF` | `AuL\YYMMDD.err.log` |

File rows are local time followed by the message, in the exact format `%02d/%02d/%02d %02d:%02d:%02d %s\r\n`. The year is the CRT year modulo 100. The logger opens each file lazily in binary append mode and uses separate rotation deadlines for normal and error streams. On first use or at its deadline, the stream is closed and the next deadline is set to local midnight plus 86,400 seconds. Direct `fopen` leaves directory creation to the environment. A failed open keeps that severity's computed deadline. `CLog::Flush` at `0x410AB0` takes the same lock and flushes each open stream. The Log Flush command at `0x40351F` selects the log screen, flushes and adds the screen-only `Log Flushed` message.

The [Win32 menu fixture](../../tests/parity/verify-log-flush.ps1) sends the Status and Log Flush commands to the rebuilt window procedure. It verifies that refresh timer 1 is active on Status and canceled by Log Flush, and that Log becomes the active view. Both file rows are buffered before the command and readable immediately afterward while the process is alive. The last screen row is blue `Log Flushed`. Neither file contains that text. The fixture reads the screen buffer directly without capturing a window image.

The rebuild routes `Server started`, `Config is invalid`, Winsock and DB startup failure messages, and the ready message through the logger. The ready path flushes at the point shown at `0x4038C5`. The original used an unbounded formatter into a 1,024-byte stack buffer. The rebuild bounds formatting to that buffer. Local GDI verification covers the full 200-byte screen width, severity colors and an error row longer than the screen width. Date rollover at daylight-saving transitions and the remaining callers still need differential checks. See [screen buffer boundaries](SCREEN_BUFFER_COMPAT.md).

Shutdown at `0x4038F8` logs its start before listener teardown. The completion format at `0x40395A` includes the peak user count, and the call at `0x403962` flushes it before a requested window close. The rebuilt GUI logs and flushes these rows around its existing teardown. Both executables flush the completion row while the application window remains open after the Shutdown menu command with a zero parameter. See [lifecycle evidence](../reverse/STARTUP_SHUTDOWN.md) and the [shutdown capture](../../tests/parity/shutdown-reference.json).

The parser errors at `0x408D60` and ODBC errors at `0x4096A0`, `0x409AA0`, `0x409D30`, `0x409E80` and `0x40A070` use `LOG_ERR`. The rebuild sends these messages through the daily error route. SQL statement text, SQLSTATE, provider text, the numeric fallback and the disconnect notification keep their existing conditions. A console fixture can exercise file logging with an unopened GUI screen.

`CCmdSocket::OnCreate` at `0x4065B0` enrolls the socket and posts its read before logging `new command connection %s`. When the peer fails the subnet check, it logs `IP %s is restricted` before closing. `OnClose` at `0x4067A0` removes the socket from the registry, then logs `close command connection %s`. All three go to `LOG_NORMAL`. The rebuild formats the same IPv4 address with `InetNtopA` and keeps the native operation order. See the [create disassembly](../reverse/function-4065b0-disasm.json) and [close disassembly](../reverse/function-4067a0-disasm.json).

The game callback logs `new connection %s` at `0x4164F4` and `IP %s is restricted` at `0x4165A5` before closing a rejected socket. At `0x416791` it logs `close connection %s` after registry removal and logout. The rebuild now writes those same normal rows. See the [mixed-subnet backlog fixture](IO_SERVER_COMPAT.md#mixed-subnet-backlog).

Billing and Netmarble use normal rows for connection and reconnect, and error rows for refusal and unexpected close. A controlled stop suppresses the close errors for both. See [peer connection diagnostics](PEER_DIAGNOSTICS_COMPAT.md).

## Runtime evidence

With a disposable SQL Server database and a precreated `Log` directory, the packed workspace EXE wrote the same date and CRLF format to `Log\YYMMDD.log` and `Log\YYMMDD.err.log`. This build uses the normal path at `0x42B010` and error path at `0x42AFF4`. Its ready message differs from the active IDA version. Running the `SetTypeAndPermit` scenario through Type 256 and invoking Log Flush on the packed process produced a normal file with `Server started`, the ready message and `new command connection 127.0.0.1`. The error file contained the SQL statement and SQLSTATE `22003` with the integrated ODBC provider's overflow diagnostic. Log Flush appeared only on the screen route in the static evidence and was absent from both files.

The rebuilt disposable ODBC run emitted the same overflow statement, SQLSTATE and provider message after aligning the timestamps and synthetic account IDs. Both full local test runs also produced the restricted-peer connect, restriction and close messages in order, and duplicate-key and invalid-format diagnostics in the error file.

Run `tests/parity/verify-startup-logging.ps1 -Configuration Release` or select Debug to exercise the rebuilt application in a new temporary directory with an `AuL` folder and no `AuthConfig.txt`. The script invokes the actual Log Flush menu command while the process is running. It checks the exact normal and error rows, including parser file-open failure before `Config is invalid`, and verifies the filename dates and lack of an extra file row for `Log Flushed`. Run `tests/parity/run-command-odbc.ps1` to verify command connect and close in the normal file and the Type overflow with SQLSTATE `22003` in the error file. Both configurations pass. An original runtime matching the active IDA image is still required for an `AuL` differential. Screen paint and active-screen invalidation also need runtime comparison.
