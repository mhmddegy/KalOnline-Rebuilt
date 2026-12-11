# DB bulletin startup exchange

The version handler asks for the bulletin at `0x40CF06` when System bit zero is enabled. The outbound frame is `03 00 38`. DB dispatch opcode 16 calls `CPlayer::PKBulletinLoad` at `0x40D549`. The loader at `0x46B530` reads a row count at `0x46B55B`, takes its write lock at `0x46B573`, and adds three strings per row at `0x46B59A–0x46B5CB`. A zero count leaves the cache alone.

The rebuilt DataSvrT service selects up to 20 rows in descending index order. An empty selection sends no packet. A populated selection sends the total length, opcode 16, a byte count, and the three NUL-terminated strings for each row. The fixture observed this behavior using Release `DBSvrT.exe` with SHA-256 `7E865BA12AA494D276A8181E5017F8F38C153F35DC9F86DA70354F3B597ACD50`.

With the original Main process, the relay recorded the request in both disposable SQL runs. The populated fixture returned an 88-byte frame beginning `58 00 10 02`, with the higher index first. Both runs reached readiness with the rebuilt Auth listener, emitted the ordinary Auth and DB close frames, and kept the bulletin rows unchanged. The empty fixture reached readiness without a bulletin reply.

Run `Compare-DataSvrT.ps1 -Bulletin Empty` or `-Bulletin Populated` with the standard executable arguments and an Auth fixture. The relay records `main-to-db-bulletin.bin` and, when populated, `db-to-main-bulletin.bin`. `-ReferenceOnly` runs the confirmed original with the rebuilt peers.

## Cache ownership and readback

The cache is process-wide. The initializer at `0x4AE7F0` constructs it and registers cleanup at `0x4B3440` through `atexit`. The DB load and the update path at `0x46B0C0` take the same write lock. The reader at `0x46B420` takes the read lock, returns quietly for an empty cache, and sends a populated snapshot through the player's client socket.

The readback caller at `0x4555AD` is in player dispatch. It requires an entered player at `0x45558D` and System bit zero at `0x45559D`. The Win32 component harnesses verify the rebuilt cache and client reader with synthetic and rebuilt DataSvrT peers. Matching-original client readback and live updates remain open. [Bulletin cache and client readback](BULLETIN_CACHE.md)
