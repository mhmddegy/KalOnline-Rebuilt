# Mage self and targeted healing

## Primary evidence

Active matching original is Clean Repack `MainServer - 3.exe`, x86 at `0x400000`, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The active IDA bytes were compared with the independently section-mapped, freshly hashed PE. Supplied `Config/InitSkill.txt` identifies class1 index8 as self heal and index10 as Any heal. Those labels are internal descriptions here.

| Start | Bytes | SHA-256 | Role |
| --- | ---: | --- | --- |
| `0x4AFA69` | 87 | `f1b7f16fe7efcf0ac234b0c631d2c8d1a56f51d54c7928e9d0f1a050920bf16a` | Class1 index8 registration |
| `0x4AFB31` | 87 | `d0667bd97c0531dec49ea1df06d94dabdc41c36e80d1ed9696bda8cab3a5bdac` | Class1 index10 registration |
| `0x4BD7E0` | 84 | `ad7a9b05520036e668057b853ac2e20817b8fe8e1e44520b71832cefb98bbdc1` | Index8 vtable |
| `0x4BD830` | 84 | `44956256311b8c59e321f28971fafc40f3075f96e4ce8ee46b858c0d43e1ea76` | Index10 vtable |
| `0x485970` | 304 | `c91724fc03d62b7dea3bee994d94664d2807a0cef0ea8a53615472d8787c6c61` | Self-heal execute |
| `0x485AE0` | 149 | `bfe350b6172f84dc2f7fbf1ed41023f2aa293f819b82077e13212981070854b7` | Targeted-heal gate |
| `0x485B80` | 351 | `c5af476061d1513ef07c4a8967d819fc0131d1a2bd83be56a6d51692b8b9c4f3` | Targeted-heal execute |
| `0x485CE0` | 145 | `ebf2a77d7d262229dcc90a968f85bfa71e96eb24ee9c0c27b2422f9e6b872b13` | Targeted magnitude |
| `0x48A560` | 101 | `6efd36b4a8e3610b27bfce4a7a64294c7b2f5e16403d733f3d42bfef0c058a4a` | Self-heal gate |
| `0x480F20` | 86 | `ca1d7a4ca47dde38b8469d1886173bd08c8a37e7dec0e33dd0be9b79aa32b3a8` | Learned-slot deadline |
| `0x48E7B0` | 31 | `7e985d790c3d21b1158953912fd5e31f08d255b179791e9ec5ff28e64704eedb` | Index8 MP |
| `0x48E7F0` | 31 | `300d7a4770f4edf6b3ce0a9f4eed5349c600ff060fd226216f2ab9d27aff9234` | Index10 MP |
| `0x4BA69C` | 4 | `753a5dc8bfeca5c2e66a0738f6a9b596253b1abbd6a49a37d75906820487ed44` | CPlayer vtable +0x3C |
| `0x48FC80` | 16 | `c3fbe9accd2b9f616dfe2fe663b56c1ffdea50f8b10ffe1ff1250b30021154e2` | Player predicate returns one |
| `0x458F80` | 423 | `a8bcbc287db3748b50158bb060fd47b14c512158ef2989ede2f034be796d27c5` | HP and MP property writes |
| `0x43BEE0` | 53 | `b5bd308de401f6a27bfc3568f6f9a6990d8410e96af262a60442950590f6a11d` | Effective Wisdom |

## Dispatch and timing

C2S16 reads the learned skill index in the common dispatcher. Index8 consumes no additional input. Index10 at `0x485B9E` consumes `bd` and retains the registered player with that DWORD through `0x450810`. This owner reads the kind byte without using it for selection. Both require the caster's normal character state, General512 clear, an equipped slot-zero weapon, and sufficient current MP. Index10 also requires a normal target on the same map. Its client-player virtual+0x3C resolves to a true predicate. No range, party membership or PvP gate appears in either heal. Invalid index8 is quiet. Invalid index10 emits sight S2C61 `db {caster,0}` only when the stored first delay is nonzero.

Both learned skills prepare through C2S43 and their +0x40 true stub, producing the existing sight S2C61 `dbbd {caster,5,skillIndex,value}`. This sends an announcement and does not advance the learned deadline or spend mana.

Use the copied first plus second configured delay as the full interval. `0x480F20` stores `now+interval`; the effective interval is full when the unsigned current tick reaches the previous deadline, otherwise `now+interval-previousDeadline`. The two skill slots own separate deadlines. The positive heal bodies divide by the original full interval after a low DWORD multiply. Rebuild suppresses zero-interval definitions because the Original denominator is zero for that malformed data.

## Effect and packets

Let L be caster level, W effective Wisdom, R learned rank and Roll one inclusive draw from 0 through 2R. Signed intermediate quotients truncate toward zero. Discounted multiplication followed by the full-interval division reproduces the assembly's unsigned DWORD arithmetic. Instructions at `0x458CC0` through `0x458D5D` identify the getter at `0x43BEE0` as property3 Wisdom. The earlier full-health heal8/10 process run did not expose this distinction.

- Index8 computes `100 + Roll + pace((15L/10 + 5RW/10)/2)`, then applies the signed cap `50R+50`. Cost is configured MP plus `6R`.
- Index10 computes `30R + (7L/11 + 3RW/11)/2 + 70 + Roll`, applies cap `40R+100`, then applies pacing. Cost is configured MP plus `2R`.

The target's property7 callback adds the heal and caps at maximum HP, sends private S2C69 `bw`, then sends the existing party HP projection if applicable. The caster then pays MP through property8, which subtracts with a floor at zero and sends private S2C69. The final sight result is compact S2C63 `bddbb {index,casterId,targetId,0,rank}` at `0x485A92` or `0x485C97`. The self target is the caster in both identity fields. These casts send no immediate Data write. Existing normal retirement persists current HP and MP.

The normal-entry fixture uses a class1 caster with an ordinary wand, two loaded heal ranks, and a nearby neutral target. Original, Debug and Release matched all 41 normalized records, including no-payload self cast, preparations, target refusal, capped private HP notices, MP213 to201 to191, exact compact results and scripted retirement saves. Both builds completed with zero warnings or errors, and each native suite passed 45 groups, including uncapped and paced formula assertions. The [separate composed SQL case](MAGE_HEALING_SQL.md) verifies rebuilt Main/Data persistence and cold reload for both actors. Non-capped and paced runtime, full party, other heal indices, matching-original composed SQL and queue/failure parity remain open. [Runtime proof](../reverse/mage-healing-runtime/README.md).
