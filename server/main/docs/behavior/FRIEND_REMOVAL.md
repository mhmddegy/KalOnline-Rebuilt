# Owned friend removal

The entered-client friend dispatch at `0x4557A7` checks the player state and system flag `0x40`. Client opcode 64 mode 1 at `0x46781B` reads a byte count and the corresponding little-endian persistent IDs. The count check at `0x467833` permits 1 through 30.

The loop at `0x46789B–0x467995` reads the IDs in request order and looks up each ID in the current character's cache. It erases a hit at `0x46797F` and appends the ID to both replies. Repeated and missing IDs therefore contribute no additional entries. The erase helper at `0x471920` removes the matching map range.

An empty hit set produces no output. Otherwise Main sends DB opcode 29 with format `dbbm` at `0x4679DA`, containing the owner's persistent ID, mode 1, count, and the removed IDs. It then writes client opcode 18 mode 1 with the same count and IDs at `0x4679FB–0x467A37`. Presence queries use the reduced cache immediately.

The hash-verified Clean Repack Main image matches the IDB at `0x4557A7–0x455863`, `0x46780E–0x467A47`, and `0x471920–0x47196F`. In Clean Repack `DBServer - 2.exe` with SHA-256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`, the loop at `0x41561F–0x415659` runs one `DELETE Friend WHERE [PID] = %d AND [FPID] = %d` per matched ID. The query string is at `0x42CF94` and the call at `0x415651`. The branch returns without a DB reply. Rebuilt DataSvrT uses the same owner and friend predicates. [DataSvrT friend service](../../../DataSvrT/docs/behavior/OPCODES_29_35_SOCIAL_SESSION.md)

## Rebuilt verification

The rebuilt decoder validates the complete count and ID payload before touching the cache. Both Win32 harnesses checked that a truncated batch leaves the cache intact. The accepted batch produced exactly the first matching IDs in request order on both streams. Repeat removals and empty presence stayed quiet. Matching-original runtime comparison remains open. [Fixture procedure](../../tests/unit/README.md#live-datasvrt-fixture)

Both Win32 harnesses passed against the rebuilt Debug and Release AuthSvrT and DataSvrT. Each run removed one seeded friend after reentry, reported the remaining friend offline, and verified that DataSvrT deleted only the selected owner's row. The other owner kept its row with the same friend ID. The runner restored the deleted fixture row before comparing the full disposable catalog.
