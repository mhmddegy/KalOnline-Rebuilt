# CDB Statement And Binding Compatibility

Source evidence:

- IDA reference target: `DBSvrT.exe` (`<local-idb-path>`)
- `CDB::CDB`: `0x4026c0`
- `CDB::~CDB`: `0x4026f0`
- `CDBConnect::Alloc`: `0x402dd0`
- `CDBConnect::Free`: `0x402e90`
- `CDBConnect::CDBConnect`: `0x402ed0`
- `CDB::Execute`: `0x402730`
- `CDB::ExecuteInsertUnique`: `0x402960`
- `CDB::ExecuteNoData`: `0x402b20`
- `CDB::Fetch`: `0x402ce0`
- `CDB::Reset`: `0x402da0`
- `CDB::Bind(unsigned char*)`: `0x41b170`
- `CDB::Bind(int*)`: `0x41b1c0`
- `CDB::Bind(char*, int)`: `0x41b260`
- `CDB::BindCol`: `0x41b2b0`
- `CDB::BindParam`: `0x41b310`
- `CDB::Bind(unsigned short*)`: `0x41b390`
- `LOG_NORMAL`: `0x40dcb0`
- `LOG_ERR`: `0x40dce0`

## Recovered Original Shape

- `CDB::CDB` obtains a `CDBConnect` via `CDBConnect::Alloc`, copies `m_hStmt` from it, and initializes `m_nBind` to `0`.
- `CDB::~CDB` calls `SQLFreeStmt(m_hStmt, 2)`, `SQLFreeStmt(m_hStmt, 0)`, `SQLFreeStmt(m_hStmt, 3)`, then frees the owning `CDBConnect`.
- `CDBConnect::Alloc` enters `g_lock`, pops the global `g_pool` free-list when available, otherwise allocates `0xC` bytes and constructs a new `CDBConnect`.
- `CDBConnect::Free` enters `g_lock`, pushes `this` onto `g_pool`, then leaves the lock.
- `CDBConnect::CDBConnect` initializes `m_hDBC` and `m_hStmt` to null, allocates an ODBC connection handle from global `EnvironmentHandle`, calls `SQLConnect` using global `Destination`, `UserName`, and `buf`, then allocates one statement handle from the connected `m_hDBC`.
- On `SQLConnect` failure, `CDBConnect::CDBConnect` logs `Can't connect to SQL` and posts command `0x8009` to the main window.
- On statement allocation failure, `CDBConnect::CDBConnect` logs `Can't Allocate SQL Stmt Handle`.
- `CDB::Reset` calls `SQLFreeStmt(m_hStmt, 2)`, `SQLFreeStmt(m_hStmt, 0)`, then resets `m_nBind` to `0`.
- `CDB::BindCol` increments `m_nBind` and calls `SQLBindCol(m_hStmt, m_nBind, nType, pValue, nLength, pnInd)`.
- `CDB::BindParam` directly calls `SQLBindParameter(m_hStmt, ipar, fParamType, fCType, fSqlType, cbColDef, ibScale, rgbValue, cbValueMax, pcbValue)`.
- `CDB::Execute`, `CDB::ExecuteNoData`, and `CDB::ExecuteInsertUnique` use `_vsnprintf` into a 1024-byte statement buffer and call `SQLExecDirect` with the formatted text length.
- If `_vsnprintf` returns `-1`, `CDB::Execute` calls `EBREAK()` and returns false without executing SQL.
- `CDB::ExecuteNoData` treats `SQL_NO_DATA` (`100`) as false without logging it as an error.
- `CDB::ExecuteInsertUnique` returns `1` for SQLSTATE `23000`, `0` for success, and `-1` for other errors.
- `CDBConfig::Open` reads `SqlTick` into `dword_43C0A0` with default `5000` at `0x4031ff`.
- `LOG_NORMAL(format, ...)` calls `CLog::AddV(1, format, va)`.
- `LOG_ERR(format, ...)` calls `CLog::AddV(2, format, va)`.

## Recovered CDB Diagnostics

- `CDB::Execute`, `CDB::ExecuteNoData`, and `CDB::ExecuteInsertUnique` measure `SQLExecDirect` duration with `GetTickCount`.
- When elapsed time is greater than `dword_43C0A0`, they log `SQLExecDirect() delayed(%d). '%s'` through `LOG_NORMAL`.
- If `SQLGetDiagRec` fails after an execute error, they log `SQL:%s:%d` through `LOG_ERR`, with SQL text and `SQLRETURN`.
- If `SQLGetDiagRec` succeeds after an execute error, they log `SQL:%s:%s:%s`, with SQL text, SQLSTATE, and diagnostic message.
- On SQLSTATE `08S01`, they additionally log `SQL Disconnected` and post `WM_COMMAND` `0x8009` to the main window.
- `CDB::ExecuteInsertUnique` returns `1` immediately for SQLSTATE `23000` and does not log the duplicate-key diagnostic on that branch.
- `CDB::Fetch` returns true for `SQL_SUCCESS` and `SQL_SUCCESS_WITH_INFO`, false for `SQL_NO_DATA`, and on other failures logs `SQL Fetch Error:%s:%s` when `SQLGetDiagRec` succeeds.

## Rebuilt State

- The rebuild now keeps the ODBC environment, DSN, user, and password as shared process state after `CDB::Open`, matching the original global `EnvironmentHandle`, `Destination`, `UserName`, and password-buffer shape.
- `CDB` instances acquire a `CDBConnect`-shaped connection record from a process-local free list and return it on destruction, preserving one persistent statement handle per pooled connection.
- `CDBServer` no longer owns a single application-level `CDB`; each `CSocket` owns a `CDB` and all socket services borrow that socket-local database object.
- `CDB::Reset` now uses the recovered `SQLFreeStmt(SQL_UNBIND)` then `SQLFreeStmt(SQL_CLOSE)` shape.
- `CDB` destruction and connection return release statement state using `SQL_UNBIND`, `SQL_CLOSE`, and `SQL_RESET_PARAMS` before the statement handle is reused.
- Because the rebuild reuses socket-local `CDB` objects where the original often constructs stack-local handler `CDB` instances, each rebuilt execute now clears the statement handle with `SQL_UNBIND`, `SQL_CLOSE`, and `SQL_RESET_PARAMS` before applying the command's pending bindings. This preserves current command binds while avoiding `24000` invalid-cursor leakage across separate packet handlers.
- `CDB::Disconnect` on the global owner drains the rebuilt `CDBConnect` free list, disconnects each pooled `m_hDBC`, frees each `m_hStmt`, and releases the shared ODBC environment.
- `BindParam` and `BindCol` keep pending binding metadata until `Execute`, so the rebuilt helper still differs from the original direct-call surface when callers bind before SQL execution.
- `CDB::Execute`, `CDB::ExecuteNoData`, and `CDB::ExecuteInsertUnique` now format SQL through an original-sized 1024-byte buffer, pass the formatted length to `SQLExecDirect`, measure elapsed time with `GetTickCount`, and log delayed SQL when elapsed time exceeds `CDBConfig::s_nSqlTick`.
- SQL formatting overflow now calls the recovered `CrashDump::EBreak()` path, which writes `EASSERT` through `ELOG`, generates the current-context report, and sends/moves the exception files when exception handling is enabled.
- Execute failures now route the recovered strings `SQL:%s:%d`, `SQL:%s:%s:%s`, and `SQL Disconnected` through the rebuild logger; SQLSTATE `08S01` posts `WM_COMMAND` `0x8009` to the configured main window.
- `CDB::Fetch` now accepts only `SQL_SUCCESS` and `SQL_SUCCESS_WITH_INFO` as successful rows, treats `SQL_NO_DATA` as false, and logs `SQL Fetch Error:%s:%s` when diagnostics are available.
- `CDBConnect` allocation failures now log the recovered connection/statement handle messages where the rebuilt logger is configured.

## Remaining Verification Gates

- Compare socket-local `CDB` lifetime against original stack-local handler `CDB` construction; the rebuilt pool reuses the same connection records but does not yet force every command path through a fresh local `CDB` object.
- Recover and implement the original `CIOSpinLock`-backed pool lock instead of the current `std::mutex` compatibility guard if runtime traces expose contention-visible behavior.
- Golden-trace delayed SQL logging, `08S01` disconnect posting, fetch diagnostics, and `_vsnprintf` overflow/`EBREAK` output bytes against the original EXE.
- Replace rebuild logger routing with exact original `CLog::AddV` file routing/formatting once `CLog` is fully recovered.
- Golden-trace the rebuilt execute-prep behavior against original stack-local handler lifetimes, especially paths that intentionally reuse one `CDB` object across multiple commands.
