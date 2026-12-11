# Passive HP and MP recovery around world entry

The matching Clean Repack Main PE has SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The retained original inactive-combat run shows an activated class-zero, level-50 character with current HP and MP 10, maximum HP 981, and maximum MP 541. Its client trace records `06 00 45 07 13 00` and `06 00 45 08 0F 00` before the self scene on opcode 50. The client reads those notices after sending entry, following a 1.6-second delay after activation. The trace lacks a receive poll during that delay. [Inactive combat fixture](../../tests/parity/InactiveCombatTestSupport.ps1)

## Player timer and loaded state

`CPlayer::_Create` registers the loaded player through `0x452360` at `0x457F1F`. The registration adds the player node to the pending timer list at `0x452577`. Player timer ID 1 joins pending nodes to its serviced list at `0x44FEC2`, visits them at `0x44FEF9` and rearms for 1,000 ms at `0x44FF14`. The player constructor calls `GetTickCount` at `0x4502E7` and seeds both recovery deadlines from that same result at `0x4502F0` and `0x450302`. The selection handler constructs the player at `0x495D75`, before requesting its DB record at `0x495E48`. A newly registered player can recover on its first timer visit.

The neutral passive branch in the per-player tick at `0x452620` services a player whose deletion flag and general-state bit `0x02` are clear. It samples `GetTickCount` once at `0x45266D` and visits HP first, then MP. The routine tests the deadlines directly with unsigned comparisons. A due vital below its maximum goes through the virtual property updater with the add flag. The due branch reschedules even when the vital is already full. Current HP zero alone does not suppress this branch. KO state skips both passive branches and retains their deadlines until the separate revival path applies.

| Vital | Due check | Add amount, with integer division | Deadline write |
| --- | --- | --- | --- |
| HP | Tick at or beyond `player+0x5C0` at `0x45270D`–`0x452713` | `min(maximumHP / 100, 40)` at `0x452728`–`0x45276A` | Sampled tick plus 6,000 ms at `0x452773`–`0x45277B` |
| MP | Tick at or beyond `player+0x5C4` at `0x452787`–`0x45278D` | `min(maximumMP / 100, 20)` at `0x4527A2`–`0x4527E4` | Sampled tick plus 12,000 ms at `0x4527ED`–`0x4527F5` |

The updater clamps the result to the appropriate maximum. It writes S2C 69 with `bw {7, currentHP}` at `0x45903B` and `bw {8, currentMP}` at `0x45911B`. The HP path also calls the party property updater at `0x459048`. A below-maximum vital invokes the updater even if integer division yields zero. The neutral timer branch uses neither the entered state nor tile attributes as a condition. `CPlayer::GameStart` locks the player, inserts it on the surface at `0x458297`, and writes self at `0x458358`. The absolute timer and successful entry are independent operations. KO, rest, buff and other recovery paths require separate fixtures. [World entry](WORLD_ENTRY.md) · [Party HP notices](STAT_ALLOCATION.md#additional-base-selectors)

## Observed amount and persistence

The authored `SessionMaps/n_000_000.ksm` has a four-byte header with value 1 and a zeroed attribute grid of 256 by 256 dwords. Its SHA-256 is `75D45DCF2BD3304719F2F262FC6B39CA7D5BFFD17EE616E00A008CC65F342FD3`. The character at pixel `(96, 128)` occupies tile `(3, 4)`, whose attribute at byte offset `0x1010` is zero. This asset supplies the neutral surface for activation and combat. The weapon contributes attack speed only.

The loaded level is 50, with Health 1 and Wisdom 1, no passive skills and neutral modifiers. The HP base uses `52 * level / 3` at `0x40AE44`, plus `115 + 2 * Health² / 10` for class zero in the player revision at `0x451D20`. The MP base uses `8 * level + 140` at `0x40AE5D`, plus `Wisdom + 2 * Wisdom² / 13`. The getters at `0x43A200` and `0x43AF90` read the resulting maximums. This gives HP `866 + 115 + 0 = 981` and MP `540 + 1 + 0 = 541`, so the first due increments are 9 and 5. The notices carry 19 and 15. [Stat and passive model](STAT_ALLOCATION.md#additional-base-selectors) · [MP maximum evidence](CHARACTER_INVENTORY.md#ordinary-mp-refresh-item-use)

The recovery updates mutate the in-memory current vitals and send the client notices. The original trace's ordinary logout save is DB opcode 2 with HP 19 and MP 15 at zero-based frame offsets 25 and 27. The on-play check is at `0x450E7F`, the save call at `0x4511C9`, and the writer at `0x458788`. Loaded-only disconnect skips that ordinary save. The same per-player tick has a separate periodic full save after 600 tick visits at `0x45269A`–`0x4526A1`, before its recovery branches. [Character save behavior](CHARACTER_SAVE.md)

## Static verification and runtime coverage

The following half-open address ranges were read from both the confirmed Clean Repack PE and the active IDB and matched byte for byte.

| Behavior | Ranges |
| --- | --- |
| Registration, deadlines and timer dispatch | `0x457F1C–0x457F3D`, `0x45254F–0x452588`, `0x4502E4–0x450315`, `0x44FE9E–0x44FF1A` |
| Passive checks and entry prelude | `0x452620–0x4527FA`, `0x458270–0x45835D` |
| Vitals updater and maximums | `0x458F80–0x459123`, `0x43A200–0x43A232`, `0x43AF90–0x43AFC2`, `0x40AE20–0x40AE62`, `0x451D20–0x451D96`, `0x4D6A10–0x4D6A28` |
| Full save gate and writer | `0x450E70–0x450E90`, `0x4511BB–0x4511CE`, `0x4586A0–0x45878D` |

The two constructor stores are `89 81 C4 05 00 00` at `0x4502F0` and `89 8A C0 05 00 00` at `0x450302`. The deadline checks both use unsigned `jb` bytes `72 6C` at `0x452713` and `0x45278D`. The interval additions encode 6,000 as `05 70 17 00 00` at `0x452773` and 12,000 as `05 E0 2E 00 00` at `0x4527ED`.

The `-ReferenceOnly -VerifyLoadedVitals -CasePattern running-client-inactive-combat` run withheld entry until both notices arrived. The trace records `060045071300` and `060045080F00` before C2S 11, then the same 19 HP and 15 MP in the logout save. An extended `-VerifyRecoveryIntervals` run kept entry withheld through the next two HP updates and next MP update. The ordered notices were HP 19, MP 15, HP 28, HP 37 and MP 20. The logout save retained 37 HP and 20 MP.

The matching original and both standalone Win32 rebuilds passed the extended run. The second HP notice arrived 5,999 ms after the first pair on the original, 6,044 ms in Debug and 6,031 ms in Release. The third HP and second MP notices arrived after 12,000, 12,097 and 12,075 ms respectively. These observations verify the supported neutral loaded-only lane and persisted recovery through an ordinary entered logout.

The rebuild seeds both deadlines when character selection requests a new profile and services registered loaded characters through its one-second wait-loop callback. Due values rearm from the sampled DWORD clock even at maximum. HP uses the existing party health writer and MP stays private. KO, rest, modifiers, periodic full saves and inter-player service order require further coverage.

Both Win32 native suites verified the exact deadline boundaries, party HP routing, full-vital silence, clamping to maximum and the ordinary DB2 save bytes. A loaded-only disconnect emitted no ordinary property save. Both suites also passed progression, weapon, storage and saved-position regressions with rebuilt Release AuthSvrT and DataSvrT on a disposable catalog. These SQL regression sessions verified their own authored effects and restoration. Direct SQL readback of the recovery-specific character remains separate coverage.
