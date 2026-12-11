# Architecture Overview

`KalOnline-Rebuilt` is organized as four standalone Win32 C++ projects compiled into native executables without runtime hooks or DLL injection.

## Repository Layout

```text
KalOnline-Rebuilt/
├── KalOnline.sln                 # Unified Visual Studio solution (all 8 projects)
├── build.ps1                     # One-command CLI build & unit-test runner
├── server/
│   ├── auth/                     # AuthSvrT (authentication & admin command server)
│   ├── data/                     # DBSvrT (ODBC/SQL persistence server)
│   └── main/                     # MainSvrT (game world & combat server)
├── client/
│   └── engine/                   # Game Engine (Direct3D 9 client + China DLL + Unzip)
└── docs/
    ├── ARCHITECTURE.md           # System topology & protocol boundaries
    ├── SETUP.md                  # Build, config, ODBC, and client staging guide
    └── ROADMAP.md                # Contributor backlog
```

Each server component follows a consistent internal structure:
- `include/<component>/` — Public internal headers grouped by subsystem (`app`, `config`, `database`, `net`, `protocol`, `world`/`services`, `gui`, `system`, `compat`)
- `src/<Component>/` — Implementations + `.vcxproj` / `.vcxproj.filters`
- `tests/unit/` — Console test harnesses (`AuthSvrT.ConfigTests`, `MainSvrT.ConfigTests`) and PowerShell/SQL integration runners
- `docs/behavior/` — Subsystem behavior specifications

## Process Topology & Default Ports

| Process | Default Port(s) | Connects To | Role |
| --- | --- | --- | --- |
| **Game Engine** (`engine.exe`) | Outbound TCP | `MainSvrT` (`30001`) | Direct3D 9 game client; loads `China.dll` (`ChinaD.dll` in Debug) |
| **MainSvrT** (`MainSvrT.exe`) | Listen `30001` | `DBSvrT` (`40001`), `AuthSvrT` (`50001`) | World state, maps, NPCs, quests, monsters, combat, inventory, trade, guilds, party |
| **AuthSvrT** (`AuthSvrT.exe`) | Listen `50001` (game), `50002` (cmd) | SQL Server (ODBC), optional Billing/Netmarble | Account authentication, online session tracking, login cache, server status, admin notices |
| **DBSvrT** (`DBSvrT.exe`) | Listen `40001` | SQL Server (ODBC) | Asynchronous character, item, skill, quest, storage, mail, friend, and guild SQL persistence |

## Protocol Boundaries

- **Client ↔ MainSvrT**: Shared legacy constants and opcodes are visible in `client/engine/Common/` (`Common.h`, `MainProtocol.h`, `AuthProtocol.h`, `DBProtocol.h`) and implemented on the server side under `server/main/include/mainsvrt/protocol/` (`PacketOpcodes.h` and subsystem packet headers).
- **MainSvrT ↔ AuthSvrT**: TCP framing handled by `server/main/src/MainSvrT/peers/AuthPeer*` and `server/auth/src/AuthSvrT/auth/`.
- **MainSvrT ↔ DBSvrT**: TCP framing handled by `server/main/src/MainSvrT/peers/Database*` and `server/data/src/DBSvrT/services/` + `protocol/`.

## Build Outputs

- **Server binaries & tests**: `server/<component>/bin/Win32/<Configuration>/` (with intermediates in `obj/`)
- **Client Engine binaries**: `build/engine/bin/Win32/<Configuration>/` (enforced external to `client/engine/` by `client/engine/MainGame/EngineBuild.props`)
