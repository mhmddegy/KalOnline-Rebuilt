# DB Login Compatibility

Source of truth: `CDB::Open(const char *szServer)` at `0x402330`, exported to `docs/reverse/function-402330-cdb-open.json`.

## Original Flow

- `CDBConfig::Open()` loads `ODBC` from `DBConfig.txt` into `CDBConfig::s_strODBC`.
- Startup passes only that ODBC/DSN string into `CDB::Open`.
- `CDB::Open` uses ODBC APIs only for the database connection:
  - `SQLSetEnvAttr(nullptr, 201, 1, -6)`
  - `SQLAllocHandle(SQL_HANDLE_ENV, nullptr, &EnvironmentHandle)`
  - `SQLSetEnvAttr(EnvironmentHandle, SQL_ATTR_ODBC_VERSION, SQL_OV_ODBC3, 0)`
  - `SQLAllocHandle(SQL_HANDLE_DBC, EnvironmentHandle, &OutputHandle)`
  - `SQLConnect(OutputHandle, Destination, SQL_NTS, UserName, SQL_NTS, buf, SQL_NTS)`
- Credentials are not read from `DBConfig.txt`.
- Credentials are read from `HKLM\Software\Inixsoft\KALServer\DBLogin`:
  - `Id` as `REG_SZ`
  - `Password` as encrypted `REG_BINARY`
- Password decode uses `DesKeyInit("rkakrnl")` followed by `sendMail_1(buf, strlen(buf))`.
- If registry login is missing or SQL login fails, the original opens dialog resource `0x81` via `DialogBoxParamA`.
- On a successful dialog login, it writes `Id` and encrypted `Password` back to the same HKLM registry key.

## Rebuild Status

- The rebuild now treats `ODBC` as the only `DBConfig.txt` database login field.
- The rebuild reads the original registry key/value names and allows empty `Id` / `Password` values, matching the original `SQLConnect(..., SQL_NTS, ...)` flow.
- The rebuild decodes and encodes the encrypted registry password using the recovered original flow.
- The rebuild no longer accepts guessed `DbUser`, `DbPassword`, `UID`, or `PWD` config keys.
- The rebuild no longer creates default `sa` / `rkakrnl` credentials.
- The GUI startup path now follows the original retry behavior: registry login first, then dialog resource `0x81` until success or cancel.
- Compatibility fallback: the original binary uses HKLM only. For non-admin rebuild runs where HKLM cannot be written, the rebuild writes the same key/value names and encrypted password format under `HKCU\Software\Inixsoft\KALServer\DBLogin`; when that HKCU fallback exists, it is preferred on the next launch so stale HKLM values do not force the dialog again. The original binary logs `can't create registry key` at `0x40254b` when the HKLM write fails.

## Pending Parity Gates

- [x] Recover and implement the original DES block decode/encode used by `sendMail_1` and `DesWriteBlockEx`.
- [x] Implement the original DB login dialog resource `0x81` and `DialogProc` behavior.
- [ ] Visually golden-match the dialog dimensions/text/font against the original resource dump.
- [ ] Match original registry write behavior exactly, including encrypted `REG_BINARY` password output.
- [x] Add a documented per-user registry fallback for non-admin rebuild runs where HKLM cannot be repaired.
- [ ] Golden-trace compare successful and failed startup behavior against the original EXE.
