# CIOException Compatibility

Source evidence:

- `CIOException::Open`: `0x40a320`
- `CIOException::Enable`: `0x40a3b0`
- `CIOException::Disable`: `0x40a3d0`
- `CIOException::IsEnable`: `0x40a3f0`
- `CIOException::SendMail`: `0x40a400`
- `sendMail`: `0x408630`
- `sendMail_0`: `0x4087a0`
- `CIOException::DumpStack`: `0x40a440`
- `ImageHelpStackWalk(HANDLE)`: `0x40a620`
- `ImageHelpStackWalk(CONTEXT*)`: `0x409ad0`
- `CIOException::CInit::CInit`: `0x408500`
- `cleanup`: `0x40aa60`
- `cleanup_0`: `0x40aa70`
- `ELOG`: `0x40a020`
- `EBREAK`: `0x40a280`
- `EBreak`: `0x40a2b0`
- `SecurityHandler`: `0x4085f0`
- `RecordExceptionInfo`: `0x409f80`
- startup worker: `0x406b90`
- `WndProc`: `0x406770`

## Recovered Original Shape

- Startup calls `CIOException::Disable()` before singleton/startup checks.
- `CIOException::Open(szMailServer, szMailFrom, szMailTo)` stores mail endpoint pointers when `szMailServer` is non-empty; otherwise all three globals are nulled.
- `Open` attempts `CreateFileA(body, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr)` and calls `CIOException::SendMail()` when that file exists.
- `CIOException::CInit` initializes the critical section, builds exception report/dump paths beside the module, stores the process start time, installs `RecordExceptionInfo`, and installs the security-error handler.
- `RecordExceptionInfo` only runs report/mail generation when `g_nEnable` is nonzero, skips exception code `0xE06D7361`, only generates once via `BeenHere`, and delegates to the previous top-level exception filter when one exists.
- `ELOG(format, ...)` only writes when `g_nEnable` is nonzero, enters the exception critical section, opens temporary `Exception.txt` with `GENERIC_READ | GENERIC_WRITE`, appends `[%x %04d/%02d/%02d %02d:%02d:%02d]: `, formats up to 1024 bytes, converts `\n` to `\r\n`, and closes/unlocks.
- `EBREAK()` runs only when `g_nEnable` is nonzero and `InterlockedExchange(&Target, 0)` returns nonzero; it writes `EASSERT\n`, generates a current-context report with a blank `======================= ` target suffix, sends/moves the report, and unlocks.
- `SecurityHandler()` writes `Buffer Overrun\n`, then when enabled generates/sends the current-context report and exits the process with code `1`.
- `Enable()` is `InterlockedExchange(&g_nEnable, 1) == 0`.
- `Disable()` is `InterlockedExchange(&g_nEnable, 0)`.
- `IsEnable()` returns `g_nEnable`.
- `WndProc` command `0x8009` starts shutdown only when `Disable()` returns nonzero.
- `WndProc` command `0x800A` logs `Exception test started`, updates the window, calls `TestException()`, then logs `Exception test completed`. `TestException()` emits `ELOG("Exception Test\n")`, writes through address `0`, and the original exception filter returns `EXCEPTION_EXECUTE_HANDLER` so the menu flow continues after report/dump generation.
- `WndProc` command `0x800B` logs `Stack dump started`, updates the window, calls `CIOSocket::DumpStack()`, then logs `Stack dump completed`.
- `CIOSocket::DumpStack()` calls `CIOException::DumpStack(nThread, g_hThread, g_nThreadId)` and then `CIOException::SendMail()`.
- Runtime evidence from `DBServer - 2.exe` shows debug exception output under `Exception\YYMMDD.HHMMSS.dbg.txt` and `Exception\YYMMDD.HHMMSS.dbg.dmp`. The text report starts with `Exception Test`, then `======================= first excpetion`.
- Original report generation writes temporary `Exception.txt` / `Exception.dmp` beside the executable, then `sendMail()` optionally sends the text body by SMTP and moves the files to `Exception\YYMMDD.HHMMSS.dbg.txt` / `.dbg.dmp`.
- `CIOException::DumpStack` opens the temporary report body, appends the recovered dump header string, writes the original start-time row, emits `Call Stack Information %d (%x):` rows for IO worker threads, suspends each thread for a context/register/stack/call-stack walk, creates the temporary minidump, and then `SendMail()` moves both files to the timestamped `Exception` directory.
- Runtime stack-dump comparison against `DBServer - 2.exe` shows `RecordModuleList` emits the main module row as `%s, loaded at 0x%08x - %02d/%02d/%02d %02d:%02d:%02d (KR)` after the `Module list:` header.

## Rebuilt State

- Added a `CIOException` compatibility surface with the recovered enable/disable/is-enabled interlocked semantics.
- `CrashDump::Install` now initializes recovered temporary exception paths, final `Exception` directory paths, the process start time, and the exception filter.
- The rebuild installs the original security-handler body on the modern v145 CRT invalid-parameter hook because the old `_set_security_error_handler` API used by the original target is not exposed by the current toolset headers.
- Startup now disables first, opens mail exception state from `DBConfig.txt` mail values, flushes the ready log, and enables only after server-ready logging.
- GUI shutdown command `0x8009` now gates on `CIOException::Disable()` instead of a local compatibility interlocked guard.
- `Open` preserves endpoint state, checks the recovered `Exception.txt` path, and calls `SendMail()` when a stale temporary body exists.
- `SendMail()` now follows the recovered `cleanup()` / SMTP / move / delete / `cleanup_0()` shape. The SMTP path preserves the original `HELO www.inixsoft.com`, `MAIL From`, comma-separated `RCPT To`, `DATA`, `From`, `Subject: Exception (a.b.c.d)`, report-body streaming, terminator, and `QUIT` order.
- `TestException()` now routes the `Exception Test` first line through `CIOException::ELog("Exception Test\n")`; `GenerateExceptionReport` appends only the recovered `======================= first excpetion` and report body.
- `_vsnprintf` overflow in `CDB` formatting now calls the recovered `EBREAK`/`EASSERT` report path instead of the rebuild-only `DebugBreak()`.
- Stack dump output now preserves original moving `PrintStack` cursor behavior so call-stack frames do not reprint already-dumped stack ranges, and it suppresses rebuilt PDB source/symbol lines for the main module to match the symbol-less original runtime report.
- Debug menu exception/stack commands now call the recovered helper chain from `WndProc` instead of only printing compatibility log text. The exception test preserves the intentional null write inside a caught SEH path, writes temporary `Exception.txt` / `Exception.dmp`, moves them to timestamped `.dbg.txt` / `.dbg.dmp` files under `Exception`, and returns to log completion. The `.dbg.txt` report now emits the recovered `GenerateExceptionReport` sections: start time, system info, exception description, access-violation detail, register rows, bytes at EIP, stack dump, call stack, module list, and final source marker.

## Remaining Verification Gates

- Runtime-compare the rebuilt `ELOG`, `EBREAK`, security-handler, symbol/source rows, and SMTP side effects before marking exception/crash mail 1:1.
- Confirm whether the original keeps raw `std::string::c_str()` pointers or copies endpoint strings in all lifetime paths.
