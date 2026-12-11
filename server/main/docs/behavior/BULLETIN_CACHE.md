# Bulletin cache and client readback

## Database load

After accepting a DB version, Main requests the bulletin when configuration System bit 0 is set. The write at `0x40CF06` sends the empty DB opcode `56` frame `03 00 38`. The same check runs on a later accepted version exchange.

DB opcode `16` reaches `CPlayer::PKBulletinLoad` through the dispatch call at `0x40D549`. The loader at `0x46B530` reads a byte count at `0x46B553–0x46B55B`. Each row then supplies three NUL-terminated strings. DataSvrT orders them as `NameGuild`, `NameCatch`, and `NameAssassin`. The sibling query selects up to 20 rows in descending index order and sends no frame for an empty result. Its three SQL string binds each allow 17 bytes including the NUL. [DataSvrT writer](../../../DataSvrT/src/DBSvrT/net/DBSocket.cpp#L2833) · [Archived DB contract](../../../DataSvrT/docs/behavior/OPCODES_52_56_PLAYER_PK_BULLETIN.md#opcodes-55-56-pk-bulletin)

A zero count returns at `0x46B562–0x46B564` without modifying the cache. A nonempty batch takes the write lock at `0x46B573` and appends the rows at `0x46B5CB`. The insertion helper takes the list end at `0x4727B4` and increments the count at `0x47575B` for each row. Repeated batches append in arrival order and preserve duplicates.

## Fixed row representation

The loader zeroes a 51-byte scratch row once per nonempty batch at `0x46B569`. The helper at `0x46B2C0` clears three consecutive 17-byte slots. The loop calls `GetString` for the three slots at `0x46B595–0x46B5BA`. `GetString` at `0x497620` copies through the first NUL and leaves the remaining bytes in each slot untouched. When a field in a later row is shorter, bytes after its NUL can retain data from an earlier row in the same batch. A new batch starts with zero-filled slots.

The cache is shared across client sessions and lives for the process lifetime. Its initializer at `0x4AE7F0` constructs it and registers the cleanup routine at `0x4B3440` with `atexit`. The separate live bulletin producer at `0x46B0C0` shares the write lock and applies its own 20-row limit at `0x46B1E5`. That limit belongs to the live producer. The DB loader appends without applying it.

## Client readback

Client opcode `79` enters `CPlayer::Process` at `0x455581`. The handler requires `(playerBits & 9) == 8` at `0x455587–0x455590`, which selects an entered character whose deletion bit is clear. It then checks System bit 0 at `0x455597–0x4555A0`. It reads no payload and calls the cache reader at `0x4555AD`.

`CPlayer::PKBulletinInfoSend` at `0x46B420` takes the read lock at `0x46B430` and returns quietly when the cache is empty. It writes client opcode `12` at `0x46B45B`, serializes each 51-byte row in cache order using the helper at `0x47A260`, and writes the count at `0x46B4DF`. The frame is queued through `CSocket::Send` at `0x46B50F`.

| Decoded frame offset | Width in bytes | Value |
| --- | --- | --- |
| 0 | 2 | Little-endian total frame length, `4 + 51 * count` |
| 2 | 1 | Opcode `12` |
| 3 | 1 | Row count |
| 4 onward | 51 per row | Three fixed 17-byte fields in DB field order |

## Rebuild scope and verification

The rebuilt parser rejects an invalid batch before publishing any rows. It requires each terminator within its 17-byte field and checks that the declared rows consume the complete frame. The cache preserves the earliest 156 rows within the 8000-byte client frame capacity. [Rebuilt protocol codec](../../src/MainSvrT/protocol/Bulletin.cpp)

Both Win32 synthetic fixtures checked the startup request, empty cache silence, a zero-count batch preserving existing rows, entered-only readback, feature-disabled silence with a populated cache, duplicates, and exact padding within and across batches.

Both Win32 component harnesses read the seeded bulletin after both entries against rebuilt DataSvrT in Debug and Release. They verified the complete client rows and that the disposable SQL values stayed unchanged. The sibling fixture used DataSvrT commit `33923da`.

| DataSvrT Win32 build | SHA-256 |
| --- | --- |
| Debug | `D131BDAE0F0C3ADF9701FCAB993BB08E2B1E71F95A6711DA47FA4FC6B8F451D3` |
| Release | `4C1201965C29223D8E11B29EB3C047A9E9E4839974DFAA6F13D1A89567C09C9E` |

The existing matching-original startup trace verifies the DB exchange. Matching-original client readback and the separate live bulletin producer remain open. [DB startup trace](DB_BULLETIN.md)
