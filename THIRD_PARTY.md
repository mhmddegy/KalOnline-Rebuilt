# Third-Party Dependencies and Asset Notice

This project is a clean-room / native C++ source reconstruction of the 2006-era KalOnline server suite (`AuthSvrT`, `DBSvrT`, `MainSvrT`) and client engine (`Game Engine`).

## No Proprietary Game Assets Included

This repository **does not** distribute:
- KalOnline client data packages (`.pk` archives, maps, models, textures, audio, or UI assets)
- Original server executables (`AuthSvrT.exe`, `DBSvrT.exe`, `MainSvrT.exe`) or client executables (`engine.exe`)
- SQL Server databases, game tables, or player records
- Local configuration files containing credentials or server addresses

You must provide your own legally obtained / authorized client data, server configuration tables, and SQL Server instance to run a server or stage the client.

## Bundled Client Engine Compile-Time Inputs

To allow out-of-the-box Win32 compilation of `client/engine/` (`ROAM.sln`) without requiring contributors to hunt down 2006-era SDK archives, the following compile-time headers and static libraries are retained under `client/engine/`:

| Component | Location | Purpose | License / Provenance |
| --- | --- | --- | --- |
| **Boost 1.34.1** | `client/engine/dependency/boost_1_34_1/` | Header-only C++ templates used by legacy client code | Boost Software License 1.0 (BSL-1.0) |
| **DirectX 9.0 SDK** | `client/engine/dependency/DX90SDK/` | Legacy D3D9 / D3DX9 / DirectInput / DirectSound compile headers and import libraries | Microsoft DirectX SDK (legacy redistributable compile inputs; runtime requires DirectX End-User Runtime `d3dx9_29.dll`) |
| **zlib / minizip** | `client/engine/MainGame/zlib/`, `MainGame/unzip/` | Archive compression and decompression | zlib License |
| **HackShield Vista32 SDK** | `client/engine/dependency/HShieldVista32/` | Legacy anti-cheat compile headers and import libraries required to link `ROAM` | AhnLab HackShield SDK (legacy compile-time stubs/libs retained for link compatibility) |
| **Intel JPEG Library** | `client/engine/MainGame/ijl.h`, `ijl15l.lib` | Legacy JPEG decoding library linked by `ROAM` | Intel Corporation (legacy static link input) |
| **xwin32** | `client/engine/MainGame/_tool/xwin32_lib/` | Debug-only legacy windowing/tooling library | Legacy internal/third-party static library |

> **Note:** Unused SDK variants (such as `HShield_v5_641`) have been removed. Removing or replacing proprietary static libraries (`HShieldVista32`, `ijl15l.lib`, `xwin32.lib`) with open alternatives is a welcome area for future community contributions.

## Server Dependencies

`AuthSvrT`, `DBSvrT`, and `MainSvrT` depend only on standard Windows SDK / Win32 APIs (`ws2_32.lib`, `odbc32.lib`, `odbccp32.lib`, `iphlpapi.lib`, `dbghelp.lib`, etc.) included with Visual Studio and the Windows SDK.
