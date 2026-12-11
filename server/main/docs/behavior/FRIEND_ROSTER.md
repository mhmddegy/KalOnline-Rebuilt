# Friend roster and presence

## Original packet paths

When system flag `0x40` is set, world entry sends DB opcode 29 with the entered character's persistent ID and mode 3. The gate and send are at `0x458526` and `0x45853B`. DataSvrT selects up to 30 friend rows for that persistent ID and sends opcode 24 with the persistent ID, mode 3, a byte count, and repeated friend ID and NUL-terminated name pairs. The DataSvrT handler at `0x415500` sends a reply only for a nonempty list. [DataSvrT friend service](../../../DataSvrT/docs/behavior/OPCODES_29_35_SOCIAL_SESSION.md)

The Main DB dispatch at `0x40D770–0x40D7CE` reads the owning persistent ID and mode, checks system flag `0x40`, and locates the loaded owner before invoking `CPlayer::FRDProcess`. Mode 3 reads the count at `0x467C7F`. Each row's name is terminated at 16 bytes at `0x467DC3`. The handler caches each ID and sends client opcode 18 with mode 2, count, and the ID and name pairs in arrival order at `0x467F90–0x467FD5`. An explicit zero count logs an error and produces no client frame. An attempted duplicate cache insertion or insertion past 30 records reports an error and uses close and logical logout reason 1 at `0x467EBB/0x467ED1` and `0x467F41/0x467F57`.

An entered character can request presence with client opcode 64 and mode 4. The dispatch checks the entered player state and system flag `0x40` at `0x4557A7–0x45581F`. Mode 4 traverses the cached ID map at `0x468068–0x468173`. For each ID the persistent-player lookup at `0x4680CF` determines whether to emit a status of one or zero. The reply at `0x468190–0x4681D5` is client opcode 18 with mode 3, a byte count, and repeated four-byte IDs and one-byte status values. An empty cache produces no reply. Presence uses the persistent registry that the load path populates at `0x457F1F` and `0x4523A1`, before the separate world-entry request.

The authenticated Clean Repack Main executable SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Its encoded instructions match the active IDB ranges `0x458526–0x458549`, `0x40D770–0x40D7D2`, `0x467C6C–0x4681E8`, and `0x4557A7–0x455863`.

## Rebuilt verification

Both Win32 harnesses verified the entry request and roster arrival order, ID-sorted presence, the feature gate, and routing to the registered owner. A loaded-only second character appeared online before world entry and offline after its connection closed. Synthetic replies with a missing owner, zero count, or truncated row produced no client roster. A duplicate triggered the reason-1 close hint and one logout and property save.

Both Win32 configurations of rebuilt AuthSvrT and DataSvrT delivered only the two seeded friends for the selected recipient. Presence reported both offline in these live runs, and the final SQL snapshot preserved all friend rows, including the other owner's sentinel. The combined tests also passed mailbox, saved destinations, and Auth failover and kick.

The bounded decoder ignores an oversized individual roster batch before filling the cache. The same-session cache guard handles capacity across accepted batches. Matching-original runtime comparison remains open. [Friend addition](FRIEND_ADD.md) · [Friend removal](FRIEND_REMOVAL.md) · [Fixture procedure](../../tests/unit/README.md#live-datasvrt-fixture)
