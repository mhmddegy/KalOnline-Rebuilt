# CDBConfig Compatibility

IDA startup evidence shows:

- `CDBConfig::Open()` is called before DB open.
- `CDBConfig::Close()` is called during shutdown.
- `CDBConfig::s_strODBC` feeds `CDB::Open(...)`.
- `CDBConfig::s_strMailServer`, `s_strMailFrom`, and `s_strMailTo` feed `CIOException::Open(...)`.
- `CDBConfig::s_nNumberOfThreads` feeds IO wait registration.
- `CDBConfig::s_nTimeStamp` is displayed as Korean-time startup timestamp.
- `CDBConfig::s_nSqlTick` feeds delayed `SQLExecDirect` logging; original `CDBConfig::Open` reads `SqlTick` with default `5000` at `0x4031ff`.
- `CDBConfig::s_nSystem & 4` gates the event rows appended by `LoadPlayer`.
- `CDBConfig::s_nEvent` changes login/create-player slot limits and starter skill `62` behavior.
- `CDBConfig::Open` is at `0x4030a0`; focused IDA export is `docs/reverse/function-4030a0-cdbconfig-open.json`.

## Rebuilt Behavior

- [x] Added `CDBConfig::Open("DBConfig.txt")` and `CDBConfig::Close()`.
- [x] Added recovered static fields: ODBC, mail server/from/to, thread count, timestamp, event flags, country/event mode, system flags, SQL tick, NewUID, start coordinates, and port.
- [x] Root `DBConfig.txt` is treated as runtime-local config and ignored by git.
- [x] Quoted text values are unquoted.
- [x] `Country` loads `CDBConfig::s_nEvent`.
- [x] `Event = "..."` list values load `CDBConfig::s_nSystem`.
- [x] `System = "..."` list values load a separate recovered system-flags field.
- [x] Numeric list values are parsed as bitmasks using comma/space delimiters, matching the recovered `strspn`/`strcspn` loop.
- [x] `CDBConfig::s_nTimeStamp` now comes from the running EXE PE header timestamp via `CConfig::GetTimeStamp()`, matching `0x40315a`.
- [x] `SubNet` list values now populate `CDBConfig::s_vSubNet` as original-style `IPAddrMask` rows.
- [x] `Login` uses `s_nEvent < 2 ? 5 : 3` for the active character list limit.
- [x] `NewPlayer` uses `2 * (s_nEvent == 0) + 3` for create slot limit.
- [x] `LoadPlayer` and `NewPlayer` only ensure/seed skill `62` when `s_nEvent == 0`.
- [x] `LoadPlayer` appends event rows when `(s_nSystem & 4) != 0`.
- [x] GUI and console startup both use `DBConfig.txt`, not legacy `.ini`.
- [x] `DBConfig.txt` `ODBC` is the only database server/DSN source, matching `CDB::Open(CDBConfig::s_strODBC.c_str())`.
- [x] `DBConfig.txt` `SqlTick` feeds the rebuilt delayed SQL diagnostic threshold.
- [x] Database credentials are not accepted from `DBConfig.txt`; original login credentials live under `HKLM\Software\Inixsoft\KALServer\DBLogin`.
- [x] Startup passes `MailServer`, `MailFrom`, and `MailTo` to the rebuilt `CIOException::Open(...)` surface.

## Remaining Parity Work

- [x] Decompile/export `CDBConfig::Open` and correct the `Country`/`Event`/`System` mapping.
- [x] Decompile the original `CConfig` helpers to confirm token rules, duplicate-key handling, malformed-line logging, case-insensitive lookup, and bool conversion.
- [x] Rebuild `SubNet` as the original `vector<IPAddrMask>` behavior instead of retaining only the raw value.
- [x] Recover where `s_vSubNet` is consumed by the original socket accept/access-control path.
- [ ] Recover exact exception report generation and SMTP send behavior behind `CIOException::SendMail`.
