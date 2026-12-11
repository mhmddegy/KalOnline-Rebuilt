# Weapon enhancement materials and attempts

The active Main IDA and matching x86 `MainServer - 3.exe` agree in the 14 PE ranges below. The image base is `0x400000` and SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The [C2S91 dispatcher, item lookup and destruction metadata](EQUIPMENT_RECOVERY.md) were recovered with mode0.

| Address | Bytes | SHA-256 |
| --- | ---: | --- |
| `0x429E60` | 324 | `c01d6026bdd9aa50adfbf1a09ec54ee68f71f68276aecd339dcf6ad5029b4928` |
| `0x429FB0` | 850 | `18c38d0ab582311a88524dba473d5632fbfc84cd61ec8ce8c8cf3bfd28e02590` |
| `0x427430` | 111 | `4b9ebff88e4bcde04316db0771e8da7c207d1ad95415aa80a778b64bc20ee23a` |
| `0x4275E0` | 477 | `2339239e5fbfba7dd34e0d4d263c394f8aab0166c9ec0f492ca11a146b211648` |
| `0x4B6C98` | 8 | `5cd57e1706ac2e75887a5637340107a5b9ace92a41682b270ca366fcd7b3675a` |
| `0x4B6D20` | 12 | `d01703b40c08b243fff7f7d17b8a9283d9200c9a30628991a8e7779c455ddced` |
| `0x406E10` | 41 | `a1deec01793ea19149d66e9da785fb43d2f58b9169dcf2c272c9400ae6d590b5` |
| `0x496C80` | 77 | `42529c86878916e42c9884fe8a1b6a779bfa5cb060d9f5c2fdc8c7d5199cf8d6` |
| `0x45D1E0` | 131 | `6b8f95018e1f8d1e17fb5c4094d7e885c55f22838c8978e969ec18ddd2196e71` |
| `0x45D140` | 75 | `229651426bbf2674f88f1d681908c7a3f84b74dbbb3ab0d0b45c8ffa6ae9770c` |
| `0x42DB00` | 533 | `fc09fc3969224904dc8589ec0ebd7e3857184003aa58f4005c5d35b061822f80` |
| `0x4D5E40` | 80 | `bb9b432de4ed5941be20ee44e95e307211c21c58d4ab737cbbdd55301c6873fa` |
| `0x4D5E90` | 80 | `81a234633211c721a8c32830a6cc7a67d5c6b07eacde2274c76001c4573652b9` |
| `0x4D5EE8` | 80 | `370cd24848cfc558610d3cbc8fdf613a75a68d11d075592538b799f5f1654c40` |

The weapon vtable at `0x4B6C50` points `+0xD4` to `0x429E60` for material and `+0xD8` to `0x429FB0` for an attempt. Both require an owned unworn weapon, effective grade at least40 and the entered C2S91 phase. The corresponding slots of the other ordinary equipment, General, Quest, Money and cocoon vtables are empty. The chance arithmetic uses the two DWORD tables at `0x4D5E40` and `0x4D5E90`: index is `min(UpgrLevel,19)`, chance is `base[index] + UpgrRate * increment[index]`. The live fields are `weapon+0x7C` and `weapon+0x80` respectively.

Mode1 stays quiet at chance100 or higher. It looks for the first owned prototype517 stack with signed quantity at least the requirement from the 20-DWORD table at `0x4D5EE8`. It never combines stacks. On success the quantity callback debits with reason46, then `0x429F88` increments the rate and writes Data28 `ddbb {IID,ownerPID,1,newRate}`. `0x427430` sends S2C92 using the complete 26-byte weapon row at `0x4275E0`. This mode neither tests the weapon enhancement limit nor consumes RNG.

Mode2 requires `UpgrLevel < ExtraAttack`, or `UpgrLevel < ExtraMagic` for a wand. It then looks for the first owned prototype31 stack with signed quantity at least `1500 * (UpgrLevel + 1)`. This lookup does not use the wallet reference cached for shop operations. Missing funding is quiet. If funded, it calls the shared inclusive `Random(1,100)` at `0x42A095` even at guaranteed chance100. The random owner uses the unshifted DWORD draw modulo100 plus one. If the draw exceeds chance, it makes one further draw. Only the branches below change state.

| Result | Effect and output in order |
| --- | --- |
| First draw at or below chance | Debit Money reason47, set rate0 and increment level, Data28 type2 with new level, S2C92 full row. |
| Secondary draw 1–60 | Debit Money reason47, then S2C67 `b {81}`. Level/rate stay unchanged. |
| Secondary draw 61–90 | Reset rate to0 and decrement level to a floor of0, Data28 type2 with resulting level, S2C92 full row. No debit. |
| Secondary draw 91–100 | S2C68 `bd {82,IID}`, Data3 reason47 with all three original weapon metadata words, unlink and dispose of the weapon. No debit or standard S2C8 item-removal frame. |

The production DataSvrT handler reads the same Data28 `ddbb` frame. Type1 updates UpgrRate and writes audit13/46. Type2 updates UpgrLevel, resets UpgrRate and writes audit13/47. Actual composed SQL verification for this Main entry point remains pending.

Native checks inject independent raw draws only into the pure outcome model and preserve the exact first/second draw count for all branches. The guarded process fixture uses a grade40 weapon at level0/rate0, one material to reach chance100, positive ExtraAttack and an ordinary wallet. It establishes the zero-RNG material stage and a naturally guaranteed success while still admitting the original production RNG call. Runtime coverage of nondeterministic failure branches remains separate.

Run `Compare-Bootstrap.ps1 -VerifyWeaponEnhancement -CasePattern 'running-client-weapon-enhancement-*'` with the matching original and rebuilt images. The guaranteed profile checks the two Data28 field types, full S2C92 rows, reason46 and reason47 debits, the chance cap with material still present, and the weapon limit with ample Money still present. It also checks that adding material is still allowed at the weapon's level limit. The insufficient-money profile prepares the same chance100 and checks that 1499 Money cannot fund the 1500 attempt. Both include loaded-only and undergrade controls and ordinary retirement.

Bounded Original/Debug/Release guaranteed and insufficient-money comparisons pass; [proof](../reverse/weapon-enhancement-runtime/README.md). Random failure outcomes and SQL remain open.
