# Early startup

The matching image's CRT entry at `0x4A1A83` calls ANSI WinMain at `0x434600`. WinMain loads its title and class, opens a 200-column by 50-row log screen, creates the main window, and starts the worker with `_beginthreadex` at `0x4346A4`. The window stays up when the worker returns on a configuration error. Closing a window while the exception handler is disabled reaches `DestroyWindow` and then `PostQuitMessage(0)`.

The worker changes every backslash in the ANSI module path to a slash at `0x497C83`, appends it to `Global\`, and calls `CreateMutexA` at `0x435209`. After the last-error check, it logs `Server started` and requests Winsock 2.2. It opens the configuration once Winsock succeeds.

The nonzero last-error branch at `0x435225` logs `Another Server is running` at `0x435234` and returns before Winsock and configuration. The worker holds the mutex handle for the life of its process, including on duplicate rejection. Relevant instruction ranges at `0x4351C0`, `0x497C20`, `0x434600`, `0x432860` and `0x4355E0` match the fingerprinted Clean Repack PE. The duplicate message is informational and routes to the activity view.

The original's concurrent-launch fixture confirmed that working directories are independent of the mutex identity. A second launch at the same image path retained an idle `MainSvr` window and produced no disk logs. A different image path reached configuration concurrently. The rejected duplicate kept the mutex alive after the initial process closed, and the original path started again after all holders closed. All fixture instances exited normally through WM_CLOSE. The rebuilt implementation retains the handle until process teardown. Its concurrent-launch comparison remains pending.

The startup worker returns on configuration failure at the branch at `0x435297`. On success, the rebuild opens its completion port and attempts the DB connection. The running lifecycle and status screen have separate verification entries. Exception behavior remains open. [Startup I/O](IOCP_STARTUP.md) · [Parity checklist](../reverse/PARITY_CHECKLIST.md)

The rebuild uses a distinct administration window with a log header and system icon. It retains the main class, default caption, configurable caption, Exit, Flush and Add I/O Worker command IDs, and log severity colors. The original artwork, layout, accelerator table, and inactive menus remain outside the reconstructed interface.

## Operator Exit

The original's menu resource 109 uses command 105 for Exit and 32777 for stop. It has no Start or Restart command. The sole startup thread reference is in WinMain at `0x434693`.

Exit posts WM_CLOSE at `0x434A04`. The close handler checks whether startup enabled the exception handler and then opens the Yes, No, Cancel confirmation at `0x434DC2`. Cancel returns at `0x434DEF`. Yes posts command 32777 with a nonzero argument at `0x434DE1`. The stop thread posts WM_CLOSE after completion at `0x4355C8`. WinMain, WndProc, and the stop thread match their instruction bytes in the fingerprinted original PE.

The original fixture opened the confirmation through Exit, chose Cancel, and obtained a fresh client greeting while the existing window and peers remained available. It then chose Yes in a second confirmation. The idle client reset, Auth and DB received their close frames in order, and the process logged completion and exited with code 0.

No reaches `DestroyWindow` at `0x434DF5`. A separate original fixture exited with code 0 and closed both peer transports without the orderly stop frames or logs. The rebuild implements all three branches and awaits the runtime comparisons. A second close while stop is in progress remains outside these traces.

## Repeated Stop

Command 32777 disables the original's stop gate at `0x434A19`. Only the first successful call reaches the stop thread creation at `0x434A3A`. With a zero command argument, the stop thread leaves the window open.

The original loopback fixture posted Stop twice consecutively and once more after shutdown completed. The client reset, Auth and DB closed in order, and exactly one start and completion log pair appeared. The same window stayed open and subsequently exited normally on WM_CLOSE. The rebuild gates Stop with its atomic running state. The rebuilt trace remains pending.

## Configuration

At `0x40C5AD`, CConfig opens a relative ANSI filename in binary mode. `0x40BD40` tokenizes ASCII-style identifiers, equals, parentheses, punctuation, comments, and single or double quoted strings. Doubled closing quotes escape the corresponding quote. Newlines increment the line counter when consumed. `0x40C1F4` compares keys case-insensitively. `0x40C832` and `0x40C80C` report format and duplicate errors. A duplicate preserves the first value. `0x432410` calls base-zero `strtol` for scalar integer retrieval. Missing keys use their fallback, including zero or the empty string.

CMainConfig at `0x4328F0` reads `MainConfig.txt`. It defaults to twice the reported processor count for threads, 1000 max users, age 18, `.\Map`, loopback DB and Auth addresses, ports 30001/40001/50001, ODBC name `KAL`, item version 1, and `LanguageM_kr.txt`. Title updates to the configured text followed by ` on port %d` before opening the language file. Event and System tokens split on space and comma and use the low five bits of the x86 shift count. The timestamp comes from the running image's PE header at `0x40CA41`.

Language data is parsed in text mode. `0x432D75` scans an integer and the following text through newline. The scan counts attempts, accepts EOF after an incomplete tail, and aborts on a non-EOF parse failure or duplicate index. The rebuild uses dynamic buffers for representable text and titles. Input beyond the original fixed buffers and nested empty-list semantics remain outside the verified cases.

## Logs

At `0x432874`, severity 0 adds a blue screen line only. Severity 1 is black and appends to `Log\YYMMDD.log`. Severity 2 is red and appends to `Log\YYMMDD.err.log`. The tables are at `0x4D62A0`. Files use local `YY/MM/DD HH:MM:SS ` followed by the message and CRLF, as seen at `0x43274F`. Each file opens lazily for append and retries at the next local-day threshold calculated as midnight plus 86,400 seconds. The caller supplies the Log directory. `0x432800` flushes opened streams, triggered by the flush command or message-loop exit.

The original CRT wrapper at `0x49FD19` passes share mode `0x40` to `_fsopen`. A separate process can read the file while the server holds it open.
