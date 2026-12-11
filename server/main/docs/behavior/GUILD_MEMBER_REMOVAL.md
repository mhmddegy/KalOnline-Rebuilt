# Guild member removal

The static reference is MainServer - 3.exe with SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Read-only IDA and independently mapped PE bytes agree at image base `0x400000`.

| Range start | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x46119C` | 130 | `976939959f4a1c6c9d73d3610305acb671a3bd2dd13634479c29f5c9cbb594a1` | Localized command and private result |
| `0x414030` | 660 | `fb15d088e4a07ddb8a76a5c2d4fbb26bcd88e9184a361226a1454792e37a7cef` | Removal owner |
| `0x413790` | 160 | `bb8e990f5f9cccff55d7b758a57fb32dcd551f5be1fbcc17b873274333a61ea9` | Rank permission bits |
| `0x416430` | 123 | `7b4ae5faf50f0ff6f4dcc68987ab1419a95a6f580ef8dfc56758aced59faf4cd` | Exact member-name lookup |
| `0x4166C0` | 285 | `925ae374815f8331d6e5e1ac6a789d9551d4bb93f4335307bcca3beb4e8a07c2` | Contribution, level, and member-table erase |
| `0x4167E0` | 394 | `48842db46918e91a8f463f20f8768b16441f938c63c6b34fce01fecf4e0f991b` | Level projection |
| `0x416CF0` | 128 | `dcf58105f3bcf651e1dd20e8479cdfd2162191ef7f01a0df854837de48329f3b` | Linked guild broadcast |
| `0x416D70` | 103 | `9233d91678c9113ca4ffd98b993c505a96c1fd116982bb4cbaa569fb3f69501b` | Actor sight broadcast |
| `0x46AB20` | 101 | `67deb1b9f7ade6ed2ca6c53e06298843e9005a5a866e1db2a03c175890211d83` | Actor guild link release |
| `0x46BBF0` | 71 | `5affa217e40707bfd5dbb05e4bbb581c56e2f0202f4bcee0c24ab131becffba5` | Active ride cleanup |
| `0x4B53D0` | 88 | `eb78b0993f170b0641d78c6a3d29774f7f08a14fef99324777d87d9c1570ebb2` | Missing member and reference logs |

C2S17 chat resolves LanguageMap key 904 at `0x46119C`, after invitation key 903 and before appointment key 905. It splits one ASCII space after the configured command token. The rest of the line is the target name verbatim. `0x4611C0` does nothing when the actor lacks a guild link. For a linked actor, `0x4611DF` calls the removal owner.

`0x414059` finds the actor by persistent PID in the guild member table. A missing member triggers `CGuild::Banish() member find error (gid:%d,pid:%d)` and private S2C94 `bb {0,1}`. The permission request pushes bit index 1 at `0x4140B4`, giving mask `0x02`. Rank 1 has implicit permission. The owner returns private error 22 before target lookup if permission fails. `0x4140F0` searches exact case-sensitive names in signed PID order. No match returns 4. An existing rank-1 target returns 34. Self-removal is admitted for a permitted rank below the leader.

`0x41415F` builds S2C94 `bbs {0,35,targetName}` and `0x414173` sends it to all linked members in member order while the target is still linked. The audience includes the actor and the linked target, even when connect notifications are disabled. If the target is online with a guild ID, `0x4141B0–0x4141F2` clears player guild fields, releases their guild link and removes an active ride. The actor's sight then gets S2C94 `bdssbd {9,targetRuntimeID,"","",0,0}`. `0x414240` decrements the linked-member count. When this reaches zero, `0x414251` logs `CGuild::Banish() player reference error`. This path does not schedule the ten-minute idle deadline that voluntary secession sets. An offline member gets no actor sight or reference operation.

`0x41427D` creates a three-day signed epoch deadline by adding 259,200 seconds to the current time. `0x41429B` sends Data45 `dd {targetPID,deadline}` before `0x4142AA` removes the contribution and table record. `0x4166C0` subtracts an ordinary rank's saved contribution times 10,000 with a zero floor. It recalculates the level and projects it to remaining actors through `0x4167E0`. Rank 6 bypasses the contribution/level path. The wrapper sends private S2C94 `bb {0,36}` to the commander after a successful removal. The target remains connected. Voluntary secession shares the contribution and Data45 formats but uses separate client event IDs and ordering.

The sibling original Data45 owner at `0x417BA0` and rebuilt `CSocket::GuildSeceder` clear both player and membership GIDs and retain the membership cooldown date. This Data operation was verified through rebuilt SQL for voluntary secession. [Data45 evidence](../reverse/guild-secession-data-prerequisites/CONTRACT.md). The new removal fixture will compare the normal Main command with scripted peers. Composed removal reload, active ride cleanup, and wider guild configurations remain open.

The guarded comparison uses ordinary login, guild entry, and world admission for three members and one outsider. It checks permission precedence, leader protection, exact target names, delegated removal of a connected member, leader removal of an offline member, private and public notices, live presentation clear, and two complete Data45 writes. Post-removal commands and reconnect check the target's detached state and the surviving cached roster. It retains raw frames and compares normalized actor IDs and bounded three-day deadlines. The native model covers a contribution-driven tier change and the no-idle-deadline final linked self-removal.


Bounded Original/Debug/Release online/offline process comparison passes; [proof](../reverse/guild-removal-runtime/README.md). Ride and SQL remain open.

Four rebuilt Main/Data Win32 disposable SQL pairings pass online/offline removal and cold reload; [proof](../reverse/guild-removal-composed-sql/README.md).
