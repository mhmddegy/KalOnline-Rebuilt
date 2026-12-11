# CDB And CDBConnect Compatibility

Source anchors: `CDB` at `0x4099A0`–`0x409F6E`, `CDBConnect` at `0x409F70`–`0x40A196`, and bind wrappers at `0x408120` plus `0x419770`–`0x419A63`.

Implementation status: statically reconstructed. A disposable ODBC fixture and original-versus-rebuild traces are still required before 1:1 certification.

## Layout And Pool

- Win32 `CDBConnect` layout is 12 bytes: statement, connection, next pointer.
- Win32 `CDB` layout is 16 bytes: statement, shared indicator, connection owner pointer, next-column counter.
- `CDBConnect::Alloc` pops from a global LIFO pool or allocates a new object.
- `Free` pushes the connection back without disconnecting it.
- The pool uses the recovered `CIOSpinLock`: immediate `InterlockedExchange`, 4,000 pause attempts, 4,000 `SwitchToThread` attempts, then one-second sleeps.
- `CDB::Close` destroys only pooled connections while holding the spin lock, then frees the environment.

## Statement Lifecycle

- `CDB` construction obtains a pooled connection and copies its statement handle.
- Destruction calls `SQL_UNBIND`, `SQL_CLOSE`, then `SQL_RESET_PARAMS`, and returns the connection to the pool.
- `Reset` calls only `SQL_UNBIND` and `SQL_CLOSE`, then resets the column counter; it does not reset parameters.
- `BindCol` increments the column number before calling ODBC.
- Typed binds zero their destination and share the single indicator field.
- Recovered typed binds are unsigned byte (`SQL_C_UTINYINT`, length 1), long (`SQL_C_LONG`, length 4), and character buffer (`SQL_C_CHAR`, caller length).
- `BindParam` forwards its nine arguments directly to `SQLBindParameter`.

## Execute Return Matrix

| Method | `SQL_SUCCESS` | `SQL_SUCCESS_WITH_INFO` | `SQL_NO_DATA` | SQLSTATE `23000` | Other failure |
| --- | --- | --- | --- | --- | --- |
| `Execute` | true | diagnostic + false | diagnostic + false | diagnostic + false | diagnostic + false |
| `ExecuteNoData` | true | diagnostic + false | false without diagnostic | diagnostic + false | diagnostic + false |
| `ExecuteInsertUnique` | 0 | diagnostic/-1 | diagnostic/-1 | 1 | -1 |
| `Fetch` | true | true | false | n/a | diagnostic + false |

- SQL is formatted with unbounded `vsprintf` into a 1,024-byte stack buffer, matching the native edge behavior.
- `s_nCount` is interlocked around `SQLExecDirect` and `SQLFetch` only.
- Statement diagnostics accept `SQL_SUCCESS` and `SQL_SUCCESS_WITH_INFO` from `SQLGetDiagRec`.
- SQLSTATE `08S01` logs `SQL Disconnected` and posts `WM_COMMAND/0x8009` to the main window.
- Other diagnostic formats are `SQL:%s:%s:%s`, `SQL:%s:%d`, and `SQL Fetch Error:%s:%s`.

## Remaining Golden Work

- Build the disposable ODBC schema fixture.
- Trace every return-code branch and verify exact `LOG_ERR` output.
- Verify pool ordering and shutdown with concurrent in-use statements.
- Catalog call-site SQL and exact bind metadata separately in `SQL_CATALOG.md`.
