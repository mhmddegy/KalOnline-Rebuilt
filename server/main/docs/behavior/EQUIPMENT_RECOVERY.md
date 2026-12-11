# Equipment recovery

The active Main IDA and the matching x86 `MainServer - 3.exe` agree over all 28 ranges below. The image base is `0x400000` and SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The captured instructions, vtable slices and tables were checked against independently mapped PE bytes before implementation.

| Address | Bytes | SHA-256 |
| --- | ---: | --- |
| `0x453D84` | 88 | `6e8057271792ec2d14a072afdf24f1ab44125bb16c0a0e9d00c3b3062ff11dca` |
| `0x45E0A0` | 197 | `7b897ebf4e6defa52d1b2be1f338dc322cc04a1bc2965faa2c7c9fa943547942` |
| `0x425D00` | 604 | `49c6c7b3f9cf7ca7314e96cf977d7d5a93492bd07e3d604d3da68bb564a0f462` |
| `0x4295B0` | 55 | `4be75923eb26de88fd34af700c1a73472ae099e1f72faf66cf987e46ac09d2db` |
| `0x429D50` | 265 | `fc58051b830ce45c3a94bce518f014e275153306aa03da90e9c3a15321437e80` |
| `0x42BC70` | 347 | `b73d1e463068352502048c26d2003dea8d2261311f9ba043eca087b86629fbed` |
| `0x42CE90` | 115 | `5e65fb664ca55759b4980ac33aaf5aca1199b8449f4e8e6a1c52d1b70786a008` |
| `0x427C00` | 338 | `ed1167239d909f1828ead293f3fca6411d607a026071fe616125062d683f4f77` |
| `0x42A8F0` | 284 | `1c25eaa8c106cff172ca50b52d52475be8760292f6dae46a60e88ce2a068fb8a` |
| `0x42C560` | 214 | `047e330a79cd4ed36e2d73c2bb379b2e1acbba70a98728c3394662372a1bcf5c` |
| `0x45DE10` | 383 | `b90a646a182a31ad16270b95089a91a220b11f4d5a8312ef0d679dd2db1321b7` |
| `0x4274A0` | 122 | `e9148e6d26d0cc53e1d986893b838638949b7502dcd085908ebd227ece54d435` |
| `0x45D140` | 75 | `229651426bbf2674f88f1d681908c7a3f84b74dbbb3ab0d0b45c8ffa6ae9770c` |
| `0x41D98C` | 33 | `4cbe76393b9e738d71623d65fd4636da08e50e1e7cd3c0595ea4da1d34c71b62` |
| `0x4AD7F5` | 44 | `950b0a99cbdc15a0022fd3ac756fdd2b21954deb56612b3239fb5715a124b858` |
| `0x4D5F38` | 84 | `d84f3f33389450884914761aab8892ce59e360a186a15ccfba6cfafcd6c808e6` |
| `0x4D5F90` | 84 | `4db9bc200aac93c641dfcce90d08f1d28df3c1cda9d760680e7eb052602e44e7` |
| `0x4D5FE8` | 84 | `90e1f5a3333d89eb538c122013da9fefbd1840955e2fa86cab87b625ae83c321` |
| `0x4D603C` | 44 | `3128eb609fe9c450c80deccae5687d7af3af850d3cd79329a405412a234aa8e0` |
| `0x4B6D20` | 12 | `d01703b40c08b243fff7f7d17b8a9283d9200c9a30628991a8e7779c455ddced` |
| `0x4B6AB0` | 12 | `97bdd0706321f7919c6b7c5b50d2aaf6676146f20e75e5f479ad9cf59a64dbe1` |
| `0x4B6B90` | 12 | `97bdd0706321f7919c6b7c5b50d2aaf6676146f20e75e5f479ad9cf59a64dbe1` |
| `0x4B6F28` | 12 | `97bdd0706321f7919c6b7c5b50d2aaf6676146f20e75e5f479ad9cf59a64dbe1` |
| `0x4B7108` | 12 | `4e48179f442d67987c169774af47e2b3e65ce407ac43389c4a78b0a94a07e201` |
| `0x4B71E8` | 12 | `b9b678dddc3a31e38dea057e8d713d19612dc5b2e5ae3e86306759ce10988350` |
| `0x4B7318` | 12 | `b9b678dddc3a31e38dea057e8d713d19612dc5b2e5ae3e86306759ce10988350` |
| `0x4B73F8` | 12 | `b9b678dddc3a31e38dea057e8d713d19612dc5b2e5ae3e86306759ce10988350` |
| `0x4B7540` | 12 | `b9b678dddc3a31e38dea057e8d713d19612dc5b2e5ae3e86306759ce10988350` |

C2S91 at `0x453D84` requires the ordinary entered flags and reads `bd {mode,IID}`. `0x45E0A0` retains the owned inventory map under its lock, looks up the IID and invokes virtual `+0xD0` for mode0. The other two supported original operation bytes call `+0xD4` and `+0xD8`. The factory `0x425D00` and the constructor vtables identify weapon `0x429D50`, armor `0x42BC70` and ornament `0x42CE90` as the mode0 owners. General, Quest, Money and cocoon mode0 slots are all the empty `0x4021A0` callback.

| Source | Admission | Material count | Reward reason |
| --- | --- | --- | ---: |
| Weapon | Unworn with effective grade at least40 | `4D5F38[min(grade-40,20)] + 4D5F90[min(upgrade,20)]`. Subtype1 wand uses ExtraMagic, others use ExtraAttack. | 45 |
| Shield | Unworn with effective grade at least44 | `4D5FE8[min(grade-40,20)] + 4D603C[min(ExtraDefense,10)]`. Shield is original armor subtype3. | 21 |
| Other ordinary armor | Unworn with effective grade at least40 | `4D603C[min(ExtraDefense,10)] + ((Sell + 1000) / 10000)`. Nonpositive amounts produce no material. | 21 |
| Ornament | Unworn, excluding prototype596 | One | 45 |

`0x4295B0` adds the signed base grade from definition `+0x50` and the live prefix level from prefix `+0x24` with DWORD arithmetic. The nonshield price comes from definition `+0x70`. The symbol initialization at `0x4AD7F5` binds `sell` to selector58 and `0x41D9A5` writes that field. Buy price does not participate. ExtraAttack, ExtraMagic and ExtraDefense are the loaded enhancement fields. Mode0 returns silently for a worn item, a low grade or excluded ornament596.

On acceptance, class destruction first emits S2C8 `db {IID,45}` and Data3 `ddwdbddd {IID,ownerPID,index,quantity,45,three class audit words}` through `0x427C00`, `0x42A8F0` or `0x42C560`. Afterwards `0x4274A0` asks the configured factory for material517 with prefix0, the computed count and version−1. The insertion path `0x45DE10` merges or adds that material under the existing inventory rules, with both reasons21 and45 exempt from the 60-slot gate. The actor unlinks the destroyed source only after the reward attempt. A missing material definition leaves the source destroyed with no credit. No RNG is used in mode0.

The first implementation covers the registered ordinary weapon, armor, and ornament classes. Unimplemented mask/standard factories, modes1/2, and downstream paid or database failure and concurrency acceptance remain separate.

Run `Compare-Bootstrap.ps1 -VerifyEquipmentRecovery -CasePattern 'running-client-equipment-recovery-*'` with the matching original and rebuilt executables. The authored profiles cover fresh and merged material, no configured material, and fresh reason21 insertion with all 60 slots occupied. They check sword and wand enhancement channels, the grade gates, shield/armor/ornament audit packets, excluded ornament596, a zero-credit armor and ordinary retirement. A normal sequence sends the operation before entry and after source removal to check both quiet boundaries. Runtime verification remains pending.

The v1 ordinary Original profile passed with 94 recovered material. Debug timed out after the first accepted sword request `08005B00A8160000`, before S2C8 or Data3. The guarded input receipt binds Debug to `BACAF7582567B0801C68BB501495C0226DE49483092ADC9B821637DB92679866`. That image predates the recovery source and its MAP lacks the recovery handler. Compilation had stopped on C2039 because the source and native checks used a nonexistent `grade` member. They now use the configured `baseLevel` field for original definition `+0x50`. Retained evidence is in `obj/equipment-recovery-main-v1.log`, `obj/salvage-paidchatsql-Debug-build.log`, and the v1 trace directory `mainsvrt-parity-c6651004af8f4ca7802baeb7aa605290`. The corrected build and differential remain pending.

Three bounded Original/Debug/Release process profiles pass after corrected builds; [proof](../reverse/equipment-recovery-runtime/README.md). Modes1/2 and SQL remain open.
