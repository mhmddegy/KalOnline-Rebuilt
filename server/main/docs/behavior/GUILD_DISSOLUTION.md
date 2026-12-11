# Guild dissolution

The static reference is MainServer - 3.exe, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The read-only IDA bytes agree with independent PE section mapping at image base `0x400000`.

| Range start | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x4612EA` | 123 | `75448e0664a493d3777bbfe58cd13c1406f63005bdc43cac483cab8247a27dcf` | Configured chat and private result |
| `0x414890` | 667 | `3b69e698c0651465223a3631177e1a5c882c0ced9388e51ca4ae78b6e0d50d07` | Dissolution owner |
| `0x41A670` | 275 | `21cbab10e4eca1e8da65a8fe6b12ff2cbaadd76ee1a7203c30b0594caf9f20fb` | Castle and war reference gate |
| `0x418530` | 88 | `ed8c369e9c4be5552d4f15d2fb0b66c0796874bfccae67ad8c021ea2a538fb17` | Member table clear |
| `0x416D70` | 103 | `9233d91678c9113ca4ffd98b993c505a96c1fd116982bb4cbaa569fb3f69501b` | Sight writer |
| `0x46BBF0` | 71 | `5affa217e40707bfd5dbb05e4bbb581c56e2f0202f4bcee0c24ab131becffba5` | Ride cleanup owner |
| `0x419B30` | 591 | `756449adb42210e7b5172470a5135d438f619873332f61cfa9a0c610c9f14f0f` | Castle startup owner and marker 2 |
| `0x41C490` | 435 | `ca298b977b4dd2a5d29760ce5edd9f2a1774121ce53694cd5796f2a4798b2c68` | War startup reference attachment |
| `0x419710` | 56 | `5ef3e0a9c79afae9f51a76dfbe3022dd97607b28187df81deedbf451a983bd75` | War reference setter |

C2S17 chat loads configured LanguageMap key 906 at `0x4612EA`. It compares the command token after earlier guild aliases, disregards the tail, and is quiet when the actor has no guild link. `0x4148B9` finds the persistent caller PID in the guild member table. If absent, it logs the member-find error and returns private S2C94 `bb {0,1}`. `0x41491F` requires saved rank 1. Rank 2 with permissions still gets `{0,22}`. A matching castle or war association at `0x41493D` returns `{0,107}`.

At `0x41A6D1–0x41A71A`, the gate checks the live owner of any castle with nonzero owning GID and the owner's nonzero alliance reference. It also scans each castle's war list for a matching retained guild pointer at `0x41A74A–0x41A759`. Startup `0x41C5DE–0x41C5F0` attaches the current castle guild when the third War-row DWORD equals the castle owner GID. Thus the ordinary startup-owned guild is already covered by the direct owner check. Castle marker 2 logs the failure and clears the ownership field at `0x419C92`. The rebuild retains successful no-alliance startup owner IDs for this protection. Dynamic war and alliance reference ownership remain unimplemented.

On success, `0x414967` computes the three-day deadline using the current signed epoch and an addition of 259,200 seconds. It then iterates members in signed PID order. An online actor has their guild connection and cached fields cleared and their active ride removed. That actor gets private S2C94 `bb {0,43}` at `0x414A2D`, then actor sight gets S2C94 `bdssbd {9,runtimeID,"","",0,0}` at `0x414A6A`. Everyone linked, including the leader and members with login notifications disabled, follows the same sequence. Offline member records are freed without a client write. No linked client is retired or logged out by the operation.

`0x414AC3` clears the member table. If the linked counter remains positive, `0x414ADD` logs the reference diagnostic. The empty guild object stays cached with the existing 600,000 ms idle deadline from `0x414AEB`. `0x414B0E` sends Data47 `dd {leaderPID,deadline}`; the wrapper then sends private S2C94 `bb {0,44}` to the commander. Data interprets the first DWORD as GID. The ordinary guild leader's PID equals GID; the rebuild requires that identity before removing a guild and returns result 22 for inconsistent saved leadership. No difference is claimed for the ordinary equal-ID path pending runtime comparison.

The original Data47 parser at `0x411C6E` calls `0x417C90`. Rebuilt `GuildService::GuildDissolution` deletes the guild, sets the matching GuildMember rows to GID 0 with the deadline, and clears those Player rows' GIDs. It gives no reply. These composed persistence effects, active ride cleanup, and dynamic war/alliance cases remain open. [Sibling Data47 entry points](../../../DataSvrT/docs/behavior/OPCODES_40_49_GUILD_ADMIN.md).

The guarded ordinary profile checks an outsider, a delegated officer, the leader, a second linked member, and an offline cached row. It verifies private notice and sight order, bounded Data47, commander completion, and continued guildless sessions. The protected profile preloads synthetic castle 9001 with the same guild's inline snapshot and expects refusal 107, retained status, and no mutation packet. Both profiles retain raw frames. The native model additionally checks strict cache expiry and the inconsistent-leader guard. Original, Debug, and Release process verification is pending.


Ordinary and startup castle refusal bounded Original/Debug/Release comparisons pass; [proof](../reverse/guild-dissolution-runtime/README.md). Inconsistent leader IDs remain guarded, and dynamic references/SQL remain open.
C2S46 mode 16 also invokes dissolution from the entered guild menu. The 88-byte branch at `0x454DE2` hashes to `0d7a0a43969af1acd51f43a32ebfd7ad2dfe71d898a52ecc095e90e15213bc44`. The 41-byte reply owner at `0x455553` hashes to `1760332d23fbc1cc0c28171ffe0dab9a1156c61ffc4ffa49e27aa7e5f9049616`. Both ranges match the D7 PE and active IDB. The mode reads no extra fields. A null guild link sets result 1 at `0x454E2B`, which the reply owner emits as private S2C94 `bb {0,1}`. The chat alias remains quiet for the same state. The shared owner and result path give a linked player the same effects and reply codes on either entry point.

C2S46/16 menu path also passes bounded Original/Debug/Release comparison; [proof](../reverse/guild-dissolution-menu-runtime/README.md).

Four rebuilt Main/Data Win32 disposable SQL pairings pass detachment and cold reload; [proof](../reverse/guild-dissolution-composed-sql/README.md).
