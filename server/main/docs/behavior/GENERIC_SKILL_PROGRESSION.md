# Generic skill learning and upgrades

The Clean Repack Main PE has SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Its bytes agree with the active IDB across `PlayerSkillInit` at `0x4AE930–0x4B23BB`, all 130 distinct constructor bodies and all 130 vtable prefixes used by its 152 player registrations. The request handlers, generic gates, passive stub and point-cost routine also agree. This is static recovery.

## Eligibility by action

The factory key is `index + (characterClass << 16)`. For each key, follow the constructor immediately before its map insertion to the vtable it installs. Skill progression calls three virtual slots.

| Slot | Original target | Behavior |
| --- | --- | --- |
| `+0x08` | `0x4488D0` | Passive stub. It returns with `ret 0x0C` at `0x4488DA` without changing character or skill state. |
| `+0x2C` | `CSkill::CanSkillUp` at `0x481000` | Current rank below configured maximum and player level at least configured minimum plus current rank. |
| `+0x3C` | `CSkill::CanLearn` at `0x480E40` | Player level at least configured minimum and a nonempty intersection of the configured and character specialty masks. |

Learning calls `CanLearn` at `0x47F833`, then checks the prerequisite and calls the passive at `0x47F889`. Upgrading calls `CanSkillUp` at `0x47F9A5` and the passive at `0x47F9D7`. The two operations can use their generic rule independently. These lists contain the skills with a no-op passive and the generic gate for each action.

| Class | Generic learn | Count | Generic upgrade | Count |
| --- | --- | ---: | --- | ---: |
| 0 | 0–1, 3–5, 7–10, 13–29, 31–35, 62, 80–81 | 34 | 0–1, 3–5, 7–10, 13, 15, 20, 35, 62, 80–81 | 16 |
| 1 | 0–5, 8–10, 15–29, 31–62, 80–81 | 58 | 0–5, 8–10, 15–29, 34, 41, 43–45, 47–48, 59, 62, 80–81 | 35 |
| 2 | 0–1, 3–4, 6–7, 9–10, 13–19, 21–29, 31, 33–45, 62, 80–81 | 41 | 0–1, 3–4, 6, 9–10, 13–15, 62, 80–81 | 13 |

These ranges cover 133 learn actions and 64 upgrades. All 64 upgrade entries also use generic learning. Every other player prototype has an action-specific gate or passive outside the corresponding list. The list controls runtime behavior for the covered actions. Startup continues to load definitions according to the full original prototype catalogue. [Original requests, startup definitions, and persistence](SKILL_PROGRESSION.md)

## Point cost

`CPlayerSkill::IsSpendSUPointSkill` at `0x47FD70–0x47FEFB` checks the current specialty mask and the resulting rank. The learn path installs rank 1 before calling it at `0x47F8A0`. The upgrade path stores the increased rank before calling it at `0x47F9EA`. These are all the no-cost cases.

| Specialty mask | Class | No-cost indices |
| --- | --- | --- |
| Any | Any | 11 |
| At most 3 | 0 | 15 at all ranks. 4, 6 and 14 at resulting rank 1. |
| At most 3 | 1 | 5 and 17–21 |
| At most 3 | 2 | 7 and 15 |
| Greater than 3 | Any | 30 |
| Greater than 3 with bit `0x08` set | 0 | 14, 18 and 35 |
| Greater than 3 with bit `0x08` set | 1 | 61 |

Every other successful action spends one point. The client request requires a positive pre-action balance even for a no-cost skill. Spending emits S2C 69 `bw {24, remaining}` before S2C 81 `bb {index, rank}`. A no-cost action emits S2C 81 and sends the same Data opcode with an unchanged point balance. Data updates and audits that unchanged balance as usual for opcode 9 and for opcode 10 unless the index is 11. [Data skill mutations](../../../DataSvrT/docs/behavior/OPCODES_04_10_ITEM_SKILL.md#case-9---insertskill)

## Generated acceptance fixtures

These are proposed test profiles. Use an entered character of the specified class at level 2, a generated skill record with `(limit 1 0 0 0) (maxlevel 3)`, and the listed starting points. Give each SQL profile a distinct row and compare its own post-action rank and balance. The opcode examples use decoded client bytes.

| Class and skill | Start | Action | Expected client | Expected Data payload |
| --- | --- | --- | --- | --- |
| Class 1 index 5 | Specialty mask 1, no rank, 3 points | Learn | `05 00 51 05 01` only | Opcode 9, `{PID, 5, 3}` |
| Class 1 index 5 | Result of preceding learn | Upgrade | `05 00 51 05 02` only | Opcode 10, `{PID, 5, 2, 3}` |
| Class 2 index 6 | Specialty mask 1, rank 1, 2 points | Upgrade | `06 00 45 18 01 00`, then `05 00 51 06 02` | Opcode 10, `{PID, 6, 2, 1}` |
| Class 0 index 4 | Specialty mask 3, no rank, 2 points | Learn | `05 00 51 04 01` only | Opcode 9, `{PID, 4, 2}` |
| Class 0 index 4 | Result of preceding learn | Upgrade | `06 00 45 18 01 00`, then `05 00 51 04 02` | Opcode 10, `{PID, 4, 2, 1}` |
| Class 0 index 15 | Specialty mask 3, rank 1, 2 points | Upgrade | `05 00 51 0F 02` only | Opcode 10, `{PID, 15, 2, 2}` |
| Class 0 index 15 | Specialty mask 4, rank 1, 2 points | Upgrade | `06 00 45 18 01 00`, then `05 00 51 0F 02` | Opcode 10, `{PID, 15, 2, 1}` |

For class 1 index 5, repeat a valid action setup with zero points and require client and Data silence. To check independent eligibility, class-zero index 34 has generic learning and no-op passive. Its upgrade always fails at `0x48F1F0`. A generated index-34 record with the preceding fixture limits can learn rank 1. An upgrade request at level 2 with a point still available stays quiet. Fence live Data writes with a later same-PID load, check the skill and point audits, and verify unrelated rows remain unchanged.

## Small custom upgrade gates

These no-op passive skills already qualify for generic learning. Their upgrades use the following original functions instead. The Clean Repack PE agrees with all three gate bodies.

| Original gate | Class-qualified indices | Upgrade rule |
| --- | --- | --- |
| `0x489EA0` | Class 1 indices 46, 50, 51. Class 2 indices 24, 25, 26, 38, 39. | Current rank 1, configured maximum above 1 and player level at least 64. |
| `0x489F20` | Class 1 index 52. Class 2 indices 28, 29, 34. | Current rank 1, configured maximum above 1 and player level at least 65. |
| `0x48F1F0` | Class 0 index 34. Class 1 indices 54, 56, 60, 61. Class 2 indices 31, 33, 43–45. | Always rejects the upgrade. |

## Rebuilt coverage

The runtime selects the learn and upgrade rules independently by class and index. It uses the 133 generic learn routes, 64 generic upgrade routes and 12 one-step custom upgrades above. It computes the cost from the resulting rank, commits local effects and emits the applicable point/skill notices before attempting one-way persistence; a queue failure does not roll back the learned transition. The no-cost actions keep the DB point field, and spending sends the property update before the skill result.

Both Main Win32 component suites verified representative exact frames for all three classes, including the class-zero rank-one exemption, specialty masks three and four, a skill that can learn and always refuses upgrade, the no-point gate even for a free skill, and both level-64 and level-65 upgrade boundaries.

All four rebuilt sibling pairings passed `-VerifyGenericSkillProgression`. The live class-one character learned skill 5 and upgraded it to rank 2 with three points remaining. The class-two character upgraded skill 6 to rank 2 and spent one point. Each client reloaded its own rank and balance. Disposable SQL distinguished rank and point operations from logout saves, verified the neighboring character and exact Data audits, and then restored the seed.

The other custom gates, passive effects, and matching-original runtime comparisons remain open.
