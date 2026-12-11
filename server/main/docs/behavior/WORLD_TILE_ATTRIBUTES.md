# Surface tile attributes

The Clean Repack Main executable matches the active IDB in `CSMap::IsValidTile` at `0x438130–0x4381B1`, `CCellMap::IsValidTile` at `0x4381C0–0x438217`, `CCellMap::GetTile` at `0x438220–0x438245`, and the cell selector at `0x438250–0x4382CC`. Its SHA-256 is recorded in the target context. [Target fingerprints](../../RESOURCES/TARGET_CONTEXT.md)

`CSMap::IsValidTile` divides signed pixel coordinates by 32 using arithmetic shifts and rejects out-of-bounds coordinates before selecting the cell. The surface is 64 cells by 64 cells with 256 tiles per axis in each cell. The cell lookup uses `cellY * 64 + cellX` at `0x43826D`. A missing cell returns false at `0x4381CF`. Each tile uses local, low-eight-bit indices and the row-major attribute index `localY * 256 + localX` at `0x438235`.

The original divides each 32-pixel tile into 16 subdivisions. The selector at `0x438176–0x43818D` computes `((x >> 3) & 3) + 4 * ((y >> 3) & 3)`. The check at `0x4381FB–0x438210` requires `(attributes & (callerMask | (1u << subdivision))) == 0`. The caller supplies the extra attribute bits to reject.

`CSMap::FindSMap` at `0x491080–0x491093` shares one surface registration for the ordinary map IDs below 32. Loading a surface cell at `0x490F89` stores the cell in that shared registry. The world-entry path uses `SetOnMap` at `0x491360–0x4913DF`, which places the actor in the cell. The saved-destination request calls the attribute validator with mask `0x00120000` at `0x46C395`. [World entry](WORLD_ENTRY.md) · [Saved-destination creation](SAVED_DESTINATION_EDITS.md#creation-prerequisites-and-acknowledgment)

Acceptance uses generated version-1 cells. It covers every subdivision selection, caller masks independent of the low subdivision bits, row and cell boundaries, invalid coordinates and surface IDs, and ordinary world entry on terrain that rejects a saved-destination write. Private maps and the original loader's handling of other file versions remain open.

The rebuilt location check shares the placement path's cell selection. The creation request applies the name check first and returns opcode 68 with `{80, 1}` on a masked or unavailable tile. A valid name and tile reach the remaining creation logic, which is open. Both Win32 component harnesses exercise the surface boundaries and confirm that a blocked tile still admits ordinary world entry. The scripted client checks the exact name and tile refusal bytes and fences unexpected database writes.
