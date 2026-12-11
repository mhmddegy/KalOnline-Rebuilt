# Contributing to KalOnline Rebuilt

Thank you for helping build an open, readable, and fully compilable KalOnline server and client codebase!

## Where to Start

1. Check **[STATUS.md](STATUS.md)** and **[docs/ROADMAP.md](docs/ROADMAP.md)** to find open subsystems, bugs, or parity gaps.
2. Read **[docs/SETUP.md](docs/SETUP.md)** to confirm you can build locally with `.\build.ps1`.
3. Join our **[Discord Community](https://discord.gg/2YG9PEpvUR)** or open/comment on a GitHub issue before starting a large subsystem change so contributors don't duplicate effort.

## Build & Verification Rules

Before opening a pull request:
- Build both `Debug|Win32` and `Release|Win32` for any component you touch (or run `.\build.ps1 -Component All -Configuration Both -RunTests`).
- Ensure `AuthSvrT.ConfigTests.exe` and `MainSvrT.ConfigTests.exe` pass if you modified `server/auth` or `server/main`.
- Test server changes only against **disposable local SQL Server databases** and loopback (`127.0.0.1`) peers.

## Project-Specific Conventions

### Server Projects (`server/auth`, `server/data`, `server/main`)
- **Tooling**: Win32 (`x86`), MSVC `v145`, C++14, MultiByte character set, Windows subsystem.
- **Keep `.vcxproj` and `.vcxproj.filters` in sync**: Whenever you add, rename, or remove a `.cpp` or `.h` file, update both the `.vcxproj` and `.vcxproj.filters` files.
- **Unique `.cpp` basenames in `MainSvrT`**: `MainSvrT` compiles object files into a single `$(IntDir)%(Filename).obj` directory. Never add two `.cpp` files with the same filename inside `MainSvrT` (e.g., use `PlayerEventPackets.cpp` rather than generic `Packets.cpp`).
- **Wire formats**: Always use fixed-width integer types (`std::uint8_t`, `std::uint16_t`, `std::int32_t`, etc.) and explicit packed structures or reader/writer helpers for network packets.
- **Preserve original oddities where intentional**: Do not silently change packet field orders, signedness, SQL column expectations, or timer semantics without documenting why.

### Game Engine (`client/engine`)
- **Encoding preservation**: Legacy source files under `client/engine/` contain CP949 / EUC-KR Korean comments and string literals. `.gitattributes` marks `client/engine/** -text` to preserve exact bytes — **do not re-save legacy files as UTF-8 with BOM or strip their encoding** unless deliberately converting a file with verified build results.
- **Keep build artifacts external**: `EngineBuild.props` outputs binaries to `build/engine/` at the repo root. Never place runtime data (`.pk`, `map/`, `hshield/`, `.ini`) inside `client/engine/`; use `client/engine/tools/Stage-EngineRuntime.ps1` to stage into an external directory.

## What Never to Commit

Pull requests containing any of the following will be rejected:
- Compiled binaries or archives (`.exe`, `.dll`, `.pdb`, `.map`, `.rar`, `.zip`)
- Proprietary KalOnline game files (`.pk`, client maps/models/textures, original executables, `.i64`/`.idb` files)
- Real passwords, DSN credentials, personal emails, private IPs, or local `AuthConfig.txt` / `DBConfig.txt` / `MainConfig.txt` files

## Pull Request Process

1. Fork `mhmddegy/KalOnline-Rebuilt` and create a focused feature branch.
2. Keep changes scoped to one feature or fix per PR.
3. Fill out the PR template clearly stating **what you tested** (build only, unit tests, SQL fixture, or live client) and any known limitations.
4. Follow our **[Code of Conduct](CODE_OF_CONDUCT.md)** in all discussions.
