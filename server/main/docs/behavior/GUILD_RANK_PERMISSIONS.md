# Guild rank permissions

The matching Main `MainServer - 3.exe` SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Read-only IDA bytes match the independently mapped PE in these ranges at image base `0x400000`.

| Range start | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x454CD5` | 179 | `7e05cb4b4128cdc6f1a8925e9474b483dfe0e0c99a8519b5f4a4d7c2ea4de6ee` | Entered C2S46 mode 13 |
| `0x415260` | 212 | `7b894b2250efdd62d8e508bc99a029bf328e2a4b3fa8fa704cb5ecff2e1f8989` | Write five permission masks |
| `0x415170` | 142 | `ad779dfdcf98ba43438b13ac81b69d95e63b2d2dec472aad9fca75dc0fcb2020` | Leader permission readback |
| `0x413790` | 160 | `bb8e990f5f9cccff55d7b758a57fb32dcd551f5be1fbcc17b873274333a61ea9` | Consumers of each rank's stored mask |
| `0x455553` | 46 | `254080e1c92ba9f5e1fba8811d1c562729da30fa1cc66a1ebef75fde6b3329a7` | Private guild result packet |

The entered request is mode `13` and five DWORDs in deputy, centurion, group leader, regular, and temporary rank order. The `ddddd` scan at `0x454D05` fills all five fields and the dispatch retains the caller's guild association until the `0x415260` handler returns. The original comparison at `0x415282` checks that the sender's persistent PID equals the associated GID. The same test controls mode 7 readback. A missing association yields `1`, and an associated non-owner yields `22`. The rebuild also confirms that the sender still owns the matching live membership session.

On success, the original stores all five DWORDs verbatim at `0x41529E–0x4152CE`. It then queues Data51 `dddddd` at `0x415317` with the owner PID, which equals GID, followed by the five stored masks. The shared dispatch sends private S2C94 `bb {0,47}` after this write is queued. The route has no guild-wide notification or Data reply. Later reads use the updated cache. Rank-specific actions, including [daily-message changes](GUILD_DAILY_MESSAGE.md), consume the same live masks.

The sibling `DBSocket.cpp` dispatch and `GuildService::GuildSetRankPermissions` consume the six DWORDs and update five columns under the supplied GID. Native tests use synthetic masks, including high bits, and check incomplete request rejection, session/owner gating, cache readback, and literal Data51 bytes. The normal-entry bounded process comparison passes matching Original/Debug/Release; [proof](../reverse/guild-rank-runtime/README.md). Debug/Release disposable SQL update and cold reload also pass; [proof](../reverse/guild-rank-sql/README.md). Broader failures remain open.

## Disposable SQL acceptance case

The rebuilt DataSvrT `CSocket::OnRead` routes `51` to `CSyncPacket::QueueCommand`, independently of the keyed player-load queue used by Data1. A completed Data1 can therefore precede the Data51 SQL write. The fixture should wait for the target masks on a bounded sequence of Data1 detail reads before driving a fresh character selection. `AppendGuildInfo` loads `Guild` by GID and serializes columns 12 through 16 as signed DWORDs in the same order. Fresh character selection should consume those exact masks after the ordinary guild calendar expires the idle cache. The SQL audit should show one write to the owned guild, preserved unrelated columns and foreign guild rows, and unchanged membership.
