# Base property point allocation

The entered-session dispatch for client opcode `30` starts at `0x454274` in `CPlayer::Process`. It requires `(state & 9) == 8` and decodes one property byte with `ScanPacket("b")` at `0x45429E`. Selectors `0` through `4` are Strength, Health, Intelligence, Wisdom, and Dexterity. A selector above `4` exits at `0x4542B2` without a property update. Strength uses selector `0`. The entered branch has no additional combat or current-HP check before the cost and available-point checks.

`CPlayer::GetNeedPoint` at `0x456BC0` looks up the cost using the current base stat. A base value of at least 250 gives cost zero. The favored table is used for class-zero Strength, class-one Intelligence, and class-two Dexterity. Other class and stat pairs use the regular table.

| Cost | Regular minimum | Favored minimum |
| --- | ---: | ---: |
| 1 | 0 | 0 |
| 2 | 50 | 60 |
| 3 | 70 | 90 |
| 4 | 90 | 120 |
| 5 | 110 | 150 |
| 6 | 130 | 180 |
| 7 | 150 | 210 |
| 8 | 200 | 240 |

The handler checks for a positive cost at `0x4542D0` and compares the cost with available points at `0x4542E9`. A failed check sends client opcode `68` with `bb {26, cost}` at `0x454394`. The capped-stat case sends cost zero. Neither failure changes base properties or persists a write.

## Successful update

Main subtracts the cost through property `23` at `0x45430F`, then adds one through the selected property at `0x454330`. `CPlayer::UpdateProperty` emits the point balance first at `0x459183` using client opcode `69` with `bw {23, remainingPoints}`. The Strength branch at `0x458846`–`0x45896D` subtracts the old Strength contributions to hit and attack, increments base Strength, and adds the new contributions. It sends client opcode `69` with `bbwww {0, strength, hit, minimumAttack, maximumAttack}` at `0x458965`.

The constructor zeroes the base, flat, and percentage property sets at `0x40AA86`–`0x40AAAF`. Character load reads the base stats and point balance at `0x456DBB`–`0x456E72` and calls `ReviseProperty` at `0x456FDC` before loading skills and equipment. For an unequipped character without modifiers, `CChar::ReviseProperty` at `0x40AE20` supplies these totals using the updated Strength `STR`, Dexterity `DEX`, and level `LV`. Each division is signed integer division truncated toward zero.

```text
hit           = DEX / 8 + 15 * STR / 54
minimumAttack = (DEX - 5) / 11 + (11 * STR - 80) / 30 + 7 * LV / 10 + 1
maximumAttack = 18 * DEX / 77 + (8 * STR - 25) / 15 + LV
```

`CChar::GetStr` at `0x43BE20` can include flat and percentage modifiers. The hit and attack getters at `0x43DB60`, `0x43D9A0`, and `0x43D9D0` apply their respective percentage modifiers to the flat total. The neutral fixture keeps those modifiers at zero.

After both client notices, Main writes one Data opcode `16` with `dbwbb {PID, 23, remainingPoints, 0, baseStrength}` at `0x454373`. Data reads the word at `0x414935`, writes `PUPoint` at `0x41494A`, and parses the following selector at `0x41498E`. The selector-zero branch reads a byte and writes `Strength` at `0x41482B`. It logs `LOG_DB(0, 18, PID, 0, 0, 23, remainingPoints, 0, 0)` before `LOG_DB(0, 18, PID, 0, 0, 0, baseStrength, 0, 0)`. The original executes separate SQL updates and sends no reply. [Data property handler](../../../DataSvrT/docs/behavior/OPCODES_11_17_STORAGE_QUEST_PROPERTY.md#case-16---updateproperty)

The confirmed Clean Repack Main PE and active IDB agree at `0x454274–0x4543A0`, `0x456BC0–0x456C34`, and across the two 250-dword tables starting at `0x4D7960` and `0x4D7D48`. They also agree in the property initialization, load, update, and getter ranges used above. The confirmed Clean Repack Data PE contains the property update and audit calls at the listed Data addresses. These are static observations.

## Rebuilt Strength allocation

The character profile calculates the cost and unequipped attack totals. The session dispatcher gates the request on world entry. The stat handler retains the full signed32 point pool, updates its point/stat values and sends the two client notices in original order, then sends the one-way chained Data write (after the Health party notice when applicable). The update remains one-way, and DB failure can leave the local values visible until a reload. Cross-socket delivery timing and original SQL failure runtime remain open; no queue acknowledgment rolls the already mutated point/stat state back.

Both Win32 Main component suites entered an unarmed level-one class-zero character with Strength 59, Dexterity 5 and two unspent points. The success produced client frames `06 00 45 17 01 00` and `0B 00 45 00 3C 10 00 14 00 20 00`, in that order. For PID 4321 the Data write was `0C 00 10 E1 10 00 00 17 01 00 00 3C`. The next request produced client `05 00 44 1A 02` and no DB write. The fixture also checked quiet pre-entry and invalid requests, table boundaries including the 250 cap, and the updated values in the full disconnect save.

DataSvrT `b305a35` independently exercised the chained write and immediate same-PID readback in both Win32 configurations using disposable SQL. The write was silent. The reload returned Strength 60 with one unspent point, and the two audits appeared in point-then-Strength order. This test used a generated Data peer. Matching-original runtime and a Main-driven live SQL Strength trace remain open. [Data strength fixture](../../../DataSvrT/tests/integration/StrengthAllocationFixture.ps1)

## Additional base selectors

The confirmed Main PE and active IDB agree at `0x458980–0x458F77` and `0x40AE20–0x40B060`. The remaining successes share the preceding point notice and chained Data opcode 16. Each character property update has its own client opcode-69 payload.

| Selector | Client stat notice | Additional effects |
| --- | --- | --- |
| Health, 1 | `bbwww` with selector, Health, current HP, maximum HP, Palsy resistance at `0x458AA7` | Executes a passive-skill hook at `0x458A70` and updates party HP at `0x458AB4`. |
| Intelligence, 2 | `bbwwwww` with selector, Intelligence, minimum magic, maximum magic, Fire, Ice and Lightning resistances at `0x458C81` | Each listed resistance is `INT / 9` with no modifiers. |
| Wisdom, 3 | `bbwww` with selector, Wisdom, current MP, maximum MP, Curse resistance at `0x458E05` | Curse resistance is `WIS / 9` with no modifiers. |
| Dexterity, 4 | `bbwwww` with selector, Dexterity, hit, dodge, minimum attack and maximum attack at `0x458F6E` | Dodge is `DEX / 3` with no modifiers. Reuse the physical attack model for the other values. |

For an unmodified character `ReviseProperty` gives minimum magic `WIS / 7 + (7 * INT - 20) / 12 - 3` and maximum magic `14 * WIS / 45 + 7 * INT / 12 - 3`, using signed integer division. Health's Palsy resistance contribution is `HTH / 9` before passive effects.

The matching Main PE confirms that the minimum and maximum magic getters at `0x458210` and `0x458240` apply percentage modifiers without clamping. The dodge getter at `0x43DB90` follows the same rule, and resistance at `0x438FA0` returns the flat value. With no modifiers, Intelligence 2 and Wisdom 1 produce magic totals of -3 and -2, which enter the client notice as little-endian words `FD FF` and `FE FF`.

The class HP divisors `{10,14,13}` at `0x4D6A10` and MP divisors `{13,10,12}` at `0x4D6A1C` are used with the level baselines from `0x40AE20` and `0x451D20`. The Health and Wisdom update notices retain the current HP or MP, respectively. Health invokes skill slot 30 through `0x47FC50`, which skips an empty slot. It then invokes the party update at `0x45FEB0`. `CParty::UpdateMemberHP` at `0x44E610` broadcasts client opcode 85 with `dbdd {worldID, 7, currentHP, maximumHP}` to the party, including the allocating player.

Skill initialization registers Reinforce Vitality for slot 30 in all three classes at `0x4AF452`, `0x4B032A` and `0x4B1C8E`. `SetSkill` writes the pointer over any earlier row for the same slot at `0x47F72E`. `CSkill::Init` at `0x47F780` retains the stored byte level, including zero. The load callback at `0x488010` adds `(2 * baseHTH² / hpDen) * (10 * skillLevel + 14) / 100` to flat HP with integer division. The update callback at `0x4880D0` removes the old Health contribution and applies the new one. Other equipment, passives and effects remain unresolved.

The load path dispatches passives at `0x45708A` before writing the skill snapshot at `0x4570A8`. The HP add at `0x45A5A0` emits opcode 69 `bww {5,currentHP,maximumHP}` at `0x45A61C`. A slotted level-zero or zero-contribution passive still sends the notice. `GetMaxHP` at `0x43A200` returns its full integer result. The load and allocation notices carry low words. The party update carries full dwords, and `CParty::_Broadcast` at `0x44E740` uses its member map with no excluded socket for this update. These ranges and the skill class registrations match the confirmed Main PE.

## Rebuilt base allocation

Both Main Win32 component suites exercised all five selectors. The scripted level-one class-zero character started with 13 points and allocated 12 across Health, Intelligence, Wisdom, Dexterity and Strength. The test compared the exact point and selector notices and chained Data frames, checked both denials and the disconnect save, and verified the party HP frame on both members' sockets. Reinforce Vitality model checks covered duplicate rows, rank zero and a rank whose maximum HP exceeds a word.

All four rebuilt pairings passed `-VerifyStatAllocation` with disposable Auth and Data databases. The fixture loaded rank-two Reinforce Vitality, verified the maximum-HP notice of 16,748 before the raw skill snapshot, then saw the maximum rise to 16,882 when Health advanced from 249 to 250. Current HP and MP remained 10. A same-PID readback, ten ordered SQL updates independent of logout, the unchanged skill and sentinel player, and the Data log order were verified. Base allocation with broader skill, equipment and buff modifiers, original cross-socket timing, and matching-original runtime comparison remain open.

The quest EXP follow-up independently recaptured signed allocation guards, both complete250-DWORD cost tables and property23. Original/Debug/Release profiles load PU65535, promote to full runtime65540 (wire4), then allocate Strength60→63 at cost2 each. Remaining full pools65538/65536/65534 emit words2/0/65534 and exact12-byte chained DB16 writes; the third allocation succeeds after the visible word0. Both native suites preserve the same behavior and complete save. High-PU signed-smallint SQL durability remains outside this runtime acceptance. [EXP promotion contract](QUEST_EXPERIENCE.md).
