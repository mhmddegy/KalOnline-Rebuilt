# MainSvrT — Game World Server

Standalone native Win32 C++ reconstruction of the KalOnline `MainSvrT.exe` game server.

## Overview

`MainSvrT` hosts the game world simulation, map/cell spatial partitioning, client packet dispatch (default port `30001`), monster AI, combat, skills, quests, NPCs, items, economy, and peer links to `AuthSvrT` (`50001`) and `DBSvrT` (`40001`).

Implemented and tested flows include:
- Account login, character roster/creation/deletion/restore, selection, world entry, and movement
- Inventory, equipment (weapons, 5-slot armor, shields, two-hand weapons, ornaments, gear prefixes), storage, player trade, private shops, mailbox, and item crafting/enhancing
- Party membership/EXP/loot, friends list, basic guild/alliance operations, chat, mentoring, cocoon growth, and cooking
- Ordinary monster roaming, targeting, chase, combat, loot/Money drops, and selected AI3/AI4/AI5 skills & seal-boss stages
- Substantial Knight, Mage, and Archer active/passive skills and player combat/KO/revival

See [`../../STATUS.md`](../../STATUS.md) for verified flows versus open parity work.

## Build & Unit Tests

From this directory (`server/main`):

```powershell
msbuild MainSvrT.sln /m /p:Configuration=Debug /p:Platform=Win32
msbuild MainSvrT.sln /m /p:Configuration=Release /p:Platform=Win32
```

Or from the repo root:

```powershell
.\build.ps1 -Component Main -Configuration Both -RunTests
```

Outputs are written to `bin/Win32/<Configuration>/` (`MainSvrT.exe` and `MainSvrT.ConfigTests.exe`).

> **Note for contributors:** Keep `.cpp` filenames unique across `src/MainSvrT` subdirectories because MSVC emits object files to a shared intermediate folder (`$(IntDir)%(Filename).obj`).

## Configuration

Copy [`MainConfig.txt.example`](MainConfig.txt.example) to `MainConfig.txt` in your runtime directory and ensure your `Map`, `Language`, and server data (`Config/`) files are present.

## Documentation & Tests

- [`docs/behavior/`](docs/behavior/) — Subsystem behavior contracts and verified scopes
- [`tests/unit/README.md`](tests/unit/README.md) — Component tests and live SQL session integration switches
