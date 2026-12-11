# Paid death buffs

The matching Main Original SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Read-only IDA and independent PE mappings agree at image base `0x400000`.

| Range start | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x4535A4` | 77 | `17a13a59c5968413014f1bae8b66bebe6ffb6fd402bc4ecff8e0f4ba0c8aab74` | Entered C2S83 scanner |
| `0x46BDC0` | 407 | `6ea7dd7ef85dc5646be31649db47359263894e0b3b553b02511901905cb9b057` | Price, wallet and effect request |
| `0x4065D0` | 84 | `0fe43529b88f5ebb836591dd7838da60a9937251945a6815bceb51ae22ade682` | Effect constructor |
| `0x4B49A8` | 28 | `102f56408543b9b5d9618c0159729e556df9766eda4f40bc9e41ccbaeb4373e4` | Relative effect callbacks |
| `0x46B390` | 141 | `96398a019cd9c3931c2fa90d2d995382790394423f298ef687d8ff748c13cddc` | Fresh effect admission |
| `0x409750` | 47 | `bf6a5a585191f7118bcd3c04ebfb4ee8598bb97ddd8feb36edabbd01b8f38c43` | Loaded callback |
| `0x409780` | 88 | `eda0929b59a1f62a9222bf80f8866d7bb5d191e2f1ac6073069d325935d9c3e7` | Fresh callback and Data insert |
| `0x4097E0` | 79 | `fa25b4984e74f569582864f5207290c79a98b26d3f5941721ff3ab4475456228` | Remove and Data delete |
| `0x409830` | 106 | `786638ab1010a116cd2da7b57af437cd1ff35b3b316450ef41083f2cf134086a` | Countdown and periodic Data update |
| `0x4098A0` | 54 | `75aee40b5b30ca5f9aaee762c631d87250143933819350e206f043373d3e7698` | Retirement save |
| `0x451DE0` | 139 | `199e34005aa398a7e781775bf029f131c16393897d241826c6470fab2b21a010` | Extended state add notice |
| `0x451EB0` | 143 | `4fa6e096d7e01263826eed6b27755492d84aa0b3bd894286b2d9773b55c3fe14` | Extended state remove notice |
| `0x451ABF` | 370 | `d1eeeb9084ba06e99096c06563af44500a88d1c92f38ed3021f069192b7b5939` | Lethal-hit effect consumers and group removal |
| `0x4643A0` | 426 | `54456952bc58266ca026f85143a4f39bd4e6df498e4b0e83913d419eca9cb4f2` | Revival EXP penalty |

Entered C2S83 reads `bb {selection, hours}`. The selector is `0` or `1`, the duration is `1`, `3`, or `5` hours, and the level is at least six. `0x46BE03–0x46BE49` quietly refuses the selected effect when its matching extended-state mask is already set. Missing Money or a signed quantity below the price is quiet. The price is `hours × floor((11 for selection 0 or 6 for selection 1) × level² / 2)`, followed by integer `×9/10` for three hours and `×8/10` for five. A level-six purchase costs 198 or 108 Money for one hour, 534 or 291 for three, and 792 or 432 for five. `0x46BF02` debits with item reason `39` before fresh effect admission or allocation. A denied admission after debit does not issue a refund. For these group-64 objects the shared admission rejects ordinary Magic State `0x80000`; the other shared guard tests effect group 4 and therefore does not block these two types.

`0x404C8E` and `0x404CE5` pass group `64` and respective extended masks `0x80` and `0x100` for types `16` and `17`. The duration is `3600 × hours`. The owner keeps the relative DWORD countdown in the ordered effect list. Fresh attachment sends S2C68 `bId {74,mask,remaining}` and Data25 `dbdb {PID,type,remaining,0}`. Loaded attachment uses the same client packet while the original decoder relinks the effect without a Data insert. `0x409830` decrements once per visit, queues Data25 mode `2` at nonzero multiples of 60, and uses the ordinary removal callback at zero. Removal emits S2C68 `bI {75,mask}` before Data25 mode `1` with the remaining DWORD. Retirement queues the current remaining duration with mode `2` and sends no removal notice.

Lethal damage at `0x451AC9` and `0x451B2A` skips the additional counted-death increment when type 17's low DWORD mask is set. `0x451BE6` checks type 16 and sets transient mask `0x80` for the next applicable revival, where `0x464458` halves the ordinary EXP penalty. `0x451C2C` removes group 64 on death. The original ordinary revival and stat reset masks retain group 64, at `0x4645EC` and `0x465290`. The monster EXP bonus call frames at `0x43EF4C` and `0x44E380` place those numeric literals in the high DWORD and use different extended-state flags. The separate event consumer at `0x464F96` belongs to the unresolved C2S68 event route.

Focused acceptance covers the wallet debit, duplicate and affordability gates, both effect masks, ordinary retirement, load and countdown, the existing monster/PvP death lane, and the next qualifying revival. Bounded Original/Debug/Release purchase, affordability and reload process comparisons pass; [proof](../reverse/paid-death-buff-runtime/README.md). Original death-path runtime, composed SQL, specialized lethal branches, event consumer and concurrency remain open.

Ordinary monster death and revival with neither, either or both buffs passes bounded Original/Debug/Release process comparison; [proof](../reverse/paid-death-lethal-runtime/README.md). Other lethal branches and composed SQL remain open.

Four rebuilt Main/Data Win32 pairings pass purchase, Data25 persistence, retirement and cold reload with disposable SQL; [proof](../reverse/paid-death-buff-sql/README.md).
