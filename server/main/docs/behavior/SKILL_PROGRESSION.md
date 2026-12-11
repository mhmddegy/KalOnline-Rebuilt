# Skill learning and rank upgrades

The matching Clean Repack Main PE, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`, agrees with the active IDB at the dispatch, skill gates, class-zero factory entries and vtables, property update, and configuration ranges described here. This is static recovery. The proposed fixtures below use generated definitions and disposable SQL.

## Client requests

`CPlayer::Process` subtracts 11 from the decoded opcode at `0x452EEE`. Its jump table indices 30 and 31 therefore correspond to decoded opcodes 41 and 42.

| C2S opcode | Meaning | Entry point | Payload |
| --- | --- | --- | --- |
| 41 | Learn a skill | `0x453433` | One skill index byte |
| 42 | Upgrade a skill | `0x45348C` | One skill index byte |

Both require `(state & 9) == 8`. Each reads the selector with `ScanPacket("b")` and calls its skill routine only when the character's skill-point balance is positive. A failed eligibility check in either skill routine produces no client update and no Data write.

`CPlayerSkill::LearnSkill` at `0x47F7A0` checks index below 84, an empty slot, and a matching class-qualified prototype. The generic `CSkill::CanLearn` at `0x480E40` requires player level at least the configured minimum and a nonempty intersection of the configured and character specialty masks. The DB load reads the character's stored specialty byte directly as its mask at `0x456D1A`. The prerequisite check at `0x47F850` accepts prerequisite index zero. A nonzero index requires an existing slot and, when the configured prerequisite rank is nonzero, at least that rank. Success creates rank 1, invokes the skill's passive hook at `0x47F889`, and installs the slot before checking the point cost.

`CPlayerSkill::SkillUp` at `0x47F970` checks index below 84 and an existing skill slot. Its virtual eligibility check is at `0x47F9A5`. Generic `CSkill::CanSkillUp` at `0x481000` requires current rank below the configured maximum and player level at least configured minimum plus current rank. The generic upgrade check has no specialty or prerequisite check. Success calls the passive hook with the next rank at `0x47F9D7`, then updates the stored rank at `0x47F9E0` before checking the point cost.

## Client output and persistence

For a spending skill, Main subtracts one point via property 24 and sends S2C opcode 69 with `bw {24, remainingPoints}` at `0x4591EB`. Both actions then send S2C opcode 81 with `bb {index, newRank}`. The Data write follows the client packets.

| Action | Client skill result call | Main-to-Data opcode and payload | Data write call |
| --- | --- | --- | --- |
| Learn | `0x47F8D5` | 9, `dbw {PID, index, remainingPoints}` | `0x47F900` |
| Upgrade | `0x47FA21` | 10, `dbbw {PID, index, newRank, remainingPoints}` | `0x47FA50` |

The Clean Repack Data PE, SHA-256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`, contains the SQL and audit calls described in the sibling recovery. Learn inserts rank 1 at `0x4142FE` and writes the player balance at `0x41433D`. Upgrade increments the existing rank at `0x4143CE` and writes the balance at `0x414415` except for index 11. The skill audit uses event 14 at `0x41431C` or `0x4143EE`. The balance audit uses event 18 with property 24 at `0x41435B` or `0x414433`. Both requests are one-way and use separate SQL operations in the original. The upgrade SQL increments the saved rank even though the audit carries the rank supplied by Main. [Data skill mutations](../../../DataSvrT/docs/behavior/OPCODES_04_10_ITEM_SKILL.md#case-9---insertskill)

### No-cost skills

`CPlayerSkill::IsSpendSUPointSkill` at `0x47FD70` always exempts index 11. It also exempts selected class and specialty combinations. For class zero with specialty mask at most 3, it exempts index 15 and the first rank of indices 4, 6 and 14. This rank check uses the newly installed or upgraded rank. For a no-cost success the skill result and Data write still occur with the unchanged point balance. There is no property-24 notice. The entered-client dispatcher still requires a positive balance.

Class-zero index 11 resolves to `CRest` through registration at `0x4AECE6`. Its custom upgrade gate at `0x4860B0` requires current rank 1, player level at least 30 and specialty mask bit 1 (`0x02`). The passive at `0x486050` adjusts the rest-point total by the rank difference. Such a rank-2 upgrade writes only the Data skill row and its skill audit because of the index-11 exception at `0x4143FA`. This path needs a separate rest-effect fixture.

## Startup definitions and persisted slots

`CObjectDB::Open` attempts `Config\InitSkill.txt` at `0x44C221`, after `InitNPC.txt` and before `Quest.txt`. A missing file fails at `0x44C340`. A recognized `skill` record calls the normal object loader. At the record's closing parenthesis, that loader calls the object's setter and `OnLoad`. A failed `OnLoad` logs `Invalid format %s line(%d) at CObjectDB::Load` at `0x44C7C6`. The file loader logs `Invalid format %s(%d) at CObjectDB::Open(Load())` at `0x44C480`, returns false, and prevents the startup caller from proceeding to `Quest.txt`. An empty file reaches successful EOF at `0x44C50E`. Top-level token recovery is separate from this record failure.

`CInitSkill::Set` at `0x47EEF0` accepts numeric `class` and `index` fields. It reads `limit` as minimum player level, specialty bit number, prerequisite index and prerequisite rank at `0x47F06F–0x47F0D2`, and reads `maxlevel` at `0x47F0DE`. The specialty mask is `1 << specialtyBit`. `CInitSkill::OnLoad` at `0x47F1E0` looks up the pre-registered class-zero through class-two prototype at `index + (class << 16)`, copies the definition fields and resets its record state. A record referring to an unregistered player skill fails that lookup at `0x47F245`, then propagates the loader failure above.

Class `-1` uses the transform prototype table at `0x47F275`. Class `-2` uses the monster prototype table and checks its index against `g_nMonSkill` at `0x47F286`. Other classes fail with a class diagnostic at `0x47F2C1`. Startup record eligibility follows these prototype tables. The class-zero indices below only describe the first learning and upgrade fixtures.

The factory registers class-zero index 1 as `CBehead` at `0x4AE9BE` and index 3 as `CThunder` at `0x4AEA5C`. Their vtables at `0x4BC490` and `0x4BC690` use the generic learning and upgrade gates and a no-op passive hook. Data creates a starter rank-1 row for index 1. DB load still resolves the class prototype and assigns known persisted records by slot at `0x47F72E`. The later row wins if a slot appears twice. An unknown index below 84 logs at `0x47F744`, but the outgoing skill snapshot retains the raw list. Without a configuration record on fresh startup, the built-in prototype still exists. Its default specialty mask and maximum rank are both zero, which makes generic learning and upgrade ineligible. [Persisted skill snapshot](CHARACTER_SKILLS.md)

The rebuilt startup loader registers verified player, transform and monster prototype keys and publishes the registry with the other startup assets only after a successful open. A known prototype without a record has zero eligibility fields. The registry retains the fields used by learning and rank upgrades. The other supplied field shapes are parsed for startup, with their gameplay effects pending.

A disposable Win32 parser run loaded all 198 skill records from the supplied Clean Repack `InitSkill.txt`. Its SHA-256 was `5B20E715A13C128A42DCEF1E087C9851D68AA38D6351289D8EAE8C4DE9BA0CB8` before and after the run. Generated cases exercised repeat registration, transform fields, an empty file and both invalid-prototype diagnostics. Empty numeric fields in the supplied file resolve to zero through the original numeric getter at `0x40C8E5` and nil return at `0x48E5A7`.

## Acceptance fixtures

Use a class-zero character at level 2 with specialty mask 1, three available skill points, a persisted index-1 rank-1 row and no index-3 row. A generated startup file can use these records. The client frame examples use decoded bytes.

```text
(skill (class 0) (index 1) (limit 1 0 0 0) (maxlevel 3))
(skill (class 0) (index 3) (limit 1 0 1 2) (maxlevel 3))
```

- Check silent pre-entry requests, index-3 learning before its prerequisite, an unsupported index and absent-slot upgrade.
- After entry, upgrade index 1. Expect client frames `06 00 45 18 02 00` and `05 00 51 01 02` in order. For PID 4321, expect Data frame `0B 00 0A E1 10 00 00 01 02 02 00`. Leave the connection active and verify a second upgrade stays quiet at player level 2.
- Learn index 3. Expect client frames `06 00 45 18 01 00` and `05 00 51 03 01`, then Data frame `0A 00 09 E1 10 00 00 03 01 00`. Repeat learning and verify silence while a point remains.
- Check the separate positive-balance, configured maximum-rank and specialty gates. Verify a missing startup file, an empty file and an unregistered skill record each take their documented startup branch.
- In disposable DataSvrT, fence the writes with a subsequent load of the same PID. Verify persisted ranks 2 and 1, remaining balance 1, both audit pairs, and unchanged neighboring character and skill rows.

Use generated definitions for these cases. Other class-specific gates, passive effects, combat execution, automatic learning, and matching-original runtime traces remain open.

## Rebuilt class-zero progression

Both Win32 Main suites exercised class-zero skill 1 at rank 1 and the prerequisite-based learn of skill 3 through an entered client. They checked the exact skill-point and skill result notices, DB9 and DB10, the logout save, and silence for pre-entry, missing prerequisites or slots, unsupported indices, duplicate learns, wrong specialty, maximum rank, insufficient level, and zero points.

The `-VerifySkillProgression` fixture passed with both Main configurations against both rebuilt Auth and Data configurations. The client reloaded rank 2 for skill 1 and rank 1 for skill 3 with one skill point left. Disposable SQL audited the two skill mutations and their corresponding point updates independently of the full logout save, and verified a neighboring character, restored fixture state and the matching Data log sequence.

The rebuilt handler now follows the captured47F7A0/47F970 order: commit passive/rank/cost locally, attempt all applicable private/party notices, then attempt the one-way DB9/10 write unconditionally. A Data queue failure does not roll back the local transition, and a client queue failure does not skip that write. The handler returns the aggregate client queue result. Healthy native skill/vitality and process bytes are revalidated in the learned-blocking slice. Actual original queue-failure execution and literal cross-socket scheduling remain untested; this failure boundary is a static parity claim. [Blocking verification](LEARNED_BLOCKING.md).

## Reinforce Vitality progression evidence

The class-qualified slot-30 registrations refer to the vtable at `0x4BE398`. It uses `CUpReinforceVitality::CanLearn` at `0x48ED70`, which requires the configured minimum level and specialty greater than 3. The common learn path still enforces its configured prerequisite. The slot's custom upgrade gate at `0x488160` requires current rank below the configured maximum and player level at least `5 * currentRank + 50`.

The passive callback at `0x488010` runs before the skill result notice. On learn it adds the rank-one HP bonus. On upgrade it removes the old rank bonus and applies the new one. The call to property 5 sends the current and maximum HP words, then the party update described in the property notes. The point-cost check at `0x47FE8E` exempts slot 30 when specialty is greater than 3. With specialty 3 or lower, an already registered slot can pass the upgrade gate and pays one point. The dispatcher requires a positive point balance even when the action is free. DB9 or DB10 carries the unchanged balance for a free action. These callback, gate, cost and vtable ranges match the confirmed Main PE. [Property and party details](STAT_ALLOCATION.md#additional-base-selectors)

A generated class-zero level-55 profile with specialty 4, Health 25, current HP 10, one skill point and no slot 30 can learn and upgrade a configured slot to rank 2 for no points. Its maximum HP is 1,223 after learning and 1,235 after upgrading. Expect the property-5 HP notice, followed by the respective skill result, with no property-24 notice. The next upgrade requires level 60.

Both Main Win32 component suites verified these exact notices and DB writes. They also verified the paid upgrade with specialty 3, its HP-before-points order, and quiet rejection below the configured learn level, at the rank cap, without a skill point, and before world entry. The skill sends the party HP update through the same function used by base Health allocation and HP refresh. The native party fixture verifies that shared frame on both member sockets. A party trace initiated by a Vitality skill request remains open.

All four rebuilt sibling pairings passed `-VerifyVitalityProgression`. They checked the exact learn and upgrade notices, then reloaded rank 2, current HP 10, maximum HP 1,235 and one unspent point. Disposable SQL verified the two rank writes, both unchanged balance writes separately from the full logout save, the untouched sentinel, the ordered Data logs, and fixture restoration. Matching-original runtime comparison remains open.
