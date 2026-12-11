# CLog Routing Compatibility

Source evidence:

- `CLog::AddV`: `0x40d990`
- `CLog::Flush`: `0x40dc20`
- `LOG_INFO`: `0x40dc80`
- `LOG_NORMAL`: `0x40dcb0`
- `LOG_ERR`: `0x40dce0`
- `WndProc`: `0x406770`

## Recovered Original Shape

- `LOG_INFO(format, ...)` calls `CLog::AddV(0, format, va)`.
- `LOG_NORMAL(format, ...)` calls `CLog::AddV(1, format, va)`.
- `LOG_ERR(format, ...)` calls `CLog::AddV(2, format, va)`.
- `CLog::AddV` formats the message, inserts it into `CScreen::s_pScreen` with `color[nType]`, and invalidates the main window when the active screen is the main log screen.
- `color[0] = 0x00ff0000`, `color[1] = 0x00000000`, and `color[2] = 0x000000ff`.
- Only log types `1` and `2` are written to files. Type `1` opens `Log\YYMMDD.log`; type `2` opens `Log\YYMMDD.err.log`.
- File rows use `%02d/%02d/%02d %02d:%02d:%02d %s\r\n`.
- `CLog::Flush` flushes streams `0..2`; only opened streams are flushed.

## Rebuilt State

- `Logger` now maps `Debug -> type 0`, `Info -> type 1`, and `Warning/Error -> type 2`.
- Normal and error logs rotate to `Log\YYMMDD.log` and `Log\YYMMDD.err.log` with the recovered timestamp row format.
- The GUI registers the main screen as a log sink so startup/shutdown/menu log output flows through the same logger surface instead of custom menu text insertion.
- The `Log Flush`, exception-test, and stack-dump menu messages now use screen-only type `0` logging.

## Remaining Verification Gates

- Replace the compatibility `LogLevel` adapter with original-named `LOG_INFO`/`LOG_NORMAL`/`LOG_ERR` call surfaces if broader call-site refactoring becomes useful.
- Recover exact `CLink`/`CScreen` lock objects and verify live GUI invalidation timing against original traces.
- `LOG_DB` at `0x40DD10` is independently confirmed as a local-CDB SQL insert route in the matching Clean Repack original. Both rebuilt Win32 variants and the original pass the focused disposable SQL comparison. Its retained normal-file text record is an explicit rebuilt difference. See [SQL audit behavior](LOG_DB_SQL.md).
