# Setup & Build Guide

## 1. Build Prerequisites

- **OS**: Windows 10 or Windows 11
- **Compiler / IDE**: Visual Studio 2026 (or Visual Studio Build Tools) with:
  - *Desktop development with C++*
  - **MSVC `v145` (x86 / Win32) C++ build tools**
  - **Windows 10/11 SDK** (`10.0`)
- **PowerShell**: `5.1` (built into Windows) or `7+` (recommended for client runtime staging and SQL test scripts)

---

## 2. Building From Source

### Option A: One-Command CLI Build (`build.ps1`)
From the repository root:

```powershell
# Build all 4 components (Release|Win32)
.\build.ps1

# Build Debug & Release for all components and run unit tests
.\build.ps1 -Component All -Configuration Both -RunTests

# Build a single component (Auth | Data | Main | Engine)
.\build.ps1 -Component Main -Configuration Debug -RunTests
```

### Option B: Visual Studio IDE
- Open **`KalOnline.sln`** at the repository root to view and build all 8 projects together.
- Or open individual solutions:
  - `server/auth/AuthSvrT.sln`
  - `server/data/DBSvrT.sln`
  - `server/main/MainSvrT.sln`
  - `client/engine/MainGame/ROAM.sln`

Always select **`Win32`** (`x86`) as the platform (`Debug|Win32` or `Release|Win32`).

### Build Output Locations
- **AuthSvrT**: `server/auth/bin/Win32/<Configuration>/AuthSvrT.exe`
- **DBSvrT**: `server/data/bin/Win32/<Configuration>/DBSvrT.exe`
- **MainSvrT**: `server/main/bin/Win32/<Configuration>/MainSvrT.exe`
- **Game Engine**: `build/engine/bin/Win32/<Configuration>/` (`engine.exe` + `China.dll` in Release; `engined.exe` + `ChinaD.dll` in Debug)

---

## 3. Server Runtime Configuration

### SQL Server & 32-bit ODBC DSN
Because `AuthSvrT.exe` and `DBSvrT.exe` are 32-bit (`Win32`) applications, they require a **32-bit ODBC Data Source**:
1. Open **ODBC Data Sources (32-bit)** (`C:\Windows\SysWOW64\odbcad32.exe`).
2. Create a User or System DSN (default name in configs: `KAL`) pointing to your SQL Server instance (e.g., `.\SQLEXPRESS`) using SQL Server / ODBC Driver 17 for SQL Server.
3. On first startup, `AuthSvrT` and `DBSvrT` will prompt via the Database Login dialog if saved credentials are not yet present in HKLM registry keys.

### Local Config Files
Copy the shipped example files into a separate runtime folder (or beside your built server executables — all `AuthConfig.txt`, `DBConfig.txt`, and `MainConfig.txt` files are gitignored):

1. `server/auth/AuthConfig.txt.example` → `AuthConfig.txt`
   - Default game port: `50001`, command port: `50002`
   - Match `Country` with your `MainConfig.txt` and `DBConfig.txt` (e.g., `Country = 2` for Clean Repack compatibility)
2. `server/data/DBConfig.txt.example` → `DBConfig.txt`
   - Default port: `40001`, `ODBC = "KAL"`
   - Ensure `SubNet` permits `MainSvrT`'s IP (`127.0.0.1` by default)
3. `server/main/MainConfig.txt.example` → `MainConfig.txt`
   - Default port: `30001`, `DBPort = 40001`, `AuthPort = 50001`
   - Ensure `Map`, `Language`, and server `Config/` / `Init*.txt` data files are present in `MainSvrT`'s working directory.

> **Startup Order:** Start `AuthSvrT.exe` and `DBSvrT.exe` first, then start `MainSvrT.exe`.

---

## 4. Client Engine Build & Runtime Staging

### Custom `config.pk` MD5 Digest
The client validates the MD5 digest of `data\Config\config.pk`. To compile with a different `config.pk` digest without editing source code:

```powershell
$clientRoot = 'D:\path\to\your\client-runtime'
$digest = (Get-FileHash -LiteralPath (Join-Path $clientRoot 'data\Config\config.pk') -Algorithm MD5 -ErrorAction Stop).Hash
.\build.ps1 -Component Engine -Configuration Release -EngineConfigMd5 $digest
```

### Staging a Clean Runtime Folder (PowerShell 7+)
Use [`client/engine/tools/Stage-EngineRuntime.ps1`](../client/engine/tools/Stage-EngineRuntime.ps1) to copy your rebuilt `engine.exe` + `China.dll` alongside your authorized `data`, `map`, `hshield`, and `.ini` files into an external staging directory:

```powershell
$stageParent = 'D:\StageOutput'
New-Item -ItemType Directory -Path $stageParent -Force | Out-Null

$stage = .\client\engine\tools\Stage-EngineRuntime.ps1 `
    -Configuration Release `
    -BuildDirectory .\build\engine\bin\Win32\Release `
    -RuntimeRoot 'D:\path\to\your\client-runtime' `
    -RuntimeEntry @('data', 'map', 'hshield', 'setting.ini', 'system.ini') `
    -StageParent $stageParent
```

- Release builds import `d3dx9_29.dll` (DirectX 9.0c End-User Runtime) and delay-load `China.dll`.
- Debug builds import `d3dx9d_29.dll` and delay-load `ChinaD.dll`.
- Launch with `/load /config debug` to connect to the `Local Host` entry (`127.0.0.1:30001`).

### Optional Visual Feature: Dropped Equipment Models
To display actual 3D weapon, shield, and armor models on the ground instead of classic drop boxes, add to `setting.ini` in your runtime directory:

```ini
[Visual]
SHOWGROUNDEQUIPMENT=1
```
