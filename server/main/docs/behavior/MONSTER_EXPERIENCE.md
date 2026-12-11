# Ordinary monster experience and level gains

The Clean Repack Main executable with SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4` agrees with the active MainServer IDB across the damage ledger, award calculation, property writers, and level-save implementation. These are static findings. The acceptance cases use generated definitions and disposable profiles. [Normal attacks](MONSTER_COMBAT.md)

## Damage ownership and death order

`CInitMonster::Set` stores the configured `exp` integer at definition offset `0x84` at `0x437546`. Ordinary `CMonsterReal` damage reaches `0x43ABB0`. It calls the shared damage routine at `0x43AC5D` before adding the hit to the ledger through virtual slot `+0xD4` at `0x43ACB6`. The shared routine clamps primary and secondary loss separately to remaining HP. The ordinary vtable slots at `0x4B8954` and `0x4B8A5C` both refer to `CMonsterReal::AddDamage` at `0x43D210`.

`AddDamage` adds the attributed amount to a monster-wide total at `0x43D2AC` and accumulates by contributing player at `0x43D310` and `0x43D346`. It acquires a player reference for a new contributor. Neutral weapon damage contributes the clamped HP loss, including the last hit. Skill or buff contributions can alter the attributed amount before tallying it. The ledger holds shares through the death routine. The killing blow determines the private kill notice and does not determine all EXP ownership.

`CMonsterReal::Die` at `0x442360` sends the killing player's S2C 64 at `0x442389`, calls `AllotExp` at `0x4423A2`, processes drops at `0x4423D3`, clears buffs at `0x4423DB`, and sends the visible S2C 61 death action at `0x4423FC`. Removal follows at `0x43AD11`, with the attack result later from `0x45CBDA`. Race-6 death has its own path and awards no experience.

## Award calculation

`AllotExp` at `0x43ECC0` reads the monster's configured EXP at `0x43ECE9`. For each unpartied contributor it first converts the configured EXP to single precision, multiplies by the player's attributed damage divided by the monster's total attributed damage, and truncates the product at `0x43EE51`. With all damage from one player this gives the configured amount for the authored values.

The adjustment uses row `(playerLevel - 1) / 10` and column `min(abs(monsterLevel - playerLevel), 20)`. Two arrays of ten rows, each containing 21 dword percentages, occupy `0x4D8528–0x4D8870` and `0x4D8870–0x4D8BB8`.

- With a monster of the same or greater level, add the positive table percentage at `0x43EEA4–0x43EEBB`.
- With a lower-level monster, subtract the negative table percentage at `0x43EF0C–0x43EF23`.
- Convert to an integer after applying the percentage. Then apply any award bonuses to a positive result and invoke player property 25 at `0x43F04D`.

The award bonus includes 100 percent from global event mask `0x01` and separate buff-based increases at `0x43EF76–0x43F023`. Player property 25 applies a second doubling from system mask `0x0100` at `0x459220–0x459235`. Both masks enabled give four times the neutral integer award for otherwise identical inputs.

The same original allocation branches coalesce the damage of players currently in a party and pass that group's share through the party distribution routine `0x44E020`. Neither moving all party experience to the killing player nor converting an unavailable contributor's share into another player's share preserves this ownership. Neutral standalone coverage can use active unpartied contributors while retaining the whole damage denominator. Party distribution, buffs and referenced players that leave before settlement require their own evidence and fixtures.

## Level transitions and save order

Player virtual slot `+0x58` resolves to `CPlayer::UpdateProperty` at `0x458800`. Selector 25 adds the positive award to the signed 64-bit stored experience. It compares the result against the next-level cost for the current level. The PE table at `0x4D66F0–0x4D6A10` is 100 QWORDs indexed by level. Entry zero is zero, and the first five positive thresholds are 5, 24, 60, 160 and 328. Entry 99 is 196048286480. The next bytes are unrelated stat divisor tables. The original's handling of an input already at level 100 is outside this recovered threshold range.

At each reached threshold `0x4592D2` subtracts the cost before calling `CPlayer::LevelUp` at `0x4592E1`. The loop repeats with the new level and remaining EXP. Each level increments level by one, adds five unspent property points and one unspent skill point, clears Killed, then calls the full character-property writer with its level-changed flag set. Current HP and MP refill to the recomputed maxima. The base terms changed by one level are `52 * level / 3` for maximum HP, `8 * level + 140` for maximum MP, `7 * level / 10` for minimum physical attack and `level` for maximum physical attack. Other stats stay in their models.

| Order for a neutral level crossing | Recipient and body |
| --- | --- |
| S2C 69 at `0x45952D` | Owner, `bb {26, level}` |
| S2C 69 at `0x459556` | Owner, `bww {5, currentHP, maximumHP}` |
| S2C 69 at `0x45957F` | Owner, `bww {6, currentMP, maximumMP}` |
| S2C 69 at `0x4595A6` | Owner, `bww {27, minimumPhysicalAttack, maximumPhysicalAttack}` |
| S2C 73 at `0x4595C2` | Same sight scope as combat events, `db {playerWorldId, 3}` |
| Party calls at `0x4595CF`, `0x4595D9` | Party HP followed by S2C 85 `dbd {playerWorldId, 26, level}` when the player has a party |
| S2C 69 at `0x459183`, `0x4591EB` | Owner, `bw {23, propertyPoints}` and `bw {24, skillPoints}` |
| Main-to-Data opcode 2 at `0x458788` | Full 52-byte character save, final byte 1 |

The full property save contains the EXP remainder at that point in the threshold loop. The original then invokes skill, mentoring, and Auth hooks at `0x45CC68–0x45CC7F`. These include specialty-specific automatic skill changes at `0x47FF00` and Auth milestone notifications at levels 16 and 30 from `0x4673EB`. A neutral class-zero level 2 to 3 crossing exercises none of those extra effects.

After all crossed thresholds and their saves, the owner receives one 20-byte S2C 69 with `bII {25, experienceRemainder, appliedAward}` at `0x459311`. The two 64-bit fields are little-endian, in that order. Format bytes at `0x4BAC50` are `62 49 49 00`. A positive award within one level sends the same notice and updates in-memory EXP. It creates no immediate DB update. Ordinary restart or logout uses the full property save with final byte 0. The periodic save is separate. [Character save format](CHARACTER_SAVE.md)

## Generated acceptance profiles

1. Let an unpartied level-two class-zero player with Strength 60, Dexterity 5, Health, Intelligence and Wisdom 1 kill a level-one ordinary monster configured with EXP 40 and no drops. Use neutral event and system masks. The level difference has a 25 percent penalty in the first table row. The player gains 30 EXP, crosses the 24 threshold and keeps 6.
2. Start with unspent balances zero and full vitals 149 HP and 157 MP. The first level-up refills them to 167 and 165, reports property points 5 and skill points 1, and saves those values with EXP 6 and flag 1. Without weapon damage modifiers, the resulting physical range is 22–34. A synthetic sword with flat 160–160 gives 182–194. The final private EXP notice is `14 00 45 19 06 00 00 00 00 00 00 00 1E 00 00 00 00 00 00 00`.
3. A visible observer gets the level effect, death and attack result in that order. With one eligible recipient the killer gets S2C 64 before the level and EXP notices, then death and attack. Read back the same character with a disposable DataSvrT owner. Ordinary logout saves the current EXP using flag 0.
4. Use EXP 20 for an otherwise identical fresh character to award 15 without crossing. The fixture can compare absence of the level sequence and DB level save, then verify that 15 persists in the normal full save. Use a sufficiently lower-level creature or base EXP 1 at a 25 percent penalty to test a result that truncates to zero.

## Raw evidence

The following half-open ranges matched byte for byte in the confirmed PE and active IDB.

| Behavior | Ranges |
| --- | --- |
| Definition, damage and ownership | `0x437530–0x43754D`, `0x43ABB0–0x43AD41`, `0x43E950–0x43EAAE`, `0x43D210–0x43D3FC`, `0x4B8954–0x4B8958`, `0x4B8A5C–0x4B8A60` |
| Death and EXP allocation | `0x442360–0x442402`, `0x43ECC0–0x43F19F`, `0x4D8528–0x4D8BB8` |
| Player properties and full save | `0x4BA6B8–0x4BA6BC`, `0x459128–0x4591EC`, `0x4591FC–0x459319`, `0x4593E0–0x459614`, `0x4BAC50–0x4BAC54`, `0x4D66F0–0x4D6A10`, `0x45CC00–0x45CC84`, `0x4586A0–0x45878D` |
| Extra level hooks | `0x44E680–0x44E6F3`, `0x47FF00–0x4800E1`, `0x4673B9–0x4673F1` |

The fingerprinted original passed the generated level-two solo fixture with base experience 40. After the private kill notice it sent the exact promotion sequence, reported level three with 6 experience and an awarded delta of 30, then sent death and the attack result. The immediate DB2 save carried full HP 167, MP 165, five property points, one skill point and levelChanged 1. Ordinary logout saved the same profile with levelChanged 0. The scripted original trace is reproducible through `Compare-Bootstrap.ps1 -ReferenceOnly -VerifyMonsterExperience -CasePattern running-client-inactive-combat`.

The fingerprinted original and both standalone Win32 builds passed the same generated fixture with the exact ordered level and experience frames and full immediate and logout saves. The rebuilt formula module stores all 100 recovered level thresholds and the ten rows from each adjustment table. Expansion of the compressed adjustment rows and all level thresholds matched the active original IDB byte values.

Settlement after a player departs, party experience distribution, high-level cap behavior, and specialty or mentoring milestones remain open. Buff-based award bonuses and high-range signed arithmetic need further runtime coverage. The native single-player promotion fixture and ordinary damage calculation use authored input definitions.

Both Win32 native suites passed the authored promotion, exact level packet sequence and separate saves. A second native scenario checked configured dodge, Dexterity, defense and absorption with a private Rage notice. Both Main harnesses passed with rebuilt Debug and Release AuthSvrT and DataSvrT on disposable SQL. The runner verified the promoted character, related MLM level row, unchanged unrelated rows, separate promotion and logout writes, and ordered Data audits before restoring the seed.

The shared property25 path now accepts signed64 wire-bit totals and performs modulo addition with a signed threshold comparison. System100 is applied there once; monster Event1 remains upstream. All existing normal monster process profiles and both expanded native suites pass. A rebuilt normal kill starting at EXP−5 promotes to LV3/EXP1, while all four sibling pairings still pass the existing EXP30 promotion in a separate timed fixture group. [Quest EXP shared-path evidence](QUEST_EXPERIENCE.md).
