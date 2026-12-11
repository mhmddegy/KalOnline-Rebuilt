# Ordinary player revival

The matching Clean Repack original has SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. This contract covers ordinary KO and the default `RevivalId` zero. Special protection, alternate revival points and linked revival have separate branches. [Lethal damage and KO persistence](PLAYER_KO.md)

## Trigger and offer

C2S 37 dispatches from the entered-client jump table to `0x4543EB` and tests `(clientState & 9) == 8`. The case consumes no body, calls `0x464550`, then sets the attack clock at `player+0x5A8` to the current tick at `0x454423`, including when the request repeats while an offer is pending. The ordinary body in `0x464550` tests the pending bit at `0x46458A`. The runtime contract below covers manual requests while KO is active. The one-second player visit services buff markers before sampling its clock at `0x45266D`. With KO active, it calls the same revival routine when unsigned `now >= player+0x5AC` at `0x4526F2–0x4526FD`. The automatic call leaves the attack clock alone. Ordinary lethal damage sets both clocks to the current tick plus 600,000 ms. A reloaded type-65 marker sets them to the load tick plus its remaining seconds times 1,000, using ordinary DWORD arithmetic. A loaded-only character can receive the automatic offer before entering. The travel acknowledgment requires entry.

The following sequence is shared by manual and automatic revival. The pending bit gate at `0x46458A` prevents repetition. KO remains set throughout the offer.

| Order | Observable effect or stage | Original evidence |
| --- | --- | --- |
| 1 | Owner S2C 69 `bw {7, maximumHp}`. If grouped, the HP update also sends party S2C 85 `dbdd {runtimeId, 7, maximumHp, maximumHp}`. | `0x4645AE`, `0x45903B`, `0x459048` |
| 2 | Owner S2C 69 `bw {8, maximumMp}`. Both vital updates add the respective maximum and clamp. | `0x4645CA`, `0x45911B` |
| 3 | Set pending revival bit `0x08` alongside KO `0x02`. | `0x4645D5` |
| 4 | For eligible level 6 and above, apply and send the experience loss. | `0x4645DF`, `0x4643A0`, `0x4593D7` |
| 5 | Remove any present KO marker, writing DB25 `dbdb {persistentId, 65, remainingSeconds, 1}`. A fresh KO has no attached persistence marker until retirement. A marker already expired by this tick sends only its expiry delete. | `0x4645EC`, `0x40B8C1`, `0x409AB0` |
| 6 | Draw X and Y, validate the destination map and registered cell, then stage the destination and emit private S2C 70 `bdddb {map, x, y, offeredZ, 0}` followed by S2C 22 `bb {destinationMapCode, 0}`. | `0x46470D`, `0x464726`, `0x45CCC9–0x45CD6B` |

The ordinary experience penalty is `floor(ExperienceForNextLevel(level) × (2 + floor(min(Killed, 20) / 5)) / 100)`. For monster-caused KO, `Killed` was already incremented at death and remains unchanged during revival. Ordinary player-caused KO preserves it and can attach a separate type67 penalty; [neutral PK ownership and reduced loss](PLAYER_LETHAL_COMBAT.md). The original stores it as a dword in memory and transmits the low byte in DB2. The experience balance floors at zero. The property frame uses `bII {25, remainingExperience, negativeAppliedLoss}` and can carry a zero delta. For consumption in the existing unsigned wire encoder, the final argument is the two's-complement dword pair, `0ull - appliedLoss`. The raw source tile attribute `0x00100000` suppresses the penalty. Its test at `0x45CE3E` checks the whole tile's attribute dword and does not check subtiles. The rebuild's `IsTileAvailable` combines an attribute mask with a subtile, so this penalty check needs the raw attribute.

The default seven-dword row at `0x4D77C8` is `{0, 257330, 259390, 16168, 0, 0, 0}`. Each horizontal offset is `Next() % 65 - 32`, first X, then Y, through the shared original RNG at `0x496C80`. The build can use `CServerRandom` for both draws. All default destinations fall in ordinary surface cell `(31,31)` and can use an authored `n_031_031.ksm` fixture. The zero mask used for the travel offer at `0x45CCE3` checks for a registered cell. The earlier health, experience and marker mutations happen before this check, even when a destination is absent. Only actual offers populate the ordinary supported acknowledgment path. A fallback that changes a nonzero `RevivalId` writes DB36 at `0x4646DB`; the default row avoids this branch.

## Acknowledgment and retirement

C2S 18 decodes `bd {accepted, z}` at `0x453664`. The first field is a byte and every nonzero value accepts. A zero response does not relocate, change the pending destination or clear KO. Acceptance removes the old resident at `0x45CEAB` and sends S2C 55 `d {runtimeId}` to old sight at `0x45CF12`. With revival pending, it then clears general-state bits `0x0A` and privately sends S2C 46 `dd {runtimeId, generalStateAfterClear}` at `0x45CF4E`. The neutral state is zero. It installs offered map and X/Y with acknowledgment Z verbatim, including zero, and retains the runtime ID and facing. The destination sight traversal at `0x45D0AE` exchanges creates with nearby players and sends nearby actors, monsters and players to the mover. It does not send the mover a new self S2C 50. [Ordinary travel](SAVED_DESTINATION_EDITS.md#saved-position-travel)

The offer and acknowledgment send no full property save. Entered retirement after acknowledgment saves restored HP/MP, updated experience, unchanged `Killed` and committed position through DB2. Retirement before acknowledgment still takes the KO branch. For an ordinary unprotected player it inserts a fresh marker with 600 seconds, saves the already restored vitals and penalized experience at the old position, then updates the marker. This edge distinguishes pending revival from a completed revival.

## Rebuild integration and checks

- Preserve the decoded profile's `RevivalId` byte after face and hair. Keep the KO flag and the pending revival flag distinct from the shared staged map and X/Y record. The original's pending flag is a general-state bit and is also visible in new S2C 50 scenes during the offer.
- Reuse the travel offer codec, the existing C2S 18 decoder, and the scene relocation path. Add the private state packet after the old-scene removal and before destination creates. Keep the tracked offer requirement for the supported ordinary lane.
- Use the same injected DWORD clock for the KO deadline and attack cadence. Process a loaded marker's decrement and checkpoint first. Do not run the ordinary HP/MP recovery branches on the same visit as a KO offer.
- A neutral class-zero level-six fixture with base Health and Wisdom 1, HP 0, MP 10, EXP 19 and `Killed` 1 produces HP 219, MP 189 and EXP 9 with delta −10. Verify marker deletion and both offer frames, then send zero ACK followed by positive flag 2 and Z 0. Use one observer at the old scene and another in sight of every possible new destination. Verify final DB2 and same-PID readback, and repeat with an authored short marker and automatic deadline.

The active IDB matched the raw original PE in these half-open virtual address ranges.

| Scope | Ranges |
| --- | --- |
| Triggers and loss | `0x452620–0x452803`, `0x453639–0x453685`, `0x4543EB–0x454439`, `0x4643A0–0x46454A`, `0x464550–0x46474D` |
| Travel and destination sight | `0x45CC90–0x45CD79`, `0x45CD80–0x45CE43`, `0x45CE50–0x45D0C9`, `0x4908E0–0x490A30`, `0x493390–0x4934E2` |
| Destination and RNG | `0x406E10–0x406E39`, `0x496C80–0x496CD0`, `0x4D77C8–0x4D77E4` |

## Runtime verification

The hash-matched original passed the manual, deadline and pending-logout cases on authored terrain. The loaded level-six character entered with KO bit `0x02`. Each offer delivered `06004507DB00`, `06004508BD00` and `140045190900000000000000F6FFFFFFFFFFFFFF` before the travel and map-state frames. The timer case used a two-second marker and delivered the HP notice 2,706 ms after the load reply in the retained reference run. Manual removal sent DB25 mode 1 with 600 seconds in that run. The deadline sent mode 1 with zero.

Both acknowledged cases verified the same runtime ID in the private state update, the destination actor announcement, the offer's exact X/Y and acknowledgment Z zero in the 52-byte retirement save. The pending-logout case retained old coordinates `(96,128,11)` and sent DB25 insert, DB2 with HP 219/MP 189/EXP 9/`Killed` 1, then DB25 update for the new 600-second marker. The original captures are archived with their inputs and normalization rules. [Reference contracts](../../tests/parity/traces/README.md)

The matching original and both standalone Win32 rebuilds passed all three cases in `mainsvrt-parity-565df001ddc64df88914783d2b42ade9`. Their nine normalized contracts matched the archived reference. Each run validates the actual offered coordinates, allocated IDs and marker duration before normalization. The deadline HP notice arrived after 2,722 ms on the original, 2,781 ms on Debug and 2,767 ms on Release in that run.

The fixture supplied the KO marker in an authored DB1 reply and captured subsequent database writes on the loopback stream. An end-to-end round trip from original KO retirement through DataSvrT and a later DB1 reload remains open. The process traces cover destination scene delivery to the mover. Retained old-scene observer delivery and a grouped revival trace remain separate original-runtime coverage.

Both Win32 native suites passed manual revival with an old-scene and destination observer, same-ID relocation, private state before destination creates, and the complete acknowledged save. The automatic case passed before entry, rejected an early acknowledgment, exposed pending state `0x0A` on entry and retained KO on unacknowledged retirement. A separate zero-duration marker case confirmed predecrement to `0xFFFFFFFF`, deletion carrying that exact remaining count, immediate due revival and an experience notice with both remaining and delta zero. The fixture registers both authored cells before starting the listener.

Both standard Win32 solution builds generated the executable, PDB and MAP. The focused sibling regression in `mainsvrt-data-session-ef8ae04ce27842fb83bbe6ad53619647` passed both current Main harnesses against rebuilt Release DataSvrT and the AuthSvrT game-listener fixture. It verified stat and Vitality progression, manual equipment, monster promotion and saved-position travel with exact disposable SQL readback and audits. This is regression coverage for the shared session, save and travel paths; the revival process comparisons above use synthetic peer replies.

Shared EXP signedness follow-up: original property25 mode0 at0x459319 compares signed64 totals. A negative total takes the floor branch and its notice negates the old total (EXP−5 becomes0 with delta+5). The rebuilt normal loaded-only revival now verifies this case alongside the existing zero-marker and positive-loss cases in both expanded native suites. This negative-total edge has static original and rebuilt runtime evidence; no new matching-original revival process claim is made. [Signed EXP contract](QUEST_EXPERIENCE.md).

Neutral player-PK follow-up now removes the ordered supported flag256 marker list, including67 before65 after normal reload. Type67 restores transient64, which divides eligible ordinary revival loss by10; marker detachment itself does not clear that flag. The level-six EXP19/Killed0 original and both rebuilds give18 with delta-1. Existing monster EXP19/Killed1 without that flag remains9. [Exact process and SQL evidence](../reverse/player-lethal-verification.json).
