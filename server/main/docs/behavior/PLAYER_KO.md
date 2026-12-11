# Player knockout and ordinary revival

The Clean Repack reference `MainServer - 3.exe` has SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. This note covers an entered player killed by an ordinary unparented race-1 monster. Duel, PvP, protection effects, linked resurrection, and event maps have separate branches. [Monster retaliation](MONSTER_RETALIATION.md)

## Lethal attack

`CPlayer::Damage` clips primary and secondary losses to the remaining HP at `0x45190E–0x4519AC`. If the result is lethal, it sets HP to zero at `0x4519C5`, clears general-state bits `0x8004` and the low magic-state bit `1`, and sets general-state bit `0x02` at `0x4519FD–0x451A13`. The ordinary race-1 monster's virtual slot `+0x40` returns true via `0x48FC80`. With the victim's qword state mask `0x100` clear, the death branch increments the `Killed` dword at `player+0x228` at `0x451B58`. The original retains MP and current experience through ordinary lethal damage.

The neutral lethal branch emits the following frames in order. The surviving-hit branch continues to use the ordinary result through the same caller.

| Audience | Opcode and body | Evidence |
| --- | --- | --- |
| Player's scene | S2C 61 `db {victimRuntimeId, 9}` | `0x451C7E`. Header `08 00 3D`. The broadcast uses the victim's tile and the ordinary 25-tile radius through `0x40BA50`. |
| Victim's party, when present | S2C 85 `dbdd {victimRuntimeId, 7, 0, maximumHp}` | `0x451CD9` through `0x45FEFB` and `0x44E651`. |
| Monster's scene | S2C 62 `ddwwb {monsterRuntimeId, victimRuntimeId, primaryLoss, secondaryLoss, flags}` | `0x43D847`. The ordinary accepted hit sets flags bit 0. The victim's reported losses are clipped, including exact depletion. |

The neutral lethal path sends no private HP property frame or immediate full DB save. `CPlayer::Damage` records the last damage clock at `0x451721` and arms `player+0x5AC` and `player+0x5A8` from separate `GetTickCount()` calls plus 600,000 ms at `0x451C86–0x451CA8`. The latter field serves normal attack pacing at `0x45C811`.

The monster vtable at `0x4B91D8` maps the attacker kill callback at `0x451C1E` to the no-op at `0x4021A0`. A separate virtual at `0x451CBA` maps to `0x43D410`. It erases the victim's hostility contribution, drops that list reference, and clears the selected maximum if applicable. The next AI scan at `0x43D0A5–0x43D0D0` sees a non-normal target and clears the retained target reference through the target setter. The victim remains a resident with the same runtime ID. A newly visible S2C 50 announcement includes `0x02` in the general-state dword. [World entry](WORLD_ENTRY.md)

C2S 15 reaches the normal-state check at `0x45C74D`, so HP zero or general-state KO rejects the attack before the hit calculation. C2S 20 and 21 reach `CanMove` at `0x46CD70`. Its general-state mask `0x26` includes KO. The original responds with private S2C 33 `ddddw {runtimeId, currentX, currentY, currentZ, direction}` at `0x46CDBF` and leaves position unchanged.

## Ordinary revival and experience penalty

The one-second player tick tests KO at `0x4526E3`. It skips both passive recovery branches while KO remains set. When its sampled unsigned clock reaches `player+0x5AC`, it calls the ordinary revival function `0x464550`. An entered player's C2S 37 dispatch from the raw jump table at `0x45654C` also calls `0x464550` at `0x454412` during KO, with no request body consumed by that case. The explicit request resets `player+0x5A8` to the current clock at `0x454423`. The revival routine tests general-state bit `0x08` to keep an outstanding offer from repeating. [Player timer](ENTRY_VITALS.md)

The normal revival branch adds maximum HP through property selector 7 at `0x4645AE`, including the normal party HP notice when applicable, and adds maximum MP through selector 8 at `0x4645CA`. Both values clamp to their maxima. The owner receives the ordinary S2C 69 `bw` notices for HP then MP. The server sets general-state bit `0x08` for pending revival travel at `0x4645D5`, while `0x02` remains set. It then applies the experience penalty with reduction zero at `0x4645DF` and removes the relevant buff entries via mask `0x100` at `0x4645EC`.

`0x4643A0` skips the penalty through level 5. Above level 5 the neutral base is `floor(threshold[level] × (2 + floor(min(Killed, 20) / 5)) / 100)`. The threshold is the full experience required from the current level in the signed 64-bit table at `0x4D66F0`. The `Killed` count already includes the lethal event. The updater subtracts at most the current experience and writes S2C 69 `bII {25, remainingExperience, negativeAppliedLoss}` at `0x4593D7`. A neutral level-six player at the first death has threshold 542 and loses 10 points when at least that much is available. The subtraction may emit a zero-delta notice when the current balance is zero. Character level and point allocations stay unchanged. The tile check at `0x464442` can suppress the penalty for map attribute `0x100000`. The special flags checked at `0x4643BF`, `0x464458`, `0x464486` and `0x4644B3` bypass or reduce the penalty and then clear the corresponding flag. [Experience property format](MONSTER_EXPERIENCE.md)

The revival point is indexed by the load record's `RevivalId` byte. The seven-dword row for ID zero at `0x4D77C8` is `{0, 257330, 259390, 16168, 0, 0, 0}`. It uses map zero and independently draws X and Y within 32 pixels of their respective centers, inclusive. The saved point fallback can change the ID before the offer and writes DB 36 `db {persistentId, revivalId}` at `0x4646DB` in that case. The ordinary zero-ID path sends only the travel frames below after restoration, penalty and buff handling. A matching fixture needs a registered map and the destination cells as well as the death scene.

| Phase | Frames and effects |
| --- | --- |
| Offer | Private S2C 70 `bdddb {map, x, y, z, 0}` at `0x45CD44`, then S2C 22 `bb {destinationMapCode, 0}` at `0x45CD6B`. The pending map and coordinates are staged at `0x45CD03–0x45CD1A`. |
| Acknowledgment | C2S 18 `bd {accepted, z}`. A zero response leaves relocation pending. A nonzero response unlinks the old resident and emits S2C 55 to old sight at `0x45CF12`, clears general-state bits `0x0A`, and sends private S2C 46 `dd {runtimeId, generalState}` at `0x45CF4E`. It installs the same runtime ID at the offered map and X/Y with the acknowledgment's Z and publishes the ordinary destination scene at `0x45D0AE`. |

The ordinary offer and acknowledgment send no full save. The existing periodic or entered retirement save later carries the remaining experience, `Killed` byte, and committed position. Non-ordinary revival variants at `0x464750` and `0x464950` use their own restoration and penalty gates. [Saved-position travel](SAVED_DESTINATION_EDITS.md#saved-position-travel) · [Full save layout](CHARACTER_SAVE.md)

## Disconnect and reload ownership

Entered `CPlayer::OnDelete` releases party membership at `0x450F46`. Its ordinary KO branch at `0x450F93–0x4511C9` attaches a persistent marker of type 65 with initial remain 600 seconds at `0x451122–0x45113A`. The marker's attach virtual at `0x409A40` immediately sends DB opcode 25 `dbdb {persistentId, 65, 600, 0}`. Additional entries 66, 67 and 68 can retain the separate loss modifiers. The ordinary full DB2 save sends flag 0, current HP zero, unchanged pre-penalty experience, and the incremented `Killed` byte. Then event saving runs, and `SaveAllBuff` calls the marker's save virtual at `0x4098A0`, which sends the same opcode 25 row with mode 2. These frames have length 13. A marker that was already loaded is reused, preserving its current remain. After saving, retirement unlinks the resident and publishes S2C 55. A loaded-only disconnect skips the entered save branch.

DB1 appends a byte buff count and `bd {type, remain}` rows before the final load guild ID. Main reads them at `0x457C28–0x457C8D`. Applying marker 65 from DB uses its load virtual at `0x4099E0`, sets general-state bit `0x02`, and seeds both clocks with current tick plus signed remain times 1,000 ms. The one-second buff visit decrements remain and sends a mode 2 update when it reaches a nonzero multiple of 60. Expiration or explicit removal sends mode 1 via `0x409A80` with the current remain. The marker's `0x100` buff-family mask places it among the entries cleared by ordinary revival. In the separate protected disconnect branch at `0x450FC5–0x451118`, the player receives full HP and the revival position before saving, with no ordinary marker insertion.

DataSvrT opcode 25 reads `dbdb` at the original handler dispatch `0x41173D`. The stock branch at `0x415180` maps modes 0, 1 and 2 to insert, delete and update on `BuffRemain` keyed by PID and type, with no reply. Rebuilt DataSvrT uses the same format and operations. The original `DBServer - 2.exe` SHA-256 is `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`. Its load query at `0x42BF14` selects all `Type, Remain` rows for the PID. The original applies a zero-duration marker to KO state with an immediate revival deadline. Its first visit decrements the stored dword with wrap at `0x40983D` before checking that deadline. [Data dispatcher evidence](../../../DataSvrT/docs/reverse/OPCODE_TABLE.md) · [Data SQL behavior](../../../DataSvrT/docs/reverse/function-415180-decompile.txt)

## Static verification and coverage

These half-open ranges matched the raw Clean Repack PE and the active original IDB byte for byte.

| Behavior | Matching ranges |
| --- | --- |
| Damage, ownership and party | `0x409720–0x409744`, `0x40B280–0x40B2E4`, `0x40B980–0x40BA61`, `0x43D060–0x43D12C`, `0x43D410–0x43D47A`, `0x43D510–0x43D865`, `0x44E610–0x44E673`, `0x451530–0x451CE9`, `0x45FEB0–0x45FF1C`, `0x4B91D8–0x4B92DC`, `0x4BA660–0x4BA720` |
| Movement and revival | `0x4418E0–0x441920`, `0x452620–0x452803`, `0x452FA8–0x45320C`, `0x453639–0x453685`, `0x4543EB–0x4544A7`, `0x4545A1–0x4545F4`, `0x45654C–0x4566AC`, `0x458F80–0x459123`, `0x45931A–0x4593E4`, `0x45C740–0x45C861`, `0x45CC90–0x45CD79`, `0x45CD80–0x45CDF0`, `0x45CE50–0x45D0C9`, `0x4643A0–0x46454A`, `0x464550–0x46474D`, `0x464750–0x464B38`, `0x46CD70–0x46CE16`, `0x493EB0–0x493EDF`, `0x4D66F0–0x4D6A10`, `0x4D77C8–0x4D77E4` |
| Retirement and marker | `0x409830–0x4098D8`, `0x4099E0–0x409ABB`, `0x40B330–0x40B3CA`, `0x40B870–0x40B919`, `0x450E60–0x451323`, `0x457C28–0x457C9A`, `0x4586A0–0x4587FA`, `0x4B49E0–0x4B4A18` |

The two immediate deadline additions encode `05 C0 27 09 00` at `0x451C8C` and `0x451CA0`. The tick compares the result with `jb` at `0x4526F8`. The raw `bII` format reads `62 49 49 00` at `0x4BAC50`. The in-place `ret` at `0x493EDE` leaves the pushed zero on the stack for the second map-state byte. The disconnect timer argument is the full `68 58 02 00 00` at `0x451122`.

The matching-original trace in `mainsvrt-parity-dce93f3a510b48b285f2ecc23fe7fbc3` observed five ordinary 25-point losses, S2C 61 with action 9, then the last S2C 62 with a 24-point loss. Disconnect sent DB25 insert `0D0019E1100000415802000000`, DB2 with HP 0, `Killed` 1 and EXP 0, then DB25 update `0D0019E1100000415802000002`. Separate manual and deadline revival traces use an authored loaded marker and a level-six profile with a nonzero experience balance. [Verified revival scope](PLAYER_REVIVAL.md#runtime-verification)

The rebuild's ordinary KO persistence slice supports an empty buff list and one type-65 marker, including a row with zero remaining seconds. It writes a new marker before the ordinary property save and follows the save with the current marker state. It services a loaded marker once per player timer visit, writes the minute checkpoints and expiry delete, and suppresses neutral passive recovery during KO. Manual and deadline revival use the default point. Special protection states, alternate points and additional persisted loss modifiers remain open.

Debug and Release rebuilt DataSvrT passed the direct disposable KO persistence cases. Following each type-65 insert, update, zero update and delete, a same-PID DB1 load returned the exact buff rows without a separate mutation acknowledgment. SQL readback confirmed the expected value and preserved both a different type for the same PID and a type-65 marker for another PID. All `Player` rows stayed unchanged during these marker-only writes.

Both Win32 native suites passed lethal damage, party HP routing, the KO movement correction, recovery suppression, a later viewer's KO state, and ordered persistence on disconnect. A scripted marker reload retained KO and its current countdown without another insert. The matching original and both standalone builds also passed the scoped lethal fixture with complete save bytes, including the marker insert, HP0/Killed1 save and marker update. The original KO-retirement through DataSvrT into a later reload remains a distinct open comparison.
