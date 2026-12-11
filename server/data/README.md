# DBSvrT — Data & Persistence Server

Standalone native Win32 C++ reconstruction of the KalOnline `DBSvrT.exe` database persistence server.

## Overview

`DBSvrT` listens for `MainSvrT` connections (default port `40001`) and executes character, inventory, skill, buff, quest, storage, mail, friend, and guild/alliance operations against SQL Server over 32-bit ODBC.

Key implemented subsystems:
- Win32 GUI window, log/status screen buffers, and shutdown lifecycle
- `CConfig` / `CDBConfig` parser (`DBConfig.txt`) and `SubNet` access control
- Pooled `CDB` / `CDBConnect` ODBC statement management and `LOG_DB` SQL audit logging
- IOCP socket/buffer handling and operation-local statement ownership for storage, Money/CurEnd, item prefix/charm/protection updates, skill/specialty resets, and guild secession

## Build

From this directory (`server/data`):

```powershell
msbuild DBSvrT.sln /m /p:Configuration=Debug /p:Platform=Win32
msbuild DBSvrT.sln /m /p:Configuration=Release /p:Platform=Win32
```

Or from the repo root:

```powershell
.\build.ps1 -Component Data -Configuration Both
```

Outputs are written to `bin/Win32/<Configuration>/DBSvrT.exe`.

## Configuration

Copy [`DBConfig.txt.example`](DBConfig.txt.example) to `DBConfig.txt` in your runtime directory and configure your 32-bit ODBC DSN (`ODBC`), `Port`, `Country`, and `SubNet`.

## Documentation & Tests

- [`docs/behavior/`](docs/behavior/) — Protocol, SQL audit, and statement ownership contracts
- [`tests/unit/README.md`](tests/unit/README.md) — Testing notes (adding a dedicated `DBSvrT` unit-test project is an open contributor task)
