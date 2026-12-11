# GUI Resource Compatibility

Source evidence:

- Original resource-bearing executable copied into the workspace as `DBServer - 2.exe`.
- Extracted resource tree: `docs/reverse/resources/DBServer-2/resource-tree.json`.
- Parsed menu/dialog evidence:
  - `docs/reverse/resources/DBServer-2/type-4_name-109_lang-1042.bin.json`
  - `docs/reverse/resources/DBServer-2/type-5_name-103_lang-1042.bin.json`
  - `docs/reverse/resources/DBServer-2/type-5_name-129_lang-1042.bin.json`
- IDA GUI anchors remain `WinMain` `0x4064e0`, `MyRegisterClass` `0x4065d0`, `InitInstance` `0x406650`, `WndProc` `0x406770`, and `DialogProc` `0x402260`.

## Extracted Original Resources

- Resource language is Korean, `LANGID 1042`.
- String table block `7` contains `IDS_APP_TITLE` `103` as `DBSvr` and `IDC_DBSVRT` `109` as `DBSVR`.
- Menu resource `109` contains top-level `&File`, `&Log`, `&Status`, `&Debug`, and `&Help`.
- `&File` contains `&ShutDown` command `0x8009` and `E&xit` command `105`.
- `&Debug` contains `E&xception` `0x800A`, `&Stack Dump` `0x800B`, `Log &Flush` `0x800C`, `&Add Thread` `0x800D`, and `&Toggle Assert` `0x800E`.
- Accelerator resource `109` maps `Alt+?` and `Alt+/` to command `104`.
- About dialog resource `103` is a Korean `DIALOG`, caption `정보`, font `System` size `9`, with text `DBSvr 버전 1.0`, `Copyright (C) 2003`, and confirm button `확인`.
- DB login dialog resource `129` is a `DIALOGEX`, caption `DB Login`, font `Microsoft Sans Serif` size `9`, with exact original control positions for IDs `1000` and `1001`.
- Icon group resources `107` and `108` each contain eight icon images; rebuilt `.ico` assets were generated from the extracted icon resources.

## Rebuilt State

- `DBSvrT.rc` now uses the extracted menu text/order/command IDs, string table values, accelerator table, dialog dimensions/text/control positions, Korean language marker, and generated original icon assets.
- `GuiApp` now treats command `0x8012` as the original main log-screen command instead of stopping the server.
- The rebuilt Debug EXE resource blobs byte-compare identical to all extracted original resources from `DBServer - 2.exe`: icon images, icon groups, menu `109`, dialogs `103` and `129`, string table block `7`, and accelerator `109`.
- The rebuilt EXE has one expected extra linker-generated manifest resource, type `24`, not present in the original extracted resource set.
- Runtime visual comparison against `DBServer - 2.exe` verified the recovered startup window, menus, About dialog, DB login dialog, Status screen, shutdown prompt, exception flow, and stack-dump flow.
- `&Toggle Assert` command `0x800E` remains resource-only/no-op because recovered `WndProc` `0x406770` does not dispatch it.

## Remaining Verification Gates

- Capture any rare error prompts or edge-case GUI states not exercised by startup, DB login, status, shutdown, exception, and stack-dump verification.
- Recover exact `CLink` / `CScreen` lock-object internals and compare live invalidation timing if runtime traces prove the difference observable.
