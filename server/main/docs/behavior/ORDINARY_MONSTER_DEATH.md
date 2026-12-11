# Ordinary monster death and generator replenishment

The race-1 factory path for AI 1 and 2 constructs `CMonsterReal` at `0x4393BA`. Its vtable at `0x4B91D8` selects `Damage`, `Die`, `OnDelete` and `Remove` at offsets `0x48`, `0xEC`, `0x24` and `0xC8`. The death and replenishment flow differs from the inactive race-6 flow described in [normal monster combat](MONSTER_COMBAT.md).

## Damage and output order

`CMonsterReal::Damage` at `0x43ABB0` checks the virtual ignore gate at `0x43ABC1`. An ordinary equipped attack passes no skill, so the physical branch applies at `0x43ABEB`. `CChar::GetFinalDamage` applies the signed level correction and the defender's defense and absorption. A nonpositive result clears both damage outputs at `0x43AC18–0x43AC27` and returns false. A positive result manages buffs and locks the target before applying damage at `0x43AC31–0x43AC5D`.

`ApplyDamage` tests normal state at `0x43E95C`, adds fatal damage on the neutral path at `0x43E9D8`, clamps the reported HP loss to current HP at `0x43E9F2–0x43EA10`, and subtracts it at `0x43EA23`. Any remaining secondary damage is also clamped to the remaining HP. `AfterDamage` sets the reverse direction, sets the HP reset deadline 20 seconds forward, and clears rest at `0x43EB56–0x43EB72`. Rage depends on the level color and the attacker state at `0x43EB84–0x43EBC1`. Pay-drain HP has a separate buff gate at `0x43EBD1`.

The real creature adds total applied damage to hostility at `0x43ACB6`, then tests HP at `0x43ACBF`. A surviving target calls the reaction slot at `0x43AD28`. An ordinary real-creature death follows this sequence:

| Original location | Observable behavior or ownership |
| --- | --- |
| `0x43ACF0`, `0x44236C`, `0x442389` → `0x451CF0` | `Die` zeroes HP and calls the attacker's `InfoDie`. A player attacker alone receives S2C 64 `db {monsterId, fatal}`. The header is `08 00 40`. |
| `0x4423A2`, `0x4423D3`, `0x4423DB` | Allot experience, consider item and quest drops, then cancel the monster's buffs. |
| `0x4423E0–0x4423F4` | Broadcast S2C 61 `db {monsterId, 9}` around the monster. The header is `08 00 3D`. |
| `0x43ACF9`, `0x43AD09`, `0x43AD11` | Unlock the target, attempt transform experience for the selected owner, then call `CBase::Delete`. |
| `0x45CBDA`, `0x45CBEF` | The attack caller broadcasts S2C 62 around the attacker, then releases its temporary target reference. The frame is `10 00 3E`, attacker and target dwords, clipped HP loss and secondary damage words, then result flags. |

For an observer in both sight rectangles, opcode 61 precedes 62. The two broadcasts use their respective monster and attacker positions. The private opcode 64 reaches only the attacker. The attack keeps the target reference through the last broadcast even though the target has already been removed from the registry and scene.

## Registry, scene and area ownership

The first call to `CBase::Delete` atomically sets the deletion bit and enters `OnDelete` synchronously at `0x4117A0`. `CMonsterReal::OnDelete` clears the target through slot `0xBC` at `0x43AA1B`, releases hostility at `0x43AA24`, invokes the real removal override through slot `0xC8` at `0x43AA31`, and unlinks the tile at `0x43AA4D`. The ordinary `CMonster::Remove` erases the runtime ID from the monster registry under its lock at `0x43A6D5`. The real override also decrements the global live-monster counter at `0x43CFF6`, finds the area by its signed ID at `0x43D018`, and decrements the area's live count at `0x43D04A` when that area still exists.

The tile unlink takes its normal map lock at `0x491431–0x491450`. It emits no sight-delete opcode 56. A new viewer sees no corpse and a later request using the retired ID has no target. No replacement is created during removal. `CGenMonster::OnTimer` retains its existing deadline and fills a free slot at the next eligible 1,000 ms callback. For a two-second cycle, it skips an unexpired deadline at `0x4387F7–0x4387FF`, creates at `0x43882D`, increments the area count at `0x438853`, and resets the deadline only after that cycle reaches or begins at capacity at `0x438822`. The replacement has a fresh runtime ID and full initial HP. [Generator and sight contracts](MONSTER_GENERATION.md)

## Synthetic reward-free acceptance case

Use one race-1, AI-1 monster at level 1 on a fixed valid generator tile, with configured HP 1, a one-slot area and a two-second cycle. Omit experience, item groups, quest drops, skills and other modifiers. `CInitMonster` initializes the quest-drop collection empty at `0x437131`, group count zero at `0x4371A8` and experience zero at `0x4371D3`. With zero base health the monster's full and current HP are `1 + 52/3 + 115 = 133` at `0x40AE44`, `0x43AF41` and `0x43AF6F`.

Use a solo, untransformed, neutral level-2 class-0 player with Strength 60, Dexterity 5 and a synthetic one-hand sword with `(specialty (attack 160 160) (aspeed 1000))`. Its unmodified physical attack range is 21 through 33, or 181 through 193 with the sword. The level-difference hit and damage table entries for `+1` both equal zero at `0x4D8134` and `0x4D839C`. With zero monster dodge the hit amount is 16 and the hit rate is 66 percent at `0x4D8308`. The real monster's block slot resolves to zero at `0x4B926C`. The player's secondary damage returns zero immediately at `0x46C9FC–0x46CA05` when its governing rank is absent. With neutral defenses any ordinary hit is lethal. A zero-fatal fixture still makes the normal fatal roll.

The level pair also keeps routine rewards silent. The negative level-difference table input for a level-2 player and level-1 monster is 25 at `0x4D8874`. The color initializer converts 25 to 2 at `0x496476`, below the Rage gate of 3 at `0x43EBA3`. Base experience zero gives the solo attacker no experience update at `0x43F04D` and leaves the owner keys zero at `0x43ACCF`, `0x44238C` and `0x43F06C`. With empty drop collections and no eligible owner, the item and transform calls produce no effect. This case sends no combat persistence write.

1. Capture the monster and attacker world IDs from the normal scene. Use an observer in sight of both. Confirm the monster begins with 133 HP.
2. Send an ordinary C2S 15 attack in a fully elapsed interval. With an accepted nonfatal hit and neutral buffs, the attacker receives opcode 64 with fatal byte `00`, then 61 with action `09`, then 62 ending `85 00 00 00 01`. The observer receives 61 then 62. Each stream can be fenced with the next ordinary client reply.
3. Probe the retired ID and confirm a fresh viewer has no scene entry for it. Check that no opcode 56, reward notices, item or DB writes occurred. Keep the generator clock before the original deadline for an intervening callback, then make the next callback eligible. Both observers should receive one new S2C 51 at full HP with a new ID.

The original constructor initializes roaming state even for AI 1 at `0x43A986`. A deterministic rebuilt fixture can use controlled ticks and a fixed spawn rectangle. For original runtime sampling, monster-block terrain can also isolate the spawn subtile from roaming. The roam path still draws two random numbers at `0x43E088` and `0x43E09A`, so original hit timing cannot use the rebuilt fixture's random stream as a reference. A monster with no current target can select a player who misses it at `0x43AEE9`. Ordinary retaliation, movement, HP reset, hostility allocation and nonzero rewards require separate coverage.

## Reward-free range and target stats

The `exp` record stores the base award at `0x437546`. Drop groups and quest drop entries populate their own records at `0x437488–0x4374AE` and `0x43787E–0x43790A`. The first rebuilt ordinary lane uses definitions with zero experience and no drops. Its supported attacker levels are 1 through 100. `0x44FD40` selects the color table by the sign of the target-minus-attacker level difference and indexes the attacker's decade with the magnitude capped at 20. The positive-side colors are all at least 3. On the negative side, scores 25, 50 or 100 map to colors below 3. Across the 10 rows at `0x4D8870`, those scores begin at differences 1, 2, 3, 4, 5, 6, 7, 8, 8 and 8 respectively. The first lane selects this lower-color side to avoid an unimplemented Rage award.

The definition's flat dodge, two physical defense values and absorption occupy offsets written at `0x43768A`, `0x43775C`, `0x43777E` and `0x4377A5`. The neutral fixture omits all four. The first implementation leaves definitions with nonzero configured values for the later defense and retaliation slice. `CChar::SetOppositeDirection` at `0x40B240` reverses both direction bytes after an ordinary monster takes positive damage. The additional definition, color, direction and stat instructions and the ten color rows matched the hash-checked executable.

## Static verification

The Clean Repack `MainServer - 3.exe` SHA-256 returned `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Routine names above were recovered from the symbolized MainSvrT_Dern IDB. The active IDA instance later contained the Clean Repack binary directly. The following half-open virtual ranges were compared byte for byte between that unsymbolized IDB and the corresponding raw PE sections.

| Evidence | Matching address ranges |
| --- | --- |
| Definition and generator | `0x437110–0x437251`, `0x437D70–0x438127`, `0x438770–0x43887F`, `0x439200–0x4397CE`, `0x43A8F0–0x43A9FD` |
| Subtype, defense and damage | `0x4B91D8–0x4B92D8`, `0x43ABB0–0x43AD41`, `0x43AD50–0x43AEA5`, `0x43E950–0x43EAB3`, `0x43EAC0–0x43EB32`, `0x43EB40–0x43EC1C`, `0x46C9F0–0x46CD67` |
| Rewards, color and packet order | `0x43EC20–0x43ECBE`, `0x43ECC0–0x43F19F`, `0x442360–0x442402`, `0x44FD40–0x44FDCB`, `0x451CF0–0x451D18`, `0x45C740–0x45CBFB`, `0x496300–0x4964A8`, `0x4D8870–0x4D8878` |
| Retirement and area count | `0x411780–0x4117A7`, `0x43A6B0–0x43A6E8`, `0x43AA00–0x43AABF`, `0x43CFE0–0x43D05E`, `0x43F1C0–0x43F25F`, `0x4913E0–0x491460` |

## Rebuilt verification and limits

The Debug and Release Win32 fixtures entered an armed level-two owner and an unarmed observer. They verified the owner-only opcode 64, then death 61 before result 62 on both streams, with HP loss clamped to 133. The old ID stayed quiet and a fresh observer saw no corpse. The existing area stayed quiet at tick 6999 and produced one fresh 133-HP resident at tick 7000. Data received only the routine character saves on disconnect.

The rebuilt lane uses ordinary race-1 monsters with neutral defense, zero experience and empty drop definitions in the lower-color level range. Positive experience, drops, Rage, hostility, retaliation, roaming, HP reset and matching-original runtime comparison remain open. The race-6 path retains its separate nonreplenishing behavior.
