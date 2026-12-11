# Knight Mock

## Original owners

The matching Clean Repack `MainServer - 3.exe` was freshly hashed as `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The following x86 ranges at base `0x400000` match section-mapped PE bytes and the active IDB. The supplied `Config/InitSkill.txt` labels class0/index4 Mock and configures level18, maximum rank5, MP10 and delays0/5000/0.

| Start | Bytes | SHA-256 | Role |
| --- | ---: | --- | --- |
| `0x4AEA70` | 83 | `033e8cb90efab236b4d49e9c2e689b8812cce2e3c813599d30fc11acb5287702` | Factory and class-qualified key |
| `0x48DEC0` | 31 | `10623667dbf57c01b02ab97bd8abd99b72c857312624489c8ebd5cead54739ac` | Constructor |
| `0x4BC750` | 80 | `e355d61caaca140cd840b28fd2e021b9a275b3efc657be28fa8010563415183e` | Mock vtable |
| `0x4827E0` | 69 | `c7b399f8043709aa6ab60bdedd87dd40b4dc872ddcf9b4e70cc88f8e77600de6` | Neutral monster target predicate |
| `0x482830` | 298 | `9a2a19a126b8d17f925f0eba6d5dc32077689d38b596c0d164a0377823791827` | Request, threat, debit and compact result |
| `0x48DEE0` | 26 | `48a7598d7801e70d991611ede0e9c99e174204adec35a187b2b06fab2b830d3b` | Raw threat arithmetic |
| `0x48DF00` | 29 | `3abcea011eea93ebcdbae65b2ef6a330351199e818124d9e38c59991e2ca57ff` | Mana cost |
| `0x480E80` | 157 | `61daef1a9b283bca34f650d1bbc125b083253d82b7ee32ce0e6dba29dbf1e88c` | Physical eligibility |
| `0x46AE50` | 154 | `61498127411aa4b6e8f1a9c68bcbed52b3e35157b18039f8b8133388049fbbd1` | Player attack permission and terrain |
| `0x43D210` | 497 | `86681609b98d8794f80fb9bb88a7892d8e98f85f3429adddfe1ea5027a890845` | Ordinary monster hostility ledger |
| `0x4B92AC` | 4 | `47ba1978135d71577a7b8024745e1de88b50a5d049ce17b7b4d81ba2ccfcba97` | Ordinary monster hostility vtable entry |
| `0x406BA0` | 35 | `e8365ff303dc4481a83b64b0b5cff484ce4332389791d693339fd16b07ac3ced` | Magic-state getter |
| `0x406970` | 15 | `a9268d69d88a20b33b348e65ae54c795c6e8e81cdeab5cc89b0b2cd3404c455b` | True preparation callback |

Factory call `0x4AEA8B` constructs `0x48DEC0` and registers class-zero key4. The vtable uses `0x482830` for active execution, `0x4827E0` for eligibility, and the true `0x406970` preparation slot.

## Execution

The owner decodes C2S16 `bbd {4,kind,runtimeId}`; the effect predicate requires the target's monster virtual. The ordinary monster lookup is kind1. Missing targets, player targets and failed eligibility are quiet. `0x480E80` requires normal actors, same map, General512 clear, equipped slot0 and sufficient MP, then calls the player's attack-permission virtual. In `0x46AE50` the normal neutral monster path rejects magic-state masks `0x200010000100` and `0x80000` before checking terrain `0x100000`. No caster-to-target distance test appears in this path. Monster AI subsequently owns its pursuit limits.

The raw stack at `0x4828C4–0x4828DE` retains the zero pushed before the threat callback because `0x48DEE0` ends with plain `ret`. The ordinary monster vtable `0x4B91D8+0xD4` therefore calls `0x43D210` with caster, `150*rank+50` and adjustment zero. This adds to both the selected player's cumulative hostility and the total contribution denominator. An unselected monster acquires the new target. Equal cumulative contribution retains the current target, and a strictly greater challenger replaces it. The selected monster's normal AI may then retaliate, without changing the attack deadline at target selection. [Hostility model](MONSTER_RETALIATION.md).

Mock does not subtract monster HP, change caster Rage, rotate the caster, draw a random number, advance the learned deadline, or reset the shared normal attack deadline on accepted execution. Entry protection follows ordinary C2S16 handling. The owner subtracts configured MP plus rank through property8, then broadcasts compact S2C63 `bddbb {4,caster,monster,0,rank}` at `0x48293A`. At `0x482913` it pushes the full learned DWORD rank, and the writer's `b` case at `0x496D4A` copies its low byte. C2S43 uses the ordinary preparation frame with action5 and does not add threat or spend MP. No immediate Data write occurs in the neutral path. Normal save retains current MP later.

The neutral scope excludes the special war-terrain branch, other monster factories and the original `0x43D23D` magic-state0x4000 contribution modifier. Random attacks from the monster are independent of Mock. The first Mock establishes targeting, an equal contribution preserves it, and a repeat reassigns it. The fixture also verified both exact retirement saves and Auth logouts. Original and the final warning-free Debug and Release builds matched all 49 records after the explicit rank-byte change. Both native suites passed 45 groups on the preceding cohort, which produced the same three-way contract. [Proof and separate image hashes](../reverse/knight-mock-runtime/README.md).

The subsequent Protect comparison covers the `0x4000` case. Rank-one Mock adds 100 threat from a protected attacker in place of the ordinary 200, while the MP debit and compact result remain the same. The Protect fixture verifies tie retention and transfer after party departure against Original, Debug and Release. [Protect proof](../reverse/knight-protect-runtime/README.md)

The first Original fixture reached the equal-threat compact result and then saw a natural MP update from330 to333 while waiting for the next retaliation. Its raw trace was captured in an isolated temporary parity directory (`mainsvrt-parity-4a2cd539a3ca46b5a0e241da6bb77b40`). The revised fixture first lets the one-second recovery visit see both players at full MP. The following 12-second recovery deadline lies beyond the intended brief episode.
