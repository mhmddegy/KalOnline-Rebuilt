# Screen Buffer Boundaries

The active IDA `CScreen::Open` at `0x413A30` uses a row pitch of `(width + 8) & ~3` and zeroes the backing buffer. The first four bytes of each row hold its COLORREF. The text occupies up to `width` bytes and is followed by padding. These widths are 80 for Status and 200 for Log.

| Operation | Active IDA evidence |
| --- | --- |
| Formatted row | `CScreen::Add` calls the legacy `_vsnprintf` at `0x413B4B` with `width` as the limit. A row can contain all `width` text bytes. |
| Plain row | `CScreen::AddString` calls `strncpy` at `0x413BF4` with the same width. `CLog::AddV` uses this path at `0x41086B`. |
| Rollover | `0x413AF3` and `0x413BA0` move exactly `(height - 1) * pitch` bytes toward the first row before reusing the last row. |
| Clear | `0x413C1A` resets the row count. |
| Paint | `0x413C30` selects the newest rows that fit in the client height divided by the font height and draws them at X zero. |

The rebuild's formatted writer uses a size of `width + 1` with `std::vsnprintf` so the terminator lands in the row padding when the text fills the width. Plain rows use the native `strncpy` limit. Both writes share the same rollover logic. Log files retain the full formatted message produced by `CLog` before screen clipping.

## Lock Diagnostics

`CScreen::Lock` at `0x410C90` and `Unlock` at `0x410CB0` use the embedded `CIOCriticalSection`. Enter tries the Windows lock before blocking, logs the two previous caller addresses and calls `EBREAK` if the first is still set. Leave calls `EBREAK` for a missing first address, then clears both addresses. The screen destructor at `0x413A23` calls the critical-section destructor, which checks for a held lock before deleting it. See the [IDA calls and instructions](../reverse/ebreak-call-sites.json).

The rebuild applies the owner checks at the explicit screen lock used by Log and Status. It retains its internal Win32 locking around storage access, including painting. The rebuilt callers can produce different return addresses due to the toolchain and C++ lock guards. The Debug and Release Win32 `-VerifyScreenLock` fixture verifies that normal Log and Status updates produce no diagnostics, disabled recursive entry produces no artifacts, and enabled recursive entry writes the owner row and archives one `EASSERT` report and x86 minidump. The test balances both acquisitions and verifies the added row remains readable. A native runtime comparison remains open.

## Rendered Rows

The [Release capture](../../tests/parity/screen-boundaries-reference.json) records formatted inputs of 79, 80 and 81 bytes rendered as 79, 80 and 80. Clearing the buffer leaves only the next short row visible. Adding 54 log rows retains the newest 50, starting with `rollover 04`. A client area three and a half lines high draws just the last three rows at offsets 0, 16 and 32 on this host. They are the info, normal and error rows with COLORREFs `0x00FF0000`, `0` and `0x000000FF`. The error row renders 200 bytes and its file contains all 201 input bytes. Both Win32 configurations pass. The fixture records actual GDI draw calls in metafiles. Pixel and interaction comparison still needs an original executable matching the active IDA image.
