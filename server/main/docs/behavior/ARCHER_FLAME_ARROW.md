# Archer Flame Arrow

## Original owners

The matching Clean Repack `MainServer - 3.exe` was freshly hashed as `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The following x86 ranges at image base `0x400000` match section-mapped PE bytes and the active IDB. The supplied `Config/InitSkill.txt` labels class2/index6 Flame Arrow and configures minimum level30/specialty1, maximum rank5, MP4 and delays800/0/0.

| Start | Bytes | SHA-256 | Role |
| --- | ---: | --- | --- |
| `0x4B1305` | 64 | `f0a69e601b2869b0a2749b22593afd7953ecbefa65b0c4f29cb9ef68dd94ef2d` | Factory and class-qualified key |
| `0x48DFF0` | 31 | `e0ede36f6910b1e4815f3e8f0e3a4c74ce4b84b3b8e7ef21ac7d3d76233c948d` | Constructor |
| `0x4BC850` | 96 | `8e3c28b4abdd28d943aa528ba05aaddcb31aa7e268ed83a33a1d7833dcd03aaa` | Flame Arrow vtable |
| `0x48E010` | 27 | `beabef488730c6faf5627356a9d4fc941e1ff29f58b1382555e09d682db05aca` | Power bonus virtual |
| `0x48DEA0` | 19 | `12486713036bf37cb3332c8b7d29d1106ee57687907b91a96a2f8e74ae730f51` | Hit bonus virtual |
| `0x48DF00` | 29 | `3abcea011eea93ebcdbae65b2ef6a330351199e818124d9e38c59991e2ca57ff` | Mana cost virtual |
| `0x480E10` | 48 | `f46360054080197a2775cc6ec1aff8872525ca89dbf82e3d1dedb473a919781d` | Base interval virtual |
| `0x481750` | 539 | `f6b881bd4fdf8084c2cad3ea2eaad9ab806f896a3cecec82486f9fc68e548850` | Shared attack, debit and outgoing frame |
| `0x482000` | 188 | `c75766b87f286df6ca459fd7ca5d832e48d87d25a47db5d6dbfe09da857b5ace` | Physical roll, hit, scale and damage handoff |
| `0x480E80` | 157 | `61daef1a9b283bca34f650d1bbc125b083253d82b7ee32ce0e6dba29dbf1e88c` | Target and caster eligibility |
| `0x480F20` | 86 | `ca1d7a4ca47dde38b8469d1886173bd08c8a37e7dec0e33dd0be9b79aa32b3a8` | Learned pacing deadline |
| `0x48E5A0` | 16 | `8759aa21cc87873d2e0335b225c9783fd8f22d8b0af2c0b51579af114ed99a52` | Zero contribution adjustment virtual |
| `0x43AC80` | 59 | `bab6b93e6117c11c7fbc46b3fec41fe826fecca141540f816697f8950f36b7ac` | Monster contribution handoff |
| `0x481040` | 45 | `c51b3cf663f5f7790062390eda647feabdf9f0d303c053c0d68fe11edc3d74a2` | Mana debit callback |

The factory call at `0x4B130B` constructs the prototype, and the key at `0x4B132E` is `0x20006`. The vtable uses `0x481750` and `0x482000`, the same physical attack body as Upper Slash, and calls the true preparation stub at slot `+0x40`. Rank, class and actual definition belong to the learned slot. Existing skill configuration and load paths already recognize the key.

## Execution

The ordinary monster request is C2S16 `bbd {6,1,monsterRuntimeId}`. At `0x480E80`, live normal actors, a shared map, caster General512 clear, equipped weapon slot0 and sufficient MP are required before the attack-eligibility virtual. The neutral ordinary-monster route uses the existing terrain and attack policy. A refused or missing target broadcasts S2C61 `db {caster,0}` when the first delay is nonzero. C2S43 uses the existing preparation packet without spending MP or changing the learned skill deadline.

A valid attempt advances the per-skill deadline with the configured first and second delays as the full interval. The getter returns one millisecond when the configured sum is zero. It leaves weapon speed in the separate next normal-attack clock at `0x481813–0x481822`. The body rotates toward the target and rolls ordinary physical attack before the hit roll. The vtable adds `12*rank` to its power and `2*rank` to hit. The common low-DWORD interval multiply and unsigned division precede ordinary target defense, absorption and the fatal check. The neutral fixture has no secondary attack modifier. The stock name does not add an elemental or timed effect in these instructions. Monster contribution uses the full actual loss with zero adjustment. `0x43AC93` obtains the slot `+0x18` zero callback before the monster accumulator.

The caster spends configured MP plus rank on every accepted attempt, including an ordinary miss. The property8 notice precedes sight S2C63 `bddbbwwb {6,caster,monster,1,rank,appliedLoss,secondaryLoss,flags}` and follows any monster-side Rage, experience or defeat output. No immediate Data write occurs for the bounded nonlethal, zero-EXP hit. Normal retirement includes the after-cast MP and Rage in Data2.

The guarded `-VerifyArcherFlameArrow` fixture passed on Original, Debug Win32 and Release Win32 across all 19 normalized records. It uses loaded rank1, a fixed20 physical bow roll and an equal-level stationary neutral monster. Each first valid attempt hit for32, added Rage3 and reduced MP157 to152 after the preparation and missing-target controls. The Data2 save and Auth reason0 logout matched. Both Win32 builds completed without warnings or errors and each native suite passed 45 groups, including class qualification, interval, pacing and hit-rate boundaries. The installed skill row is synthetic. Learning/upgrades, missed or paced process attempts, player targets, independent contribution settlement, actual SQL and connection failures remain open. [Comparison traces](../reverse/archer-flame-arrow-runtime/README.md).
