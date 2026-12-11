# Rage and experience after monster damage

The Clean Repack Main PE has SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The findings below come from matching PE bytes and the active IDB. The reward-free and positive-experience fixture scopes are described separately. [Ordinary monster damage and death](ORDINARY_MONSTER_DEATH.md)

## Rage on applied damage

`CChar::ApplyDamage` calls its after-damage routine at `0x43EAA3` after clamping both primary HP loss and secondary damage to available HP. The final argument is the sum of the two applied amounts. At `0x43EB81` the routine loads the attacker pointer before testing general-state bit `0x0200`. With that bit clear, it calls the level-color function with the target level followed by the attacker level at `0x43EB9B`. A color of at least 3 proceeds at `0x43EBA6`. The routine divides the applied sum by 10 with signed integer division at `0x43EBB1` and calls the attacker's property updater with selector 35 and the add flag at `0x43EBC1`. It still calls the updater when division gives zero.

`0x44FD40` takes target level minus attacker level. The row is `(attackerLevel - 1) / 10` and the column is the magnitude of the difference capped at 20. Raw score tables start at `0x4D8528` for equal or higher targets and `0x4D8870` for lower targets, each with ten rows of 21 dwords. The initializer at `0x496300` maps those score values to colors.

| Raw score | Equal or higher target | Lower target |
| --- | ---: | ---: |
| 100 | 6 | 0 |
| 50 | 5 | 1 |
| 25 | 4 | 2 |
| Other | 3 | 3 |

The equal-level score is zero in the first row. A level-two player attacking a level-one creature gets raw score 25 from the lower-target row and color 2. That pairing excludes Rage from both the reward-free and positive-experience fixtures.

Selector 35 mutates the current Rage dword at player offset `0x244`. The add path caps it at 617,142, the dword `B6 6A 09 00` at `0x4D66AC`. The subtract path floors it at zero. The owner notice at `0x459783` is S2C 69 with `bd {35, currentRage}` and an eight-byte frame. On a qualifying lethal hit, it precedes the private kill notice at `0x442389`. Experience allotment follows the kill notice at `0x4423A2`, and the shared death and attack result are later. [Death packet order](ORDINARY_MONSTER_DEATH.md)

## Experience and level transition

The solo allotment calls the positive experience property at `0x43F04D` with a signed 64-bit slot. Monster-level score adjustments and the allocation bonuses are calculated before that call. System mask `0x100` independently doubles the addition in the property updater through `__allshl` at `0x459220–0x459235`. The add case increments the experience qword at player offset `0x1D8`, compares it to the indexed qword beginning at `0x4D66F0`, subtracts a reached threshold, and calls level-up at `0x4592E1`. It repeats the comparison after each promotion. Entries 1 through 4 are 5, 24, 60 and 160 respectively. The inspected threshold array covers indices 0 through 99.

The call at `0x459311` pushes the high and low halves of both the remaining total and the applied delta. The format bytes at `0x4BAC50` are `62 49 49 00`, or `bII`. S2C 69 therefore carries `{25, remainingExperience:i64, appliedDelta:i64}` in a 20-byte frame. The subtract branch floors the total at zero, limits the amount removed to the previous total, and pushes a negative 64-bit delta at `0x4593D7`.

`CPlayer::LevelUp` at `0x45CC00` raises level by one, adds five property points and one skill point, and clears the killed byte. Selector 26 sends the new level in `bb`, current and maximum HP and MP in selectors 5 and 6 using `bww`, and the new physical attack bounds in selector 27 using `bww`. It also publishes S2C 73 `db {worldId, 3}` and the relevant party updates. Selectors 23 and 24 each send their updated word balance. The level-up call writes the full profile at `0x45CC58` before the final selector-25 notice.

## Data persistence

Applying Rage and experience without a promotion changes the in-memory profile. The ordinary logout and periodic profile saves carry both values through DB opcode 2. A promotion sends the same complete frame immediately with the level-changed byte set. The Main writer at `0x458788` uses `dbbwIbbbbbbwwwwbbddddb`. At zero-based frame offsets 7, 11, 47 and 51 it carries level as a byte, experience as a signed qword, Rage as a signed dword and the level-changed byte. Opcode 16 covers a different property set. [Character save format](CHARACTER_SAVE.md)

The confirmed Clean Repack Data PE has SHA-256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`. It reads the save at `0x413D2F` using the format at `0x42BF98`. The handler-local `CDB` constructor is at `0x413D3A`. The Player statement at `0x42BFB0` writes `[Exp] = %I64d` and `[Rage] = %d` with the level and other properties under the supplied PID. The raw Execute call is `E8 75 E9 FE FF` at `0x413DB6`. The archived decompile labels the expression at `0x413DCC`, where the PE checks the level-changed flag. With a successful Player write and nonzero flag, the call at `0x413DEE` updates `MLM.[Level]` for matching RPID and nonzero Relation using the statement at `0x42C100`. Data logs properties 26, 23 and 24 at `0x413E0D`, `0x413E2C` and `0x413E4B`. The complete save is one-way. [Data save handler](../../../DataSvrT/docs/behavior/OPCODE_02_SAVEALLPROPERTY.md)

## Static match and fixture scope

The following half-open Main ranges matched byte for byte in the confirmed PE and active IDB.

| Ownership | Ranges |
| --- | --- |
| Applied damage and Rage | `0x43E950–0x43EAB3`, `0x43EB40–0x43EC1C`, `0x44FD40–0x44FDCB`, `0x496300–0x4964A8`, `0x4D8528–0x4D8BB8`, `0x4596B0–0x45978B`, `0x4D66AC–0x4D66B0` |
| Experience and leveling | `0x4591F8–0x4593DF`, `0x45CC00–0x45CC86`, `0x4BAC50–0x4BAC54`, `0x4D66F0–0x4D6A10` |
| Full profile writer | `0x4586A0–0x45878D` |

The matching-original process trace uses a class-zero level-two player with zero initial experience against a level-one ordinary monster configured with base experience 40. The lower-target penalty yields 30, the level-two threshold spends 24, and the promoted player retains 6 experience. The observed private kill is followed by the new level 3, full HP 167 and MP 165, physical attack bounds 182 and 194, the level effect, and point totals five and one. The owner experience notice is `14 00 45 19 06 00 00 00 00 00 00 00 1E 00 00 00 00 00 00 00`. The shared death action and attack result follow. The original sends a complete DB2 with final flag 1 during the promotion and the same profile with flag 0 on logout. Rage remains zero for this level pairing. [Positive-experience original peer fixture](../../tests/parity/MonsterExperienceTestSupport.ps1)

The disposable sibling fixture tracks the immediate level-changed save separately from logout, along with the related MLM write and the three Data audits. Positive Rage and special experience modifiers require separate runtime traces.
