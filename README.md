# KalOnline Rebuilt (`mhmddegy/KalOnline-Rebuilt`)

[![Discord](https://img.shields.io/badge/Discord-Join%20Community-5865F2?logo=discord&logoColor=white)](https://discord.gg/2YG9PEpvUR)
[![Support on Ko-fi](https://img.shields.io/badge/Ko--fi-Buy%20Me%20a%20Coffee-FF5E5B?logo=ko-fi&logoColor=white)](https://ko-fi.com/mhmddegy)

A standalone, compilable native Win32 C++ source reconstruction of the **2006-era KalOnline server suite** (`AuthSvrT`, `DBSvrT`, `MainSvrT`) and **Game Engine client** (`engine.exe` + `China.dll`).

> **No DLL hooks. No binary patching. Pure compilable C++.**  
> Built so the KalOnline community can study, debug, customize, and contribute to the full stack from readable Visual Studio projects.

---

## Architecture Overview

```mermaid
flowchart LR
    Client["Game Engine<br/>(engine.exe + China.dll)<br/>client/engine"] -->|TCP :30001| Main["MainSvrT<br/>(Game World Server)<br/>server/main"]
    Main -->|TCP :50001| Auth["AuthSvrT<br/>(Authentication Server)<br/>server/auth"]
    Main -->|TCP :40001| Data["DBSvrT<br/>(Database Server)<br/>server/data"]
    Admin["Admin / Command Tools"] -.->|TCP :50002| Auth
    Auth -->|32-bit ODBC| SQL[(SQL Server)]
    Data -->|32-bit ODBC| SQL
```

---

## Components

| Component | Path | Solution | Output | Status |
| --- | --- | --- | --- | --- |
| **AuthSvrT** (Authentication Server) | [`server/auth/`](server/auth/README.md) | `server/auth/AuthSvrT.sln` | `AuthSvrT.exe` + `AuthSvrT.ConfigTests.exe` | Playable / Compiles (Debug & Release) |
| **DBSvrT** (Data / Persistence Server) | [`server/data/`](server/data/README.md) | `server/data/DBSvrT.sln` | `DBSvrT.exe` | Playable / Compiles (Debug & Release) |
| **MainSvrT** (Game World Server) | [`server/main/`](server/main/README.md) | `server/main/MainSvrT.sln` | `MainSvrT.exe` + `MainSvrT.ConfigTests.exe` | Playable core / Parity active |
| **Game Engine** (Win32 Direct3D 9 Client) | [`client/engine/`](client/engine/README.md) | `client/engine/MainGame/ROAM.sln` | `engine.exe` + `China.dll` (`engined.exe` + `ChinaD.dll`) | Playable / Compiles (Debug & Release) |

For an honest subsystem-by-subsystem breakdown of what is verified today versus what still needs work, see **[STATUS.md](STATUS.md)** and **[docs/ROADMAP.md](docs/ROADMAP.md)**.

---

## Quickstart

### Prerequisites
- **Windows 10 / 11**
- **Visual Studio 2026** (or Build Tools) with **Desktop development with C++**, the **x86 MSVC `v145` toolset**, and **Windows SDK** (`10.0`)
- **PowerShell** (`5.1` or `7+`)
- *(For running servers)* **SQL Server** (e.g., SQL Server Express) and **32-bit ODBC Driver for SQL Server**

### 1. Clone & Build Everything
```powershell
git clone https://github.com/mhmddegy/KalOnline-Rebuilt.git
cd KalOnline-Rebuilt

# Build all 4 components (Release|Win32)
.\build.ps1

# Or build both Debug & Release and run unit test suites
.\build.ps1 -Component All -Configuration Both -RunTests
```

You can also open **[`KalOnline.sln`](KalOnline.sln)** directly in Visual Studio to inspect and build all 8 projects (`AuthSvrT`, `DBSvrT`, `MainSvrT`, `ROAM`, `China`, `Unzip`, `AuthSvrT.ConfigTests`, `MainSvrT.ConfigTests`) in one solution, or open each component's standalone `.sln`.

### 2. Configure & Run Locally
See **[docs/SETUP.md](docs/SETUP.md)** for full instructions covering:
- Creating local `AuthConfig.txt`, `DBConfig.txt`, and `MainConfig.txt` from the shipped `*.example` templates
- Setting up the 32-bit ODBC DSN
- Staging the rebuilt `engine.exe` and `China.dll` into an external client runtime directory using [`client/engine/tools/Stage-EngineRuntime.ps1`](client/engine/tools/Stage-EngineRuntime.ps1)

---

## Documentation
- **[STATUS.md](STATUS.md)** — Honest checklist of implemented, tested, and remaining subsystems
- **[docs/ARCHITECTURE.md](docs/ARCHITECTURE.md)** — Process topology, default ports, wire headers, and persistence model
- **[docs/SETUP.md](docs/SETUP.md)** — Build environment, ODBC setup, configs, and client staging
- **[docs/ROADMAP.md](docs/ROADMAP.md)** — Open tasks and contributor opportunities
- **[CONTRIBUTING.md](CONTRIBUTING.md)** — Coding rules, project hygiene, and pull request workflow
- **[THIRD_PARTY.md](THIRD_PARTY.md)** — Bundled compile-time SDKs and asset disclaimer

---

## Important Legal & Asset Notice

This repository contains **source code and documentation only**. It does **not** include proprietary KalOnline client packages (`.pk` files, maps, models, textures, audio), original server binaries, SQL databases, or credentials. You must supply your own authorized game data and database schema to run the servers or client.

---

## Contributing & Community

Community contributions, bug reports, and learning PRs are welcome! Join the Discord to ask development questions, share files/tips, and coordinate with other contributors:

- **Discord Community:** https://discord.gg/2YG9PEpvUR

Please read our **[Code of Conduct](CODE_OF_CONDUCT.md)** and **[Contributing Guide](CONTRIBUTING.md)** before opening an issue or pull request.

## Support This Project

If this project saved you hours of reverse-engineering or helped you learn and build for KalOnline, consider buying me a coffee! Donations are completely optional and go toward development time and ongoing work on the rebuild:

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/mhmddegy)

- **Ko-fi:** https://ko-fi.com/mhmddegy

## License

Licensed under the **GNU General Public License v3.0** — see [LICENSE](LICENSE) and [THIRD_PARTY.md](THIRD_PARTY.md) for details.
