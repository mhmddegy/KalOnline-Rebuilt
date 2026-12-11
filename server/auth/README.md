# AuthSvrT — Authentication Server

Standalone native Win32 C++ reconstruction of the KalOnline `AuthSvrT.exe` authentication and command administration server.

## Overview

`AuthSvrT` listens for game server (`MainSvrT`) authentication connections on port `50001` and administration command connections on port `50002`, backed by 32-bit ODBC (`SQL Server`).

Key implemented subsystems:
- Win32 GUI window, status screen, log screen, and menu commands
- `CConfig` / `CAuthConfig` parser (`Event` / `System` bit flags, `SubNet` / `CmdSubNet` matching, adapter key validation)
- HKLM registry credential persistence with DES encryption & Database Login dialog
- IOCP socket/buffer/packet-job pools and timer worker lifecycle
- Ordinary & extended login, logout/relogin, `CLogin` password codec, server status, command server, and Billing/Netmarble transport foundations

## Build & Unit Tests

From this directory (`server/auth`):

```powershell
msbuild AuthSvrT.sln /m /p:Configuration=Debug /p:Platform=Win32
msbuild AuthSvrT.sln /m /p:Configuration=Release /p:Platform=Win32
```

Or from the repo root:

```powershell
.\build.ps1 -Component Auth -Configuration Both -RunTests
```

Outputs are written to `bin/Win32/<Configuration>/` (`AuthSvrT.exe` and `AuthSvrT.ConfigTests.exe`).

## Configuration

Copy [`AuthConfig.txt.example`](AuthConfig.txt.example) to `AuthConfig.txt` in your runtime directory and adjust `ODBC`, `Country`, `Port`, `CmdPort`, and `SubNet` as needed.

## Documentation & Tests

- [`docs/behavior/`](docs/behavior/) — Recovered protocol, configuration, ODBC, GUI, and lifecycle notes
- [`tests/unit/README.md`](tests/unit/README.md) — Deterministic unit tests and game-listener fixture notes
