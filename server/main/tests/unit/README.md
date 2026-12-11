# Configuration tests

Network tests run through the covered-path wrappers after the controlled notification check; unconverted observers remain held. The native and Data session wrappers now lease existing private executable paths through the shared [test process policy](../shared/README.md); every launch fails before execution if current policy coverage is missing. Use canonical `bin/Win32/Debug` or `Release` harness sources. Do not run test EXEs directly to bypass this guard. `Invoke-TestProcessPolicyTests.ps1` is an offline file/policy suite that launches no binaries or listeners and changes no firewall settings.

Set `MAINSVRT_TEST_QUEST_PARTY=1` for nine signed quest thresholds over normal solo/invited/refused/joined2/joined3/far-member/leave/dissolution/retirement states. Both leader and member call C2S51; exact ordered rosters, caller-only HTML, scenes and ordinary Data2 effects are checked. `MAINSVRT_TEST_QUEST_PARTY_ONLY=1` runs the focused binary in a disposable working directory. The fixture pauses the existing injected scheduler and uses authored System2; it introduces no production test hook or SQL mutation. See [recovered total-member semantics](../../docs/behavior/QUEST_PARTY.md).

Stationary scripted GroundItems and Money cases use the existing injected wait clock. Generation and one ordinary AI visit complete before any seeded attack assertion; callbacks stay paused while the socket request is processed. The positive kill, drop, ownership, capacity, SQL-packet and lifetime assertions remain exact. `MAINSVRT_TEST_GROUND_ITEMS_ONLY=1` runs the seven loot profiles without unrelated session cases. `Invoke-GroundClockTests.ps1 -Executable <harness> -Mode Controlled -Repetitions 32 -Parallelism 4` records concurrent process checks in separate temporary directories. The default modes additionally run separate before/after-seed AI controls: the latter must reproduce the historical exact miss, while the former must kill. These controls do not change the positive kill contract. [Causal evidence and scope](../../docs/behavior/GROUND_FIXTURE_CLOCK.md).

Set `MAINSVRT_TEST_PLAYER_AUTOSAVE=1` for normal Auth/Data loaded-only599/600 and repeat boundaries, elapsed-game-time independence, pre-recovery vital snapshots, KO marker-before-DB2 ordering, real monster promotion reset and retired-owner exclusion. `MAINSVRT_TEST_PLAYER_AUTOSAVE_ONLY=1` runs the binary directly in a disposable working directory for four focused socket fixtures. They accelerate the ordinary injected wait-loop clock with authored System2 keepalive suppression; they do not accelerate the game-vital clock. The model group also checks a real unconnected Data queue failure resets the counter. `Invoke-DataSessionTests.ps1 -VerifyPlayerAutosave -VerifyDataSqlAudit` uses UID9058/PID8139 and proves three exact DB2 saves11/11/12, connected same-PID readback before world entry, ordinary entered retirement, fresh selection counter reset, loaded-only retirement without another DB2, two Auth pairs and foreignHP77/MP88 preservation. The natural Original600-second observation is recorded separately in [autosave evidence](../../docs/behavior/PLAYER_AUTOSAVE.md).

Set `MAINSVRT_TEST_UPPER_SLASH=1` for actual class0 skill7 prerequisite/learn/upgrade, owner and observer combat, independent Thunder/UpperSlash clocks, shared normal-attack pacing, paid misses, raw rank0 and duplicate load, upgrade clock preservation, weighted target selection and split EXP. The physical-skill model group also checks inclusive bonus RNG order and boundaries. `Invoke-DataSessionTests.ps1 -VerifyUpperSlash -VerifyDataSqlAudit` uses UID9052/PID8133, verifies rank2/SU1 before any property save, then the exact MP290/EXP15/Rage54 kill, two saves and normal selection reload with complete owned/foreign metadata and baseline restoration. See [UpperSlash scope](../../docs/behavior/UPPER_SLASH.md).


Set `MAINSVRT_TEST_SHIELD_TWOHAND=1` for shield/sword2h normal entry, ordered silent conflicts and denials, both signed load winners, one-hand/body coexistence, exact appearance and incoming25/19/25 damage. `Invoke-DataSessionTests.ps1 -VerifyShieldTwoHand` verifies the reserved owned/foreign SQL fixture and normal Auth/Data reload with both Main configurations. Positive block-stat producers and equipment service paths remain outside this neutral delivery.


Set `MAINSVRT_TEST_ARMOR=1` for five-slot armor loading, wear/unwear, exact property and scene events, signed-IID corrections, defensive modifiers and incoming25/19/25 damage with HP80 persistence. Add `-VerifyArmor` to `Invoke-DataSessionTests.ps1` for owned SQL wear and equipped reload through Auth/Data. Armor service transfers, prefixes and special defense classes remain unsupported; shield/sword2h and learned blocking have their separate acceptance lanes below.


Set `MAINSVRT_TEST_ITEM_DROP=1` for whole/split General and Money drops, public cross-player pickup, retained IID/scene identity, version and prefix resolution, guards, capacity, placement and exact expiry/old-timer behavior. A separate supported country-two case verifies `pay=0` eligibility and version handling. Add `-VerifyItemDrop -VerifyDataSqlAudit` to `Invoke-DataSessionTests.ps1` with both Main harness paths, `-DataExecutable` and `-AuthFixtureExecutable` for owned/recipient/sentinel readback and twelve exact item effects. DataSvrT `979b344` or later supplies the original SQL audit route; all nine SQL audit columns and text audit suppression are checked independently from Auth's MainType8 rows. This combines with `-VerifyNpcMerchant` to check its SQL audit tuples too. See [drop acceptance and residual scope](../../docs/behavior/ITEM_DROP.md).

The NPC group also loads an entered knockout profile with inventory and a persisted marker. Valid requests for page, quote, buy and sell must remain quiet, preserve the wallet and retain the exact knockout save. `-VerifyAuthHandoff` schedules and verifies passive HP/MP recovery during the real Auth relay outage, then verifies reload and final Data values. It composes with `-VerifyHpRefresh -VerifyMpRefresh`; the runner checks owned and foreign vitals before restoring the disposable seed.

Set `MAINSVRT_TEST_NPC_MERCHANT=1` for authored NPC pages, distinct quote eligibility, General purchase/merge/sale, Money changes, counted-row guards, capacity, exact depletion/deletion and a sale-created wallet at capacity. The normal session and scripted Data sockets check exact bytes, including reason 7/8 and retained item version. Kind-three commerce uses its range-only predicate. Add `-VerifyNpcMerchant` to `Invoke-DataSessionTests.ps1` for UID9031/PID8112 through rebuilt Auth and Data: buy3/sell2 leaves one unit and wallet75. Both IID queues are fenced before owned and foreign readback, and SQL checks four exact item effects, one property save, unchanged foreign rows and the full catalog after restoring the seed. The runner uses `MAINSVRT_TEST_SQL_NPC_MERCHANT` internally. See [NPC scope and runtime comparisons](../../docs/behavior/NPC_INTERACTION.md).

Set `MAINSVRT_TEST_MONSTER_ACQUISITION=1` to verify ordinary roaming and unprovoked AI2 selection, chase and attack. The scripted sessions check ring and resident order, same-tile relocation, center-tile and protected exclusions, the failed-candidate decrement, moving stop, 20-second pause and complete saves. A separate sampled-protection case holds the player tick at deadline equality, checks the protected scene and quiet selector, then clears it through the actual timer and verifies later acquisition.

Add `-VerifyMonsterAcquisition` to `Invoke-DataSessionTests.ps1` for owned HP149-to124 save/readback through rebuilt Auth and Data, exact position and MP/EXP, one audited full save and an untouched second character. It uses `MAINSVRT_TEST_SQL_MONSTER_ACQUISITION` internally. Run it separately from other monster-flow switches because its shared RNG and timer steps require one seeded arena. The usual core storage, roster and save workflow still runs first. Source startup and movement have no test-only delay; the fixture holds its authored area's generation with its injected clock.

For the retained synthetic roster-creation diagnostic, `MAINSVRT_TEST_ROSTER_CREATION_ONLY=1` runs that single sequence in the test executable, printing exact expected and received frames on failure. Run the EXE directly from a disposable directory containing `Log`; the full `Invoke-ConfigTests.ps1` wrapper expects unrelated log checks. The Data session wrapper clears this focus flag for complete integration runs.

Set `MAINSVRT_TEST_MONSTER_MONEY=1` to add ordinary Money pickup sessions. They check a first count37 wallet at59 slots, a second pickup credited to74 at60 slots, an existing count100 wallet credited to137 despite differing Info/version, and refusal at60 without a wallet. The scripted peers verify exact DB6/DB8, notices, ownership, sight, duplicate silence, shared deadlines and currency-change counters. Add `-VerifyMonsterMoney` to `Invoke-DataSessionTests.ps1` for a separate real Auth/Data account, same-IID queue fence, wallet74/EXP12 reload, unchanged foreign wallet91, and exact insertion/update/save SQL audits. The runner checks Data audit suppression, restores the seed and compares the full catalog. It uses `MAINSVRT_TEST_SQL_MONSTER_MONEY` internally and composes with General loot, Thunder and mailbox switches.

Set `MAINSVRT_TEST_GROUND_ITEMS=1` to verify the ordinary kill, ground sight, and C2S32 pickup flow. It checks fresh General insertion, merging before the 60-slot limit, a wallet occupying a slot, ownership denial, wrong-tile and distance silence, duplicate suppression, and later-viewer sight. Loaded group records check inclusive and independent draws, authored order, noncumulative thresholds, and missing or forward references. Network cases check default counts, forced nonstackable counts, quiet unselected attempts, and an `INT_MAX` stack notice with the original positive DB8 delta. A separate scenario injects wait-loop and game ticks while retaining the production 60-second visits, 120-second owner release, and 180-second lifetime. These deadline checks exercise rebuilt code; the matching-original process cases finish before those deadlines.

Add `-VerifyGroundItems` to `Invoke-DataSessionTests.ps1` to use a separate owned account with two ordinary kills through rebuilt AuthSvrT and DataSvrT. It checks the inserted General row, the existing stack's increment from 5 to 7, EXP12, and both exact inventory reloads after draining their IID queues. SQL triggers require exactly one insertion, one quantity update, and one property save, and preserve another owner's rows. The runner checks the new-row Data audit and suppression of the small reason-12 merge audit, restores the fixture, and compares the entire catalog. The synthetic item table supplies zero defaults for the extension columns omitted by DB6; this is an explicit fixture schema contract. This live path uses `MAINSVRT_TEST_SQL_GROUND_ITEMS` internally and combines with `-VerifyThunder` and the existing progression and travel switches.

Set `MAINSVRT_TEST_THUNDER=1` to verify learned Thunder through the ordinary client dispatcher with exact full and early-repeat damage, MP costs, shared output and retirement. Add `-VerifyThunder` to `Invoke-DataSessionTests.ps1` for a separate owned account that casts through real AuthSvrT/DataSvrT, reads its saved MP46/EXP15 back, and audits the unchanged rank, weapon and neighboring owner. This live path uses `MAINSVRT_TEST_SQL_THUNDER` internally.

Set `MAINSVRT_TEST_MONSTER_RECOVERY=1` to verify the ordinary monster's independent recovery visit. The fixture covers exact and postponed deadlines, a miss that leaves the deadline unchanged, common and later-viewer HP, retained target ownership and experience attribution after clearing contributions.

Set `MAINSVRT_TEST_MONSTER_CHASE=1` to add clear, blocked and successful detour sessions. They check exact direct and diagonal intervals, changed occupancy during cached replay, sight transitions, target release and later melee/save effects through ordinary client packets.

Set `MAINSVRT_TEST_PLAYER_REVIVAL=1` to add ordinary manual and deadline revival sessions. The fixture checks the level-six vital and experience updates, marker removal, rejected and accepted travel acknowledgments, old and destination observers, and complete saves before and after acknowledgment. It uses authored registered cells at `(0,0)` and `(31,31)`.

The solution builds the console test executable for both Win32 configurations. Run each from an isolated working directory with:

```powershell
./tests/unit/Invoke-ConfigTests.ps1 ./bin/Win32/Debug/MainSvrT.ConfigTests.exe
./tests/unit/Invoke-ConfigTests.ps1 ./bin/Win32/Release/MainSvrT.ConfigTests.exe
```

The tests cover quoted values, case-insensitive first-key lookup, integer base detection, invalid assignments, defaults, flag conversion, the PE timestamp, and language parsing and cleanup. The same executable checks IOCP callback delivery, dispatch counts, worker join, reopening the port, wait registration, earlier timer wakeup, and cancellation ownership.

`MAINSVRT_TEST_COMPLETION_TIMER_ONLY=1` selects the borrowed/owned completion and timer lifetime checks. Owned completions have a generic fence covering queued callbacks, active callbacks and retained-payload release; it does not drain raw associated socket I/O. Injected-clock session barriers use that fence after wait-loop expiry, because normal recovery now executes on a completion worker. Pending/queued/active cancellation, failed posting, zero-worker Close and delayed relative rearm are exercised without changing production clocks or shortening the recovery interval.

The stack diagnostics fixture writes a report and minidump in a disposable archive directory, checks both worker headings and the executable module row, and then dispatches work to both workers again.

The client output fixture queues bounded local notices while one entered client pauses reads. Its next ordinary packet causes one logout and property save, releases the placement and admission, and allows the subsequent client session to proceed.

Keepalive clock tests check the offset boundaries and wrapping ticks. Set `MAINSVRT_TEST_KEEPALIVE_CLOCK=1` before invoking the wrapper to add the loopback retirement trace. It waits for a real calendar probe, checks the client close notice and both peer frames, then closes the client transport. The optional trace can take up to 32 seconds to receive the probe.

Friend roster tests check the entry request, owner and feature gates, DB row order, ID-sorted presence, and duplicate retirement. The fixture loads a second character without entering and verifies that its presence changes from online to offline when that connection ends.

The client session fixture runs the production listener and peer handlers on loopback with synthetic Auth and DB replies. It exercises a rejected login followed by a successful retry, character roster delivery, selection, logout, and Auth disconnect during a pending login.

The roster codec checks the exact active and deleted frames, the optional billing frame's masked auth type, and rejection when the output buffer is too short. Roster silence checks allow three-byte keepalive probes and fail on any application reply or database traffic.

The fixture verifies that the client can retry selection after either character load rejection or a truncated inventory row. It loads a generated map and two synthetic General item definitions through the production startup parser. It checks signed inventory order, first-row retention for duplicate IIDs, omission of unknown and country-excluded definitions, loaded-session coordinates, and initial map state. It logs out and activates the same character again to check that logout releases the active character.

The first load checks that an empty skill list sends no client snapshot. The next load checks that the snapshot preserves the raw DB pairs before inventory and also arrives before a missing-surface rejection.

Each accepted load leaves the world population at zero. The separate client entry request receives its own acknowledgment and adds one placement. The fixture verifies that logout removes that placement before repeating the flow with the same character.

The disconnect fixture checks the full entered-character property save, including the Z supplied on entry. A loaded-only disconnect leaves the synthetic DB stream clear of a save.

The forced-shutdown fixture keeps an entered character connected through listener stop. It verifies that admission and placement are released, then reads one Auth logout and one complete DB save before their peer close frames. A second listener stop must leave both streams clear of duplicate retirement packets.

The active-account fixture checks the registration frame followed by the exact Auth relogin frame on a repeated greeting. Set `MAINSVRT_TEST_AUTH_HANDOFF=1` for the extra transport-loss test. It drops only the synthetic Auth connection, verifies the same entered client remains responsive, waits for the retry, and checks registration, relogin and eventual logout on the replacement connection.

The restart case checks both permission probes, save before roster refresh, release of the current placement, and re-entry on the same authenticated connection. It also confirms that a saved-destination reply from the first activation can be ignored during the second lookup.

A separate roster account exercises deletion and restore. Synthetic peers verify the guild-denial message, mentoring event, local rejection of an active character restore, and deferral until the refreshed deleted roster arrives. Both the synthetic and live paths check restore success before the close hint and Auth logout only after the client closes.

The bulletin fixture checks startup request bytes, empty and disabled readback, entered-only access, retained cache state on an empty batch, duplicates, and the exact padding of three fixed-width fields per row. The disposable DataSvrT run verifies client readback after both entries and includes the bulletin rows in the SQL snapshot.

World entry also starts a saved-destination lookup for the selected character. The fixture sends two DB records and verifies that the client receives their names in DB order, with their coordinates kept server-side.

During restart and re-entry the synthetic fixture checks the entered-only edit gate, invalid and duplicate names, and exact DB frames for renaming and removing owned destinations. An exit-permission reply and the final property save verify edit responses remain quiet on both streams.

The mailbox fixture checks the entry lookup and explicit refresh for an entered character, the disabled gate and missing owner, and the exact client summary bytes. A malformed or empty list is quiet. A list containing an out-of-range attachment closes the logical session and produces one Auth logout and DB save. The separate codec test checks the signed boundary and insufficient output space.

The mailbox body fixture verifies that Main reads only cached mail IDs and returns the complete stored body, including embedded NUL and non-ASCII bytes. It also verifies that a denial leaves the ID available and a missing-message reply evicts it.

The fixture excludes prelogin clients from broadcast notices using the first Auth reply as a packet-order check. Loaded and entered characters receive notices. Entered characters also receive minute and second countdowns followed by the final shutdown message.

## Live DataSvrT fixture

Use PowerShell 7.4 or newer on a host with local SQLEXPRESS, `sqlcmd`, and 32-bit ODBC Driver 17 for SQL Server.

```powershell
./tests/unit/Invoke-DataSessionTests.ps1 -DataExecutable ../data/bin/Win32/Release/DBSvrT.exe -DebugExecutable ./bin/Win32/Debug/MainSvrT.ConfigTests.exe -ReleaseExecutable ./bin/Win32/Release/MainSvrT.ConfigTests.exe
```

The script creates a disposable catalog and 32-bit user DSN, starts rebuilt DataSvrT in a scratch directory, and runs both Win32 component harnesses. Each checks the real DB startup gates, roster, character load with a persisted skill, inventory item, and separate account storage row, world entry, saved destinations, same-connection restart, and logout with synthetic Auth replies and a generated map. The harness reads back the exact owned storage row after the logout save. The script checks two property updates and the separate roster character's deletion and restoration for each build. It verifies the final catalog against the seed, removes the catalog and DSN, and retains the scratch logs at the printed path.

`-VerifyCharacterCreate` runs the normal create request from a separate authenticated roster session. It checks reserved-name and duplicate-name failure replies, verifies the refreshed roster, and audits the created player's owner, appearance, stats and seed rows before removing the new rows and comparing the full catalog.

The live entered session moves before its final logout. The runner verifies the original restart save and the moved logout save, reads back the moved coordinates, and restores the disposable `Player` row. The two-client component fixture also verifies movement frames, viewport transitions, the correction packet and its exact log.

`-VerifySavedPositionTravel` uses a seeded map alias and owned ticket for the final movement. It checks the offer, map-state packet, accepted scene, one ticket debit and acknowledged map and coordinates in the owned save. The runner audits both owners' destination rows and restores the fixture ticket and player position.

Add `-VerifyHpRefresh` to use a generated two-unit General item with an HP refresh specialty. The client checks the exact HP and quantity notices through the maximum-HP clamp. The SQL fixture verifies the decrement, last-unit deletion and saved HP before restoring its rows.

Add `-VerifyMpRefresh` to exercise the corresponding MP specialty. The fixture checks MP 10, 110 and 149, exact consumption, and the saved MP. It works both independently and with `-VerifyHpRefresh`.

The entered client requests storage before and after restart. The runner checks the exact owned list for requests with and without a body. The scripted session also checks a request sent before world entry. The focused encoder tests cover signed IID order and the empty list packet. After the second entry, the fixture uses the announced actor ID to withdraw the owned nonstackable item and deposit a separate owned General item. It checks the item and currency notices, immediate storage row, persisted row and wallet, and exact Data deposit and fee logs. The runner restores the three SQL rows before the full catalog comparison. The scripted session also covers insufficient funds, a funded repeat and exact wallet depletion.

Add `-VerifyPartialStorage` to use a dedicated account and test both split directions and both merges. The fixture checks exact source and destination notices, immediate storage rows, reloaded inventory, generated IIDs, per-row fees and Data audit order. It compares owner, flags, quantity and version in disposable SQL before restoring all fixture rows.

The scripted Win32 suite enters an unarmed character and compares the client and database frames for all five base property allocations, the cap and insufficient-point denials, the entered-session gate, and the logout save. It checks low signed magic values on the wire and the favored and regular cost tables.

Add `-VerifyStatAllocation` to repeat all five allocations through rebuilt DataSvrT. The fixture checks the rank-two Reinforce Vitality notice before the skill snapshot, the higher maximum HP after allocation, and a same-character reload. The SQL runner checks the point and stat write order separately from the complete logout save, the unchanged passive skill and sentinel character, and the matching Data audits. It restores the disposable stat rows after each harness.

Add `-VerifySkillProgression` to exercise a level-two class-zero character with starter skill 1 at rank 1. The client upgrades it, spends a second point to learn skill 3 after satisfying its prerequisite, and reloads both ranks with one point left. The runner checks the exact skill and point SQL updates independently of logout, the unchanged sentinel, restored fixture rows, and both ordered Data audit pairs. The scripted native test also covers the silent gates.

Add `-VerifyVitalityProgression` to learn and upgrade a passive skill without spending points. The native test checks the maximum-HP update before each skill result and on reload. The runner audits both rank writes, both unchanged point writes, a separate logout save, the untouched neighboring character and restore of the seed. The scripted tests verify the paid upgrade and quiet eligibility gates.

Add `-VerifyGenericSkillProgression` to exercise a free class-one learn and upgrade and a paid class-two upgrade. The runner checks the exact point and skill notices, skill and point writes independently of logout, same-PID reloads, the untouched neighboring character and Data audit order. The scripted suite also checks class-zero rank and specialty effects, separately gated learning and upgrades, and the level-64 and level-65 cases.

Set `MAINSVRT_TEST_MONSTER_GENERATION=1` before running `Invoke-ConfigTests.ps1` to add the scripted monster session. It checks exact timer and sight packets for generated inactive and ordinary monsters, stable IDs on re-entry, invalid area conditions, and silence once the area is full. Both component suites also run the generator clock, range and retry checks by default.

Set `MAINSVRT_TEST_MONSTER_ASSET_ROOT` to the supplied Clean Repack Server Files directory to exercise both original monster files and the Korean language table in a disposable generated object directory. This checks loader acceptance, the area count and the known missing definition references.

Set `MAINSVRT_TEST_WEAPON_LOAD=1` to check a persisted one-hand sword through normal login, load and world entry. The scripted fixture compares the attack-speed notice, extended inventory row, self appearance and logout save.

Add `-VerifyWeaponLoad` to `Invoke-DataSessionTests.ps1` to exercise persisted duplicate wear with rebuilt DataSvrT. Both sword rows load, one grants the attack-speed notice, and the later row clears its wear bit. A reload and disposable SQL audit confirm exactly one correction, preserved item fields and ownership, and restoration of the seed.

Set `MAINSVRT_TEST_SCRIPTED_MANUAL_EQUIPMENT=1` for entered equip and unequip. The native fixture checks the seven ordered property updates, nearby observers, Data writes, eligibility and quiet gates, and later scene appearance. Add `-VerifyManualEquipment` to the Data session runner for a four-transition sword exchange, same-character readback and exact per-update SQL field preservation.

Set `MAINSVRT_TEST_SCRIPTED_MONSTER_EXPERIENCE=1` for an ordinary monster kill and level promotion. The authored level-two player receives 30 experience, reaches level three with 6 remaining, and saves full vitals and five property points plus one skill point. A second scenario checks configured dodge, Dexterity, defense, absorption and a private Rage notice before the attack result. Add `-VerifyMonsterExperience` to the Data session runner to verify the promotion save, separate logout save, related MLM level update, exact Data audits and restored fixture rows.

Set `MAINSVRT_TEST_MONSTER_RETALIATION=1` for ordinary monster target ownership, the 900 ms attack deadline, party HP routing, target retirement and a fresh session's acquisition. The same flag checks player KO, movement correction, recovery suppression, exact retirement writes and marker reload. Its supplied clock controls action deadlines while normal timer callbacks service the actors.

Set `MAINSVRT_TEST_MONSTER_COMBAT=1` to run the two-client normal attack against a generated inactive monster. The test compares the miss, hit, death and retired-ID behavior, both clients' frame order, the later scene, and the absence of replenishment or combat writes. The component suite always runs the damage and timing unit cases.

Set `MAINSVRT_TEST_ORDINARY_MONSTER_COMBAT=1` to exercise ordinary race-one death with a reward-free generated creature. The fixture checks the private kill notice, both clients' ordered death and result packets, stale-ID silence, and a full-HP replacement on the original area deadline.

Set `MAINSVRT_TEST_VITAL_RECOVERY=1` to verify loaded-only HP and MP recovery, the exact six-second and twelve-second clock boundaries, party HP routing, unchanged full vitals, near-maximum clamping and the recovered values on logout. The native fixture advances its supplied clock and waits for normal timer callbacks.

Character selection and restart return the exact owned quest flags after skills and before inventory. The full catalog check includes both the character's quest row and a different character's sentinel. The scripted load also covers duplicate error logging, empty snapshots, and a retry after a truncated quest row.

Add `-AuthFixtureExecutable ../auth/bin/Win32/Release/AuthSvrT.ConfigTests.exe` to use the rebuilt AuthSvrT game listener with disposable SQL. The two fixture accounts run through real rejection, admission, restart, roster operations and logout. The runner checks the Auth login and logout rows by account and client endpoint as well as the existing DataSvrT audits. The fixture uses an isolated listener and leaves the running Auth service untouched.

With the Auth fixture selected, add `-VerifyAuthHandoff` to drop and re-establish the Auth transport through the loopback relay. It verifies registration and exact relogin bytes, continued use of the same entered client, and Auth's account count before and after the final logout.

Add `-VerifyAuthKick` to log a second disposable client in with the same account. The harness checks the original client's close hint, the challenger's rejection, placement release, and the reason-3 Auth logout and DB save. This option works with `-VerifyAuthHandoff`.

Add `-VerifySavedDestinationEdits` to rename and remove owned destination rows after the second entry. The runner checks that rename preserves coordinates and that another character's same-name rows stay intact. It restores the fixture rows before the full catalog check. This option works with either Auth setup and combines with the Auth switches.

Add `-VerifySavedDestinationCreate` to exercise the Main DB peer's create request after the second entry. The client receives an exact success notice and a failure notice for a duplicate with different coordinates. The audit verifies the first coordinates, a same-name row for another character, and any requested edits before restoring the fixture.

Add `-VerifyMailboxList` to enable mailbox requests and verify the stored summary on each entry and refresh. The seed also contains another recipient's mail and a row with excluded status. The final catalog comparison includes all mail rows.

Add `-VerifyMailboxBody` to enable list verification and read a persisted no-attachment message twice. The runner checks the complete body, read status, one-hour expiration, and preservation of the other seeded messages.

Add `-VerifyMailboxAttachment` to open a separate owned message twice and compare its binary body and 22 item metadata bytes. The runner audits one read-state update with one-hour expiration, then checks the complete item and mail records against the disposable baseline. This option can run with `-VerifyMailboxBody` and `-VerifyMailboxDelete`.

Add `-VerifyMailboxReturn` to return an owned payable attachment. The fixture checks the immediate client notice and cache eviction, waits for the complete sender and recipient swap in SQL, and verifies payment, expiry, and attachment ownership. Combine it with `-VerifyMailboxAttachment` to open the same attachment before returning it.

Add `-VerifyMailboxClaim` to claim a separate detached General item. The client fixture compares the inventory and mail packets, repeats the claim, and reloads the persisted inventory. The SQL fixture checks the full item and mail rows, the single owner transition, the one-day expiry, and both DataSvrT audit records.

Add `-VerifyPayableMailboxClaim` to claim two seeded priced attachments. The first claim leaves a wallet balance and the second uses that exact balance. The harness checks the item, wallet and mail notices and reads back both items. The SQL audit checks both converted messages, both seller proceeds records, and the detached wallet's preserved quantity.

Add `-VerifyMailboxSend` to send an ordinary mail after the storage workflow. The client checks the exact wallet and result notices, then reloads the persisted wallet. The SQL fixture verifies the staged-to-published status, exact body and recipient, one five-unit payment, the 30-day expiry, both audit records and the unmodified sentinel rows.

Add `-VerifyMailboxAttachmentSend` to send an owned nonstacking item after storage. A second client reads and claims the generated mail. The harness checks the exact item and postage notices, preview metadata and repeated-claim suppression. The disposable catalog audit checks status and expiry changes, the 100-unit debit, the same IID moving through owner zero to the recipient, and the original audit order. The switch combines with `-VerifyMailboxSend`.

Add `-VerifyPricedMailboxSale` to send a distinct whole attachment for 37 units and buy it from a second entered client. The fixture verifies the price in the summary and SQL, the one-hour initial expiry, the exact preview and purchase notices, both wallets, the final item owner, and the seller proceeds row and audits. It can run alongside the ordinary and unpaid mail switches.

Add `-VerifyProceedsRedemption` for a seller with an initially empty wallet. The seller claims a generated proceeds row to create a wallet, then merges detached proceeds into it. The fixture checks exact notices, duplicate suppression, the persisted wallet and source deletion, converted mail rows, and the five ordered DataSvrT audits.

Add `-VerifyMailboxStackAttachments` to send a four-unit whole stack and split two units from a five-unit stack. A second entered client claims both. The fixture checks the whole IID, the body-only split preview, the newly allocated IID, both inventories, and eight ordered send and claim audits.

Add `-VerifyMailboxDelete` to enable list verification and delete one cached, owned message. The runner audits exactly one SQL deletion and restores the fixture row before checking the full catalog. When combined with `-VerifyMailboxBody`, the deleted row audit also verifies the prior read.

Add `-VerifyFriendRoster` to load the two seeded friends and query presence with rebuilt DataSvrT. The fixture verifies only the selected owner's rows and checks that the entire friend table matches the SQL seed afterward.

Add `-VerifyFriendRemoval` to include roster verification and delete one known friend after reentry. The SQL audit checks that the other owner's row with that same friend ID remains intact, then restores the fixture row before the full catalog comparison.

Add `-VerifyFriendAddition` to include roster verification and resolve and add one offline fixture friend. It composes with `-VerifyFriendRemoval`. The SQL audit verifies both selected changes, restores the fixture rows, and compares the full catalog.

Add `-VerifyShortcutPreferences` to read and update the seeded owner's shortcut bytes in Debug and read a miss and insert in Release. The audit checks all 40 bytes and the other owner's unchanged row before restoring the fixture.


Set `MAINSVRT_TEST_QUEST_INTERACTION=1` to exercise authored quest start, NPC and C2S51 entry, ordered conditions/actions, linked-only gating, positive General requirements, reason16 consumption/rewards, monotonic progress/clear, merge/capacity and failure continuation. The wrapper checks exact error diagnostics. Add `-VerifyQuestInteraction -VerifyDataSqlAudit` to `Invoke-DataSessionTests.ps1` for the independent QuestFixture account: source consumption, new reward, all three flag writes, owned/foreign reload and queue fences, exact SQL/text audits, Auth pairs and complete baseline restoration. This runner uses `MAINSVRT_TEST_SQL_QUEST_INTERACTION` internally. See [quest coverage](../../docs/behavior/QUEST_INTERACTION.md).

`MAINSVRT_TEST_QUEST_POINT_REWARDS=1` exercises entered signed point rewards, full-value conditions, skill gates and saves. `Invoke-DataSessionTests.ps1 -VerifyQuestPointRewards -VerifyDataSqlAudit` verifies owned9/5 persistence, exact audits, normal selection reload and foreign ownership with disposable siblings.

Set `MAINSVRT_TEST_QUEST_EXPERIENCE=1` for normal C2S51 signed64 EXP, zero/negative recovery, System100/Event1/both, wrap, exact promotion/notices/saves and shared negative monster/revival cases. Add `-VerifyQuestExperience -VerifyDataSqlAudit` for UID9046/PID8127:30 EXP ->LV3/EXP6/HP167/MP165/PU5/SU1, two full saves, one MLM change, exact audits and normal selection reload. Equipment and MonsterExperience timed fixtures run in separate SQL groups. See [contract](../../docs/behavior/QUEST_EXPERIENCE.md).

The same EXP flag includes PU65535→65540 promotion and three otherwise eligible Strength allocations, including success while the visible pool word is0. Full signed32 points remain available; wire fields stay words. Both final SQL groups also pass `-VerifyStatAllocation` against all Main/Data/Auth configurations.

Set `MAINSVRT_TEST_LEARNED_BLOCKING=1` for class-qualified passive load/replacement, custom upgrades, block thresholds and random-draw ownership, plus normal monster retaliation. Add `-VerifyLearnedBlocking -VerifyDataSqlAudit` for owned rank2/SU2 precombat readback, shield wear, blocked/unblocked hits, two HP627 saves, Rage4/8 and ordinary Auth/Data selection reload. Use DataSvrT `2ef959c` or later with operation-local DB9/10 statements; a later full save must not hide a failed skill-point write. See [contract](../../docs/behavior/LEARNED_BLOCKING.md).

The combined equipment SQL acceptance adds `-VerifyQuestExperience -VerifyQuestPointRewards -VerifyQuestInteraction -VerifyArmor -VerifyShieldTwoHand -VerifyLearnedBlocking -VerifyNpcMerchant -VerifyItemDrop -VerifyStatAllocation -VerifyDataSqlAudit`. The authored blocking arena keeps only its spawn subtile open so earlier equipment timer visits cannot move the monster before its exact announcement is checked. Keep the real-time MonsterExperience group separate from this paused equipment arena.

Run `-VerifyQuestGeneralState -VerifyPlayerAutosave -VerifyDataSqlAudit` separately from the AI arena switches. Their authored FishTrap seed expects prototype237; other active AI consumes the same RNG and defines a different input. The runner rejects this unsupported combined fixture. Run the inherited combat/item/quest SQL group independently with its existing exact assertions.

The completion-timer group also tests canceled expiry after port destruction using test-only PAGE_NOACCESS storage. An event-controlled pending case and256 batches racing32 due expiries retain those protected pages until a later wait-loop barrier proves every closure returned. The production expiry submission and cancellation share the state gate; a pending canceled closure never dereferences the captured port pointer. No production hook or sleep is used.
Player trade: set `MAINSVRT_TEST_PLAYER_TRADE=1` for the three normal-entry trade groups (General/Money whole/partial/merge/order, pending/control/vector behavior, and capacity/stale quest mutation). `Invoke-DataSessionTests.ps1 -VerifyPlayerTrade -VerifyDataSqlAudit` verifies both authenticated participants, reason10 SQL chronology/audits, foreign metadata and ordinary selection reload. The new live option is trailing and preserves all inherited fixture flags.

Run `-VerifyPlayerTrade -VerifyDataSqlAudit` separately from `-VerifyArmor` and `-VerifyShieldTwoHand`. Trade defines Prefix7 for its foreign metadata sentinel; the armor fixture deliberately leaves that prefix undefined and expects its activation fallback to0. Combining those catalogs changes the armor test input. The runner rejects that combination before starting peers. Keep the ordinary legacy group and GeneralState/autosave group independent as described above.


`MAINSVRT_TEST_PLAYER_COMBAT=1` adds ordinary two-player nonlethal, role255, miss/block/clock and loaded-target cases plus minute role controls. `MAINSVRT_TEST_PLAYER_COMBAT_ONLY=1` selects those normal-session cases for focused diagnosis. The minute fixture uses numericSystem3/2 to retain the role service gate while controlling keepalives. The separate live SQL switch is `-VerifyPlayerCombat`; it verifies three saves, two attacker logins, one target login and independent before-save/readback/foreign state.

Neutral lethal player combat: `MAINSVRT_TEST_PLAYER_LETHAL=1` adds System0/System1 normal KO, active-trade cancellation,65+67 retirement/reload/revival and loadedLV6 marker checkpoint/EXP penalty cases. `MAINSVRT_TEST_PLAYER_LETHAL_ONLY=1` selects these sessions. `-VerifyPlayerLethal -VerifyDataSqlAudit` runs the separately authored60066 sword catalog, exact65/67/save chronology, three full saves, A1/B2 ordinary Auth pairs, before-save readbacks and actual revived coordinates. Do not combine it with `-VerifyPlayerCombat`, which deliberately supplies a different sword for the same identities.

Private shops: `MAINSVRT_TEST_PRIVATE_SHOP=1` enables three normal-entry groups for General/Money reason26, title/revision/state/trade/party controls, signed prices, listed-item wear denial and resting/skill11. `Invoke-DataSessionTests.ps1 -VerifyPrivateShop -VerifyDataSqlAudit` checks partial+whole sales, runtimeInfo4 versus durable/reloadedInfo0, eight exact audits, foreign metadata and both accounts selection reload. Keep this catalog separate from Trade, which deliberately defines Prefix7. No production delay/test branch is introduced.

The composed lethal fixture also covers actual stocked shops. Focused lethal mode runs open and closed-cache KO cases through normal C2S58/67, preserving exact close61/death61/result62 order and post-KO listing/title queries. `-VerifyPlayerLethal -VerifyPrivateShop -VerifyDataSqlAudit` verifies live owned General5492 stock remains unchanged through shop closure, KO save/reload and revival alongside the ordinary reason26 seller/buyer flows.

`MAINSVRT_TEST_MAGE_FIRE=1` adds four normal-entry mage sessions (full magic kill,20resistance, loaded timing replacement, MP rejection) and the always-on exact arithmetic/RNG model. `MAINSVRT_TEST_MAGE_FIRE_ONLY=1` runs the four sessions with a direct disposable native invocation; the full diagnostics wrapper expects its inherited whole suite. Connected `Invoke-DataSessionTests.ps1 -VerifyMageFire -VerifyDataSqlAudit` uses ownedUID9084/PID8165/fireacct and foreign9085/8166, distant arena28672/7168, pre-save skill fence, two full saves/reload, all metadata/audits and baseline checks.

Knight physical passive: the always-run native model group verifies real attack consumption alongside raw duplicate/rank0/rank255 and class separation. -VerifyKnightPhysicalPassive -VerifyDataSqlAudit runs its own SQL catalog, with before-save rank2/SU1, one property save, exact audits and loaded-only Auth reload. Optional MAINSVRT_TEST_PLAYER_TRADE_CONTROLS_ONLY and MAINSVRT_TEST_THUNDER_ONLY isolate their normal-entry native fixtures; MAINSVRT_TEST_SESSION_TRACE and MAINSVRT_TEST_TRADE_TRACE retain stage and decoded world-wire diagnostics.


`MAINSVRT_TEST_EQUIPMENT_TRANSFERS=1` adds four normal two-client sessions for Sword/Sword2h/Wand and Shield/five body slots: full reason10→26 trade/shop roundtrip, actual selection reload and all nine wear effects; worn/Info88/listed guard precedence; System2;60-slot rejection. The always-run `ItemExchangeTests` checks full class serialization and signed ownership. `MAINSVRT_TEST_EQUIPMENT_TRANSFERS_ONLY=1` selects those four sessions for a direct disposable invocation. Connected `-VerifyEquipmentTransfers -VerifyDataSqlAudit` uses9090..9092/8171..8173, verifies80 exact item updates/54 nine-field logs/three saves/A2+B1 Auth, foreign preservation and normal selection/equipment use. Keep its audit catalog separate from inherited General trade/shop log assertions, which describe different PIDs and rows.


Append `MAINSVRT_TEST_PARTY_EXPERIENCE=1` to the inherited native flags to run thirteen real-entry party EXP flows (normal pair, six gates, highest-leader retirement, three Event/System cases and two contribution cases), alongside the arithmetic/full-DWORD85 codec model. `MAINSVRT_TEST_PARTY_EXPERIENCE_ONLY=1` is a focused **direct binary** mode; the general log wrapper expects additional baseline cases and must not wrap ONLY mode. Final full composed suites pass82 checks in Debug and Release with equipment and Mage flags also enabled.

`Invoke-DataSessionTests.ps1 -VerifyPartyExperience -VerifyDataSqlAudit` uses UID9080/9081 (PID8161/8162), weapon5580, foreign9083/8164/5589, and callback sessions0x7fff0300/0301/0303. The positive pair requires27each→LV3/EXP3, HP167/MP165/PU5/SU1, four complete DB2 saves, six exact nine-field promotion audits, no party item mutation, two Auth pairs per account, connected readback and normal loaded-only selection reload without extra saves. Final joint pairings also exercise equipment/Mage/knight/nonlethal fixtures with all their own strict audits; source/root acceptance stays image-bound.

`MAINSVRT_TEST_ITEM_DESTRUCTION=1` adds two normal client worlds for all eleven supported pay0 classes, equipped11, active trade before worn denial, pending trade, protectedInfo136, cached shop stale47 and the noncached-Money wallet-reference quirk through normal selection reload. The always-on literal metadata model keeps allthree deletion audit DWORDs and the old single-word API stable. `MAINSVRT_TEST_ITEM_DESTRUCTION_ONLY=1` selects those two sessions for a direct disposable run. `-VerifyItemDestruction -VerifyDataSqlAudit` runs the independent prefix7 catalog on copied Data/Auth peers, checks21 full Old/New item records,13deletes/eightupdates/three saves/all17 nine-field logs/A2+B1 Auth, foreign preservation and normal reload. Do not combine its catalog with equipment, General trade/shop or Armor/Shield fallback fixtures; the runner rejects those incompatible authored inputs. SQL audit chronology is exact perIID/PID; global concurrent trigger order is separately retained before reset.
Ordinary archer bow: MAINSVRT_TEST_ARCHER_BOW enables two normal-entry no-ammo/manual/miss/kill/reload and far-known-target groups. Use -VerifyArcherBow -VerifyDataSqlAudit with copied Data/Auth fixture paths for the separate SQL arena; other combat/timer groups must run separately. The exact live marker is PASS live archer bow combat and selection reload. See docs/behavior/ARCHER_BOW.md for inputs and unresolved families.

Final Bow/Party/destruction composition: Run-JointBowNative.ps1 enables the inherited full flag set plus MAINSVRT_TEST_ARCHER_BOW and MAINSVRT_TEST_ITEM_DESTRUCTION;83 PASS checks per configuration. Party EXP+destruction SQL remains compatible, while Bow SQL stays in its separately seeded clock group. Exact per-IID/PID SQL chronology and raw global history are both retained.

Batch account storage: MAINSVRT_TEST_BATCH_STORAGE adds a normal-session group for allten supported equipment constructors, General and Money, literal class rows/owned-entry fees, real Sword wear, split/merge/depletion/capacity and positive quantity clamp. MAINSVRT_TEST_BATCH_STORAGE_ONLY selects it directly. Connected -VerifyBatchStorage -VerifyDataSqlAudit uses three owned accounts, five Auth pairs, four saves,49 complete item audit records and45 nine-field logs, with dynamic allocations and foreign readback. The separate catalog retains raw Money versions207/222; older Data coalescers reject the Original-matching zero-version Money writes. Final connected acceptance requires the evidenced compatibility fix, not weakened fixtures. See [contract](../../docs/behavior/BATCH_STORAGE.md).

`MAINSVRT_TEST_MAGE_PLAYER_FIRE=1` adds seven normal-entry neutral player Fire flows; `MAINSVRT_TEST_MAGE_PLAYER_FIRE_ONLY=1` runs them directly in isolation. `Invoke-DataSessionTests.ps1 -VerifyMagePlayerFire -VerifyDataSqlAudit` uses a separate authored catalog and verifies skill persistence before fullsave, KO/shop/revival with normal Auth selection reload, exact item/foreign fields, per-PID saves and all skill/point audits. Both configurations and both uniquely copied peer configurations are covered; see mage-player-fire-verification.json.
QuestParty normal-entry coverage includes nonleader/self/unknown kick controls, triple removal and rejoin. Live PartyExperience additionally kicks/dissolves/recreates its real group before the ordinary kill, then verifies unchanged promotion saves and selection reload against copied Auth/Data peers. These controls add to existing83 named catalog checks rather than inventing a new top-level PASS marker.


## Guild entry and gear-prefix SQL fixtures

Build the solution in both Win32 configurations before selecting the console harnesses. These independent catalogs use real canonical Data and the dedicated Auth game-listener fixture. Each invocation runs both Main test configurations. Run each mode separately, then repeat with Release Data/Auth peers for four pairings per mode:

```powershell
$guildGearSql = @{
    DataExecutable = '../data/bin/Win32/Debug/DBSvrT.exe'
    AuthFixtureExecutable = '../auth/bin/Win32/Debug/AuthSvrT.ConfigTests.exe'
    DebugExecutable = './bin/Win32/Debug/MainSvrT.ConfigTests.exe'
    ReleaseExecutable = './bin/Win32/Release/MainSvrT.ConfigTests.exe'
    VerifyDataSqlAudit = $true
}
./tests/unit/Invoke-DataSessionTests.ps1 @guildGearSql -VerifyGuildEntry
./tests/unit/Invoke-DataSessionTests.ps1 @guildGearSql -VerifyGearPrefixes
```

The guild fixture checks cold and cached load bodies, GID versus combat role, initial94 packets, queries, scenes, two exact saves, two Auth pairs and unchanged guild/member/foreign state. The gear fixture checks two sword cycles followed by two body cycles, exact Original property notices and sight recipients, eight complete item updates with per-IID order, two saves, three Auth pairs and real loaded-only selection reload. Full17 item and29 player columns are retained. Raw global SQL chronology is recorded; independent Data item queues do not establish cross-IID execution order.

The shared baseline first validates its three intentional storage/wallet mutations against all17 item fields and strictly resets them. New fixture assertions run after that phase and retain full-table/foreign checks; the guild zero-item-mutation trigger observes guild-owned rows while guild/member tables remain globally observed. All failure queries are captured before disposable catalogs are dropped. Use the existing guarded pool and immediate policy preflight; the wrapper creates no fresh executable launch paths and changes no firewall settings. SQL acceptance is separate from matching-Original process evidence and does not establish full Original SQL behavior.


## Generated quest and guild secession SQL

Use the same guarded `Invoke-DataSessionTests.ps1` source arguments above. Select `-VerifyGeneratedQuest -GeneratedQuestProfile weapon` (then `armor`, then `general`) with `-VerifyDataSqlAudit`, each as a separate catalog. Repeat with Debug and Release selected Data/Auth peers; both Main configurations run per invocation. The three profiles have12 accepted pairings. Generated catalog state is strictly asserted/reset before the unchanged global inventory validator, because it replaces a source item with a fresh dynamically bound reward. Loaded General prefix identity differs from generation; actual reload resolves registered0.

Select `-VerifyGuildSecession -VerifyDataSqlAudit` as another independent catalog. All four pairings pass with canonical Data local-statement codee06fd45, preserving the cooldown row and both GID effects, three saves and four Auth pairs. The failed old-peer trace remains part of the proof. Four-way SQL acceptance does not establish OriginalData failure/concurrency equivalence.

The 16-pairing console driver images differ from previous source-stage binaries and are separately hashed. Generated gear-loot SQL files are preparation only until explicitly integrated/built/run.
