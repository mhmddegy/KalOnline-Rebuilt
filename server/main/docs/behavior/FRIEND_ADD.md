# Friend addition by name

## Original routing

Entered-client opcode 64 mode 0 reads a NUL-terminated name within a 17-byte window at `0x4675FE`. The validator at `0x497B80` requires a nonempty value and accepts alphanumeric single bytes and `_ < >`. Startup initializes the double-byte lead table from the Windows ANSI code page at `0x4976A0`. The self comparison at `0x467621` and loaded-player name lookup at `0x450890` compare exact spelling. Loaded names enter their registry during character load at `0x452536`.

A loaded match checks room for another entry before checking for a duplicate ID. On success, Main stores the entry, sends DB opcode 29 mode 0 with `dbds` at `0x467767`, then sends client opcode 18 mode 0 with `bdsb` at `0x46778B`. The DB receives the owner PID, mode, friend PID, and name. The client receives the mode, friend PID, name, and online flag.

A load-registry miss sends DB opcode 29 mode 2 with `dbs` at `0x4677F2`, containing the owner PID, mode, and requested name. DataSvrT looks up an active player by name under the database collation and sends opcode 24 with `dbds`, echoing the owner, mode, result PID, and requested name. The Data query is at `0x4155BF` and the reply at `0x4155E8`. Main accepts the result through the registered owner, applies the same capacity and duplicate checks, queues persistence, and resolves current presence by name at `0x467BD0` before the client notice.

| Result | Client effect |
| --- | --- |
| Invalid or exact self name | Quiet |
| Capacity reached | Opcode 68 with category 83, result 0 and the name |
| Already cached | Opcode 68 with category 83, result 1 and the name |
| Name lookup returns PID zero | Opcode 68 with category 83, result 2 and the name |
| Successful addition | Opcode 18, mode 0, friend PID, name and online flag |

## Static comparison and acceptance

The confirmed Clean Repack Main executable matches the active IDB at `0x4557A7–0x455863`, `0x4675E5–0x46780D`, `0x467A4B–0x467C6B`, `0x497B80–0x497C17`, `0x4976A0–0x4976FF`, and `0x450890–0x450907`. The hash-verified Clean Repack Data executable has the insert path at `0x41554F–0x415585` and the lookup and reply path at `0x41558A–0x4155F0`. The insert persists owner PID, friend PID, and name and produces no DB reply.

## Rebuilt verification

Both Win32 harnesses verified a loaded-character addition, offline lookup and persistence frames, missing and duplicate notices, the capacity result before duplicate detection, and quiet invalid and exact-self requests. DataSvrT commit `1b0e81d` binds the ANSI names for lookup and insertion on operation-local statements. Its direct disposable tests verified the active-player filter and literal name storage.

Both Main win32 harnesses passed with the rebuilt Debug and Release sibling configurations. Each run added an offline friend for the selected owner and preserved the other owner's rows. The composed test also removed a different friend, verified both effects in SQL, restored the fixture rows, and matched the full catalog to its seed. Matching-original runtime comparison remains open. [Fixture procedure](../../tests/unit/README.md#live-datasvrt-fixture)
