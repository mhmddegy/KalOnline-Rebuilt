# Knight Shield Smash: static prerequisites

The active 32-bit IDB module and input are the matching `MainServer - 3.exe`, image base `0x400000`, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Before implementation, each range below was compared byte-for-byte between the active IDB and the section-mapped PE on disk. Hashes are SHA-256 of matching bytes; they do not imply runtime verification.

| Address | Length | SHA-256 | Ownership |
| --- | ---: | --- | --- |
| `0x4AEE30` | 100 | `524c58050905203d37da0166cb050ac17f54da619160bb918cd77d5774f8b4f1` | Registration key15 |
| `0x48ECF0` | 32 | `713c7e43fe59244fe1ce0983ecca56f40b8d59256f8d6d1b113283a1ba220deb` | Constructor |
| `0x4BE2A8` | 80 | `d53712e12f7bf4845149132d5c803102d0167a6d5dd1f59daea62cf53e8a5a3e` | Vtable |
| `0x487B40` | 176 | `59cd4fd816326d55ea301e595329fa0a9a811db31ddd6656e231bdbf6d82aad3` | Target admission |
| `0x487BF0` | 248 | `df64378eb172faef8c87f7812dbb4711f9f77e5e33ec743826055b5f07454ae3` | Execute |
| `0x480F80` | 117 | `14d31f0269179ea20f944d568762299f41a09b94d175c5c79ea49f0df0c265d0` | Level chance |
| `0x40297E` | 80 | `93ae8809f9506c23e5455144fc48791004ae9b4b7490b27fa71086c66e15913c` | Type7 factory |
| `0x405DE0` | 53 | `a208f0b9e75d991d2ef3fec82ba929fa83787e4e95b9172dd3ef8530bc539a01` | Type7 constructor |
| `0x407010` | 128 | `f07b5c4c0cd1bf0ceb5e03cae63a097061070ec11b67e321df288db8bf47e843` | Type7 attach |
| `0x4070A0` | 341 | `605c8b0b6e3c750fb64ad572e66134486b770e4b8479a08cf8ac7b557fcb2090` | Type7 duplicate |
| `0x407200` | 80 | `2d765efa11a9302f6a6cb99e8a35fa697e5a5e8ccb4e6e7ca92b09bffa653e8e` | Type7 tick |
| `0x46AE50` | 608 | `b4ab1dadf5a01c2460bd0ad271ae458037a9c2b58b2808a328429f1aa519b51c` | Player combat admission |
| `0x40B280` | 101 | `847ae53ec0d3661dec08f0d670591a0bbf96f4d3cb71cb434a576d0109251722` | Normal actor gate |
| `0x427BE0` | 37 | `52a25c7247418fba8292b08aae6dde1fe65d626588a8d815cb1f33339d0d0a69` | Equipment occupancy |

Class0/index15 vtable `0x4BE2A8` selects admission `0x487B40`, execution `0x487BF0`, MP getter `0x48EFB0`, level chance `0x480F80`, and true preparation `0x406970`. Execution scans `bd`, but unconditionally uses `0x450810` registered-player lookup; the decoded kind is ignored and a monster lookup is not performed. Missing target and denied admission are silent. Admission requires normal source and target, same map, source general bit `0x200` clear, equipment occupancy bit1, sufficient configured MP, target player virtual `+0x3C`, and source permission virtual `+0xB0`. The latter includes PK/duel, terrain and magic-state restrictions.

Once admitted, level chance uses the table shared with [Stun Arrow](ARCHER_STUN_ARROW.md). If it succeeds, the actual instructions `push 3; push 7; call 0x402610; add esp,8` at `0x487C61–0x487C6A` supply exactly type7 and three seconds. Cached decompiler output showing four arguments is incorrect. Successful or failed chance both debit configured MP and emit S2C63 `bddbb` with skill15, source ID, target ID, zero, rank. A successful attach sets ordinary magic bit `0x100`; type7 retains the same refresh history and expiry callback described by Stun Arrow. Player attack permission checks the stun bit, while other player control consumers require further review.

The bounded generated two-player process flow now passes Original, Debug and Release: neutral denial, PK admission, preparation, kind1 with player ID, chance-gated type7, MP58, compact result and natural expiry. Each RNG outcome and full retirement save is validated before retry-dependent repetitions and final MP are normalized. [Evidence](../reverse/knight-shield-smash-runtime/README.md). Other admissions, stun consumers and timing boundaries, live-client use and original SQL remain open.
