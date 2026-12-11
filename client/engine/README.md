# Game Engine — Windows Client

Native Win32 Direct3D 9 client source (`ROAM.sln`). `Release|Win32` builds `engine.exe` + `China.dll`, and `Debug|Win32` builds `engined.exe` + `ChinaD.dll`.

## Build

Requires Visual Studio 2026 with **Desktop development with C++**, the **x86 MSVC `v145` toolset**, and a **Windows SDK**.

From `client/engine` (or use `.\build.ps1 -Component Engine -Configuration Both` from the repo root):

```powershell
msbuild MainGame\ROAM.sln /m /t:Build /p:Configuration=Release /p:Platform=Win32
msbuild MainGame\ROAM.sln /m /t:Build /p:Configuration=Debug /p:Platform=Win32
```

By default, [`MainGame/EngineBuild.props`](MainGame/EngineBuild.props) writes outputs outside `client/engine/` into `build/engine/bin/Win32/<Configuration>/` at the repository root. You can override this with `/p:EngineBuildRoot=<path>`.

### Custom `config.pk` Digest
If your client runtime uses a different `data\Config\config.pk`, pass its MD5 digest at build time (the generated header is written into the intermediate directory without modifying source files):

```powershell
$clientRoot = 'D:\path\to\authorized\runtime'
$digest = (Get-FileHash -LiteralPath (Join-Path $clientRoot 'data\Config\config.pk') -Algorithm MD5 -ErrorAction Stop).Hash
msbuild MainGame\ROAM.sln /m /t:Build /p:Configuration=Release /p:Platform=Win32 "/p:EngineConfigMd5=$digest"
```

## Runtime Staging

Use [`tools/Stage-EngineRuntime.ps1`](tools/Stage-EngineRuntime.ps1) in PowerShell 7+ to assemble an isolated runtime directory outside the repository:

```powershell
$runtimeEntries = @('data', 'map', 'hshield', 'setting.ini', 'system.ini')
$stage = .\tools\Stage-EngineRuntime.ps1 -Configuration Release `
    -BuildDirectory ..\..\build\engine\bin\Win32\Release `
    -RuntimeRoot $clientRoot -RuntimeEntry $runtimeEntries -StageParent D:\StageOutput
```

- Release imports `d3dx9_29.dll` and delay-loads `China.dll`.
- Debug imports `d3dx9d_29.dll` and delay-loads `ChinaD.dll`.
- Launching with `/load /config debug` selects the **Local Host** entry (`127.0.0.1:30001`).

### Optional Ground Equipment Models
Add the following to `setting.ini` in your runtime directory to render dropped weapon, shield, and armor 3D models on the ground (defaults to `0` for classic drop boxes):

```ini
[Visual]
SHOWGROUNDEQUIPMENT=1
```

> **Encoding note:** Legacy source files in `client/engine/` contain CP949/EUC-KR comments and literals. Preserve exact file encodings (`client/engine/.gitattributes` enforces `* -text`).
