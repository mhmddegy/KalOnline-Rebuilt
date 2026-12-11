# GUI Resource Compatibility

## IDA Reference

- Exact unpacked IDB resource payloads are retained in `AuthSvrT-original.res` for IDA-based fixtures.
- Those ten payloads are two icons, menu 109, dialogs 103/129, string block 7, accelerator 109, group icons 107/108 and custom type 255/name 1.
- String ID 103 is `Authentication Server`; ID 109 is `AUTHSVR`.
- `MyRegisterClass` uses `CS_HREDRAW | CS_VREDRAW`, icons 107/108, arrow cursor, `COLOR_WINDOW+1`, menu 109 and class string 109.
- `InitInstance` creates a 624×256 overlapped window at `(0,0)` using extended style `0x300`.
- `WinMain` opens log/status screens at 200×50 and 80×20, then creates the startup thread and runs the accelerator-aware message loop.
- `WndProc` dispatches About, Exit, Clear Login, Shutdown, Log and Status views, Log Flush, Stack Dump, Exception Test and Add Thread. The [application lifecycle note](APPLICATION_LIFECYCLE_COMPAT.md) records the covered menu and window interactions.

## About Dialog

The active IDA `WndProc` calls `DialogBoxParamA` at `0x4033DF` with dialog resource 103 and the main window as parent. The [About procedure](../reverse/function-403690.json) returns true for `WM_INITDIALOG`, allowing Windows to set initial focus. It calls `EndDialog` with the command low word for IDOK or IDCANCEL and returns false for other messages.

The 364-byte IDA dialog payload for type 5, ID 103 and language 2048 remains in the IDA fixture resource set. Its SHA-256 is `A5213E1E0BADBF7C3A25ACEBBCD6487DA654758200C39150B8EB711CF89FBD12`. Use [the PE resource extractor](../../tools/pe/extract_resources.py) to compare payloads.

The startup fixture opens About through menu command `0x0068` in the real application. It checks the repack caption, two static labels, the icon control and the Close button. The fixture normalizes runtime label whitespace and verifies the raw resource separately. Close is IDOK and has initial focus and default-button status. The owner is disabled during the modal dialog and responds again after Close, an explicit IDCANCEL command, and Escape. Run [the startup fixture](../../tests/parity/verify-startup-logging.ps1) with `-VerifyAboutDialog` in either configuration. Exact dialog pixel comparison remains open.

## Toggle Assert

IDA menu 109 exposes Debug → Toggle Assert as `0x800E` at byte offset `0xFE`. Accelerator 109 contains two entries and both target About (`0x0068`). The Clean Repack menu and accelerator retain these command IDs.

The active IDA `WndProc` subtracts `0x800C` from the command at `0x4033B0`. The `0x800E` index is 2, and the dword at `0x403671` points to the default case at `0x4035A4`. That case forwards the original message and arguments to `DefWindowProcA` at `0x4035B4`. The rebuild uses the same default route.

The startup fixture verifies that the enabled menu item exists and its command returns in both application builds. The Debug and Release [Log Flush fixture](../../tests/parity/verify-log-flush.ps1) dispatches Toggle Assert with diagnostics enabled and disabled. In both states it observes the same diagnostics flag, the Status screen still selected, and timer 1 still installed.

## Current Limitations

- [Database Login](DB_LOGIN_COMPAT.md#dialog-fixture) has resource, modal interaction and isolated startup retry coverage in both rebuild configurations. Full startup and matching original-runtime comparisons remain open.
- `CScreen` storage/scroll/paint behavior is statically reconstructed, but exact lock-object layout, destructor behavior, `_vsnprintf` termination edge and live invalidation timing remain pending.
- Menu interactions and rebuilt GDI output have focused coverage. Full original GUI pixel comparison remains open.

## Clean Repack Comparison

Both Win32 application builds link the 24 resources recovered from `AuthServer - 1.exe` after UPX decompression. Icon groups 107 and 108 each include eight images across 16×16, 32×32 and 48×48 sizes. The menu includes Notice, About reads `Kal Authentication Server v1.1`, and the credential dialog is titled `DB Login`. The Yes/No/Cancel shutdown prompt reads `Do you shutdown system?` with caption `AuthSvr`. [Resource inventory](../reverse/RESOURCE_MANIFEST.md)

The original class registration at `0x4034B0` loads groups 107 and 108. Its window creation at `0x403530` uses extended style `0x300`, style `0xCF0000`, and `CW_USEDEFAULT` for X and width. Windows chooses the initial bounds. The readiness line at `0x404484` displays the executable's PE timestamp in Korean standard time. The rebuild displays its own timestamp in that format.

On the comparison host, the original and rebuilt Release windows both measured 1920×1023 with matching edge styles, top-level menu labels and order, and rendered 16×16 and 32×32 class icon pixels. The comparison captured each window's chrome with `PrintWindow`.

Notice Start and Stop follow `0x403927` and `0x403943`. Dialog 9 initializes at `0x403B59`, validates submissions at `0x403CFD`, and uses timer 2 for repeat notices. The original broadcast at `0x415460` writes opcode 12 and format `ds` to registered peers. The timed notice carries `-1`, and the shutdown option carries the delay in minutes. In Debug and Release, `compare-game-copy.ps1 -VerifyNotice` opens the real dialog, verifies its default button and Start/Stop state, and compares the transmitted scheduled notice to the recovered packet layout. An unregistered peer receives no notice. Long-duration timer repeats and shutdown countdown behavior with original MainSvrT remain open.

Status: `implemented-unverified`, not yet 1:1 complete.
