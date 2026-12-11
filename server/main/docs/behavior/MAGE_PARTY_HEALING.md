# Mage party healing

## Original evidence

Clean Repack `MainServer - 3.exe` was hashed before comparing the matching IDA bytes with the section-mapped PE. The x86 image base is `0x400000` and SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The supplied `Config/InitSkill.txt` labels class1 index28 `HealingParty`.

| Start | Bytes | SHA-256 | Role |
| --- | ---: | --- | --- |
| `0x4B0239` | 66 | `6baceca19932cd54d3ae3a863c14d0c74a4c4bf48b334f1607922ba749e47347` | Factory/key registration |
| `0x48EBB0` | 32 | `b13f91ae16eff08d8790786c7030862e1d075ba364bb6e96d0b37381c6b29856` | Constructor |
| `0x4BE048` | 92 | `fff00a58c60361c3473f93337fea1871bb4e62ea93c66217042d59938203dbd1` | Class1 index28 vtable |
| `0x4871C0` | 452 | `15906c74953f37d43845801817d64687c4ef92955f62c78ae5f47c4cfeb8e7e0` | Active body |
| `0x487390` | 144 | `1ddfd65751e6fd99822b193d9578218eac3e8b9f5bbb1a1ffefebc25a50e990d` | Raw HP amount |
| `0x43BEE0` | 53 | `b5bd308de401f6a27bfc3568f6f9a6990d8410e96af262a60442950590f6a11d` | Effective Wisdom getter |
| `0x458CC0` | 163 | `a49165e06869ca8d2bc92fdb5728ec619b116cee657f5043eca1d6077f227fee` | Property3 Wisdom writer/getter linkage |
| `0x48DF60` | 32 | `0766731e5b489df15b9d3110afb9ec5960a020350bdee178708864096bd4927c` | MP formula |
| `0x48EBD0` | 16 | `dea5539fa84042ea5ed96da0b21e46913b4cc0c93548ce44a8019cb43c5426f4` | Effect discriminator |
| `0x48E5A0` | 16 | `8759aa21cc87873d2e0335b225c9783fd8f22d8b0af2c0b51579af114ed99a52` | Raw versus percent selector |
| `0x44F110` | 387 | `84107fa8f4bcc471754991aef1531bc0217bd158cf18dce3c728b6119866c46b` | Party collection and reverse delivery |
| `0x448870` | 80 | `794a837afb5d8811dddcd5154c218529b766088b2d9287b443d2547f7a04b595` | Pixel distance |
| `0x44E610` | 100 | `8d3ab4d608bfd7e1564c02491a27a9a9fa3dcdcebb14512e953112fbdd71b840` | Party HP projection |
| `0x44E740` | 117 | `3c978e8ebd8766671055178d8f632f818095c24218a0ce437979927caf80e518` | Party broadcast and exclusion pointer |
| `0x45FEB0` | 105 | `2fd623a74d53dd32bfd8a58a0ea7d6e115ad89863cd92a9cd60e9f7db5177ce3` | Player HP projection entry |
| `0x480F20` | 86 | `ca1d7a4ca47dde38b8469d1886173bd08c8a37e7dec0e33dd0be9b79aa32b3a8` | Per-skill pacing deadline |

## Request and amount

C2S16 carries the learned index and `0x4871C0` consumes no target fields. The shared gate `0x48A560` requires a normal caster, General512 clear, a slot-zero weapon and sufficient MP. Invalid casts emit S2C61 `db {caster,0}` when the first configured delay is nonzero. The `+0x40` vtable slot is the true preparation stub, so C2S43 emits the existing preparation notice without spending MP or advancing the deadline.

Let L be caster level, W effective Wisdom and R learned rank. At `0x487390`, signed quotient steps truncate toward zero. The raw HP amount is `min(180R, 60R + (L/2 + 8RW/7)/2 + 100 + Roll)`, using one inclusive random draw from zero through 10R. Instructions at `0x458CC0` and `0x458D5D` identify its `0x43BEE0` getter as property3 Wisdom. The first Original trace produced nominal169 at level9/Wisdom1, within the verified 162–172 arithmetic. The revised fixture selects Wisdom32 to make its wire amount deterministically180. The execute body then multiplies by the effective interval using a low DWORD product and divides by the full configured two-part delay. `0x480F20` owns the deadline. MP is configured cost plus 4R.

## Targets and delivery

Without a party ID, the caster gets the property7 HP update and one sight effect. With a party ID, `0x44D4E0` retains the roster and `0x44F110` selects normal actors within inclusive Chebyshev distance128, with no separate map comparison. It prepends retained eligible members, then visits them in reverse roster insertion order. A missing party record produces no HP targets. For each target, the property7 handler clamps HP and writes private S2C69 before projecting HP through `0x45FEB0` and `0x44E610`. The latter builds S2C85 `dbdd {target,7,currentHp,maximumHp}` and calls `0x44E740` with a zero exclusion pointer at `0x44E654`; every member gets the projection, including the actor just healed and members outside the healing range.

The effect comes next, in the caster's sight. The pushes at `0x48726E` through `0x48728D` and `0x44F24E` through `0x44F279` resolve the cached pseudocode's ambiguous call frame to S2C10 `bbddww {4,28,caster,target,nominalAmount,0}`. The no-party owner at `0x487320` emits the same row with the caster as target. The nominal amount can exceed the actual HP gain. The caster then pays property8 MP and broadcasts compact S2C63 `bddbb {28,caster,caster,0,rank}`. The cast sends no immediate Data write.

Original, Debug Win32 and Release Win32 matched across both guarded profiles and all 103 normalized records. The fixture covers a full-health rank1 caster with a nominal amount of180, direct solo effect, reverse party delivery at distance128, and the peer's continued sight and party notices without direct healing at distance129. It checks both client streams, no immediate Data write, exact retirement saves and reason0 Auth logouts. Both Win32 builds completed without warnings or errors and each native suite passed 45 test groups. Positive off-cap amounts and timing are model cases. Larger or mixed-state parties, composed SQL, transient disconnection and queue failures remain outside the comparison. [Comparison traces](../reverse/mage-party-healing-runtime/README.md).
