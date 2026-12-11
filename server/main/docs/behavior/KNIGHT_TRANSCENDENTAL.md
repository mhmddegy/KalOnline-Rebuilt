# Knight Transcendental

## Original owners

Clean Repack `MainServer - 3.exe` SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`, x86 base `0x400000`. Each active IDA range below matches the freshly hashed original PE. The supplied skill definition labels class0/index5 Transcendental and sets specialty1/minimum level30, maximum rank5, MP28 and delays600/3300/0.

| Start | Bytes | SHA-256 | Role |
| --- | ---: | --- | --- |
| `0x4AEAD0` | 59 | `9abb29fc559917acbd326decf2c609856d6bbd10f7dbba1bd5e4b48461cc6b62` | Factory and class-zero key |
| `0x48E030` | 31 | `913d4b7f8bb1f70ac2efc23bdba2a2634a3896ebe7e0689a3da882f6f95a409e` | Constructor |
| `0x4BC8B0` | 96 | `6f362af8f494f1033ae9f323e8ee6935aef50bf7d16817e08e9eb08987ecb1c5` | Skill vtable |
| `0x48E050` | 32 | `3cf2284bf61f6739b3ba2d7291e829dfb9fe9b2decddce469504d639136d3b0d` | Physical power bonus |
| `0x48E070` | 16 | `1323ef85761faa393749dca126215f701e1dd483b6e6e950bc92fbe53793868c` | Hostility percentage |
| `0x48FC10` | 16 | `7174b1001b162298c967527ca4669929122a3dfee3119611fc965a734db33eee` | Additional fatal chance |
| `0x48DE60` | 28 | `79fa666d074eae21dcfaf25e8962c7738d4f09b5143423c436a9a13d691c442f` | Mana rank multiplier |
| `0x48DEA0` | 19 | `12486713036bf37cb3332c8b7d29d1106ee57687907b91a96a2f8e74ae730f51` | Hit bonus |
| `0x4820F0` | 50 | `94304e6aa598de0260854d5479b2a83af6f8aafde89b44d4db5bab739cfe2a93` | Learned delay calculation |
| `0x482000` | 188 | `c75766b87f286df6ca459fd7ca5d832e48d87d25a47db5d6dbfe09da857b5ace` | Shared physical hit/debit pipeline |
| `0x481750` | 539 | `f6b881bd4fdf8084c2cad3ea2eaad9ab806f896a3cecec82486f9fc68e548850` | Request, result and independent attack deadline |
| `0x43E950` | 355 | `c6050d07c6e6249ddca51626ca072a09aeb46619ac71e7299e239472fadda701` | Fatal handoff and HP clamp |
| `0x43EAC0` | 114 | `7efabb5f9174b49e74de9c2c864bc90633ed28e7523817c465ed348e27a3886d` | Fatal chance and extra damage |
| `0x40AA5C` | 87 | `3a6e1eac207982a4cde34a366f9682e3bfe8f529104e130586957b1d500701d3` | Zeroed fatal fields |
| `0x45AFB0` | 61 | `e196e5a41b9a4dd6d7cd912c331814f620c85073f3ac26271790f476b895b98f` | Absolute property31 writer |
| `0x45C556` | 61 | `7bc7071ce0fc26c721ed0d2973f24966df3cac33127a4e30b6e0b97446d88dd0` | Percent property31 writer |
| `0x442360` | 166 | `d1f3013f5f7f2eeca5ceaf04f690e2308e6e1425ca933f8d67d9d7df3bffae42` | Ordinary monster defeat |
| `0x451CF0` | 43 | `f214ea33ceb4451f5f1b32c4bf6f3a55890c5d24f58c67aad33aaae410ead51a` | Private kill notice |
| `0x4BA6AC` | 4 | `5e4d5ff0521283625bfc09d38b136457e250b309eab26d814b1cce47229eefa6` | Player kill virtual |
| `0x4B92C4` | 4 | `bf96a19697931084a57d911d7d6e27209e071b1a77bc6b5f11d99beaf33e2658` | Monster defeat virtual |

## Ordinary monster casts

The class-zero factory registers prototype5 through `0x48E030` and vtable `0x4BC8B0`. The normal physical dispatcher `0x481750` consumes C2S16 `bbd {5,kind,targetId}`. In the ordinary monster lane it uses the learned rank, weapon, same-map and common attack prerequisites. A missing or refused target sends sight S2C61 action0 if the first configured delay is nonzero. The true `+0x40` virtual enables ordinary C2S43 preparation without spending MP or changing the learned clock.

At rank R, full skill interval is effective weapon speed plus the first two configured delays minus `100*trunc((R+1)/2)`. The independent normal-attack deadline is now plus effective weapon speed. The physical power adds `150+50R` before hit. The hit difference adds `2R`. The common physical body applies pace, physical defense and absorption. Every valid attempt, including a miss, subtracts configured MP plus `3R`. The ordinary monster ledger adds the actual clamped loss plus 200 percent.

The fatal slot `+0x1C` returns5. After positive adjusted damage, `0x43EAC0` rolls1–100 and treats the result as fatal at or below caster `+0x100` plus5, or with forced-fatal magic mask `0x08000000`. The added damage is `trunc(damage*(50+2*caster[+0xB4])/100)`, with original signed DWORD operations. The two caster fields are written by the percent and absolute property31 cases. They start at zero in `0x40AA10`. Fatals still clamp to remaining HP. The neutral profile has zero secondary damage and no immunity path. In the ordinary monster death route `0x442389` forwards the fatal flag to private S2C64. Rage, EXP and death follow their normal owners. MP property8 is private, and the final sight S2C63 `bddbbwwb` flags damage and fatal separately.

The guarded `-VerifyKnightTranscendental` fixtures matched Original, Debug and Release across 37 normalized records. Both Win32 builds were warning-free, and each native suite passed 45 groups. Each runtime cohort checked preparation, missing-monster abort, the 321-point surviving hit, the 250-point lethal clamp, Rage, MP31 debit and exact retirement. Both Release profiles also exercised a natural miss and saved the resulting MP279, compared with MP310 for the first-hit runs. The focused native tests check fatal chance thresholds and extra damage, forced fatal, clamping and contribution arithmetic. Fatal runtime, progression, player targets, other monster factory behavior, nonneutral secondary effects, contribution settlement, SQL and failure paths remain open. [Comparison traces](../reverse/knight-transcendental-runtime/README.md).
