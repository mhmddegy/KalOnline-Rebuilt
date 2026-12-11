# Operator stack diagnostics

## Original control and artifacts

The operator command is `WM_COMMAND` value `0x800B`. At `0x434AF5`, the window procedure stops the status timer and selects the activity log. It reports “Stack dump started” and updates the window before invoking `CIOSocket::DumpStack` at `0x434B1C`. The command reports “Stack dump completed” at `0x434B26`.

`CIOSocket::DumpStack` sends the current I/O worker count, handles and IDs to `CIOException::DumpStack` at `0x423F47`. The report starts with the initiating thread ID and local timestamp. It records the application start time at `0x42304C` and writes one indexed worker heading at `0x4230C2` in worker order. The original invokes the symbol-assisted stack walker at `0x4230D8`, records modules at `0x4230E6`, and calls `CreateMiniDump` at `0x42310C`. The writer calls `MiniDumpWriteDump` for its own process with `MiniDumpNormal` and a null exception parameter for this command.

The initialization at `0x420FF0` derives `Exception.txt` and `Exception.dmp` beside the executable. The archive routine at `0x421140` moves those files to the executable's `Exception` subdirectory with a common `YYMMDD.HHMMSS.dbg` basename. It skips SMTP when the mail server is empty. The original PE has no `CreateDirectoryA` or `CreateDirectoryW` import. Archive-directory absence has no matching-original runtime trace yet.

The confirmed Clean Repack executable, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`, matches the active IDB at `0x434AF5–0x434B2A`, `0x423F30–0x423F55`, `0x422F50–0x423126`, `0x423130–0x42354B`, `0x421F30–0x421FD5`, `0x420FF0–0x421098`, and `0x421140–0x4212A0`. The module-list helper at `0x421FE0–0x42214D` also matches. It records the executable's path, loaded base, and PE timestamp in Korean standard time. The comparison read the PE sections on disk.

## Rebuilt local diagnostics

The writer captures the current process and accepts a snapshot of its I/O worker handles and IDs. It suspends a worker only long enough to get its x86 context, then resumes the worker before capturing the minidump or writing stack addresses. The text includes the instruction pointer and up to 31 subsequent frame-pointer addresses, followed by the executable module row. Workers can continue to execute during stack reads, and optimized code can omit frame pointers, so the address list is best effort. Symbol resolution, SMTP, and automatic exception reporting remain open. [Microsoft Win32 minidump API](https://learn.microsoft.com/en-us/windows/win32/api/minidumpapiset/nf-minidumpapiset-minidumpwritedump)

The rebuild requires an existing `Exception` directory and writes directly to the timestamped archive names. File creation preserves a previous archive with the same second. A failed capture rolls back only files created by its own open handles. The two files share one local-time basename.

Both native Win32 harnesses verified the archived report and minidump, two worker headings, executable module row, and continued dispatch from both workers. They also checked missing-directory behavior and preservation of an unrelated archive file. The isolated original passed the operator-command trace during a pending loopback DB startup read, producing the named pair with two worker headings, the module row and a valid minidump signature. The rebuilt GUI comparison remains pending until the application links. [Parity procedure](../../tests/parity/README.md#operator-stack-dump)
