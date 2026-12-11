# Quest client interaction and ordered script execution

Entered clients now execute authored quest starts, item requirements and consumption, progress, General rewards and completion through C2S51 and kind-three C2S22 replies. DB13/14 persist the owned progress and clear tuple, and the ordinary selection loader reloads it. The implementation supports the condition/action families listed below; broader script families remain explicitly owned. [Captured bytes, instructions, and 59 decompilations](../reverse/quest-interaction-evidence.json)

The read-only active IDB names the user-confirmed Clean Repack `MainServer - 3.exe`, image base `0x400000`, entry `0x4A1A83`. Its disk SHA-256 was rechecked as `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Independent parsing of the disk PE's section table compared 21 IDB ranges, 15,754 distinct bytes, with the disk image; every byte matched. The JSON records section mappings, file offsets, both hashes, original IDB bytes, and instruction excerpts. No executable, IDB, or original configuration was modified or copied into Git.

## Reachable entry and ownership

Decoded C2S **51** at `0x453685–0x45370C` requires `(playerState & 9) == 8`, reads one little-endian DWORD, and calls `0x47CB40(key, player)`. The key is `(questId << 16) | choiceId`. There is no NPC lookup, range check, preceding page requirement, or `player+0x44C` trade-state check in this dispatch/entry path. A separate special case intercepts key `0x17710003` while player state flag `0x100` is present and sends S2C95 `b {9}` instead of proceeding (`0x4536B4–0x4536EF`).

The ordinary C2S22 NPC interaction remains another real entry: kind-three Reply `0x449680` passes actor DWORD `+0x1CC` to the same `0x47CB40`. Generation `(quest questId choiceId)` packs its two numbers into placement `+0x30` at `0x44820C–0x448243`; `0x449490` copies that into actor `+0x1CC` at `0x4494BB`. Its CanReply `0x448D90` admits Chebyshev distance at most 64, without a positive-HTML requirement. A kind-zero page actor does not execute this script simply by sending its HTML.

`0x47CAC0` looks up the packed key under the global quest-registry lock (`0x4E2118`), retains a found object, and returns null for an absent key. `0x47CB40` quietly rejects an absent key or an object with nonzero `quest+0x28` (`linked`). It releases its lookup reference after the call/gate. The nested link action is different: `0x47AD80` calls the linked object's `0x47CEC0` directly, so authored internal links can enter `(linked 1)` objects. Do not apply the direct-entry linked gate to nested links. Link targets can be referenced before their definition: the action parser looks up or creates a placeholder object and stores the object pointer (`0x47BD1E–0x47BDBD`). Full cyclic-link and shutdown-reference behavior remains untested; do not invent a wire-visible recursion or link failure response.

Ownership for implementation is: configuration owns authored immutable quest/case/condition/action records and the keyed registry; ClientSession owns entered-state dispatch, the loaded player's quest tuple map and inventory/property transitions; protocol owns fixed-width codecs; the existing Data peer owns writes; ClientListener retains socket I/O. Loaded quest map values are `(flag, clear)`, distinct from a client choice ID. A quest choice executes a script; only explicit `save`/`clear` actions mutate progress.

## Grammar, order, and defaults

Startup opens **`Config\\Quest.txt`**, not `InitQuest.txt`, at `0x44C257`. `quest` is registered in the ordinary object parser at `0x4AE551`. Parser `0x47CB80` recognizes `(index questId choiceId)`, `(linked integer)`, and ordered `(case ...)` children. A case `0x47CD70` accepts `if` and `then` blocks; globally registered `else` and `reward` tokens are not accepted case alternatives. Conditions are appended by `0x47B330`, actions by `0x47BBE0`, and cases by `0x47CD70/0x47D000`. Typed values are parsed as full integers; misleading decompiler `char` prototypes do not reduce IDs to bytes.

The parser's finish method `0x47CE60` registers its current packed key/object pointer and resets its temporary key and pointer to zero. A later definition of a known key reuses the found object rather than constructing a new one (`0x47CD11`); duplicate-definition ordering/error behavior remains an acceptance case. Existing loaded progress duplicates still follow the first-owned-row semantics recorded in QUEST_SNAPSHOT.

`0x47CEC0` visits cases in authored order and executes **the first passing case only**. `0x47C880` evaluates a case's conditions in order as short-circuit AND. An absent/empty `if` succeeds. `0x47C910` invokes every action in order and ignores each action's return value. An absent/empty `then` is therefore a successful quiet default that prevents later cases. If no case passes, the server logs `CQuest::Proceed() No Meet Condition. (Quest:%x, PID:%d)` at `0x47CF4A`; it sends no generic client failure packet. Actions are not a transaction: an item failure does not stop a subsequent save/clear or HTML action, and earlier actions are not rolled back.

The authorized original `Quest.txt` was read only: 79,541 bytes, SHA-256 `D8C7CE48CE0D4E75211D4BCA702F673A33E09C6BA7AEF65CCEAC3107D5E21E1C`, 487 quest records and 1,063 cases. Its eight used condition tags and fourteen used action tags are counted in the capture. These counts describe the external file, not supported rebuild coverage. The authored fixture below is independent content.

## Recovered condition classes

`b/w/d` below mean unsigned 8/16/32-bit wire fields; script integers and in-memory fields are wider until serialization.

| Script condition | Runtime function | Static predicate |
| --- | --- | --- |
| `(class n)` | `0x47AAB0` | player DWORD `+0x1CC == n` |
| `(level n)` | `0x47AAE0` | signed player level DWORD `+0x3C >= n` |
| `(specialty class bit)` | `0x47AB00` | class equals packed high word and specialty DWORD `+0x1D0` intersects the packed low-word mask `1 << bit` |
| `(contribute n)` | `0x47AB60` | signed player DWORD `+0x1D4 >= n` |
| `(item (index quantity) ...)` | `0x47AB90` | every row finds one owned stack with matching definition index and count at least quantity |
| `(party n)` | `0x47AC50` | Signed total registered membership (including self/distant members) `>= n`; [verified flow](QUEST_PARTY.md) |
| `(quest q flag)` | `0x47AC80` → `0x4600D0` | stored flag equals requested low word; an absent row has flag zero |
| `(clear q)` | `0x47ACA0` → `0x460180` | stored clear integer is nonzero; absent row returns zero |
| `(notclear q)` | `0x47ACC0` | stored clear integer is zero |
| `(gstate bit enabled)` | `0x47ACF0` | player flag `1 << bit` is present for nonzero enabled, absent for zero |

Item conditions acquire the inventory lock at player `+0x3FC`. `0x45D1E0` scans the owned item map and returns the first matching definition with a sufficient **single-stack** count. It does not sum stacks and does not apply a merchant CanSell/CanRemove flag gate. The same lookup is used again for the later debit, so check and mutation are distinct lock intervals. Quest tests acquire the quest lock at player `+0x4C8`. Quest packing/unpacking uses arithmetic high-word shifts in the persistence helper; fixture IDs should stay below 32768 and flags below 256. High-ID, oversized flag, negative quantity, duplicate-condition, and concurrent inventory edge cases need their own original acceptance before generalizing them.

## Actions and exact mutation contracts

| Script action | Runtime function | Effect / remaining dependency |
| --- | --- | --- |
| `(html id)` | `0x47AD50` | S2C74 `d {id}`; no positive-ID guard in this action |
| `(link q choice)` | `0x47AD80` | synchronously executes linked target's ordered cases, then outer actions continue |
| `(specialty bit)` | `0x47ADA0` | ORs player specialty, S2C68 `bb {38,newSpecialtyLowByte}`, DB15 `db {PID,maskLowByte}`, then derived-property recalculation |
| `(exp amount)` | `0x47AE20` | player property virtual `+0x58`, selector25, mode1, signed-extended amount; signed64 totals, System100, promotion/save/reload verified in [quest EXP](QUEST_EXPERIENCE.md) |
| `(item (in index prefix quantity) (out index quantity) ...)` | `0x47AE50` | ordered reason16 construction/insertion or owned debit; detailed contract below |
| `(itemrand group)` | `0x47AF80` | `0x426390` factory then reason16 insertion; random selection remains open |
| `(contribute delta)` | `0x47B000` | property selector30/mode1; DB16 `dbw {PID,30,resultingValueLowWord}` |
| `(supoint delta)` | `0x47B050` | property selector24/mode1; DB16 `dbw {PID,24,resultingValueLowWord}` |
| `(save q flag)` | `0x47B0A0` | `0x45FF20(packed,clear=0)` |
| `(clear q flag)` | `0x47B0C0` | `0x45FF20(packed,clear=1)` |
| `(gstate bit enabled)` | `0x47B0E0` | virtual flag clear/set; bit5 set also chooses 300/600-second deadline and S2C67 byte44 |
| `(guide n)` | `0x47B1B0` | `0x460210` chooses a page from static guide rows using level and quest-row existence; its parsed argument is unused |
| `(redistribute n)` | `0x47B1D0` | calls `0x4802D0(player+0x270)`; parsed argument unused; reset behavior remains open |
| `(teleport map x y)` | `0x47B1F0` | normal helper `0x45CC90` with wrapping x+32/y+32; offers, retained ACK, KO request and durable neutral relocation verified in [quest teleport](QUEST_TELEPORT.md) |

The table establishes all original parser classes and immediate action calls. The rebuilt typed model implements conditions `class`, `level`, `specialty`, `contribute`, `item`, `quest`, `clear`, `notclear`, `party` and actions `html`, `link`, `item`, `save`, `clear`, `contribute`, `supoint`, `exp`, `teleport`, `gstate` and the packed `gstate` condition. The remaining action families are explicitly rejected with an unreconstructed-family error during startup, rather than being silently accepted as no-ops. Their complete callees and original/rebuilt acceptance remain open. The ordinary reward/consumption lane is positive plural General with zero reward prefix; special item constructors and nonplural removal are explicitly diagnosed and do not pretend to mutate an inventory.

`0x45FF20` extracts quest ID by arithmetic `packed >> 16` and flag as an unsigned low word, then locks the loaded player's quest map. For a missing row it inserts `(flag,clear)`, sends **S2C86 `wbb {questId,flag,clear}`**, then **DB13 `dwbb {PID,questId,flag,clear}`**. For an existing row, only a **strictly greater** flag updates both fields and sends S2C86 followed by **DB14** with the same layout (`0x45FF96–0x45FFF0`). Equal or lower flags log `CPlayer::SaveQuestFlag() Already saved quest flag. (pid:%d, quest:%d, flag:%d)` and send neither flag notice nor Data write. Clearing is not an independent setter: `(clear q 2)` after `(save q 2)` is suppressed. A later larger `save` can reset clear to zero. An insertion failure logs the separate `Failed to save quest flag` diagnostic; the original still follows with notice/DB13. No Data acknowledgment is awaited. The later opcode87 snapshot remains counted `wbb` rows through the existing selection flow.

For an `in` row, the parser initializes a four-DWORD row `(index,prefix,quantity,in=1)`; an `out` row has prefix0 and `in=0`. The action constructs `0x426110(index,prefix,quantity,version=-1)`, retains the result, inserts under the inventory lock via `0x45DDC0(player,16,item)`, retires a failed candidate and releases its local reference. Successful items with virtual `+0xC4` true increment the player's quest-item counter (`+0x450`); removal decrements it only when the whole object is erased. Ordinary General items do not require quest-item classification for this flow.

Reason **16** is explicitly exempt from the 60-item insertion limit at `0x45DE7D–0x45DEBB`. Plural insertion first attempts the existing General merge predicate. A new ordinary General reward creates S2C7 `dwbdd {IID,index,prefix,info,count}` and DB6 `dwbddbbdb {IID,index,0,info,count,0,version,PID,16}` (`0x426B40`); the General writer uses zero in its DB6 prefix slot even though its client serialization can retain the constructed prefix. The fixture uses prefix/version/info zero. A merge preserves the destination IID, emits S2C9 `ddb {IID,resultCount,16}` and DB8 `ddwdb {IID,PID,index,nominalDelta,16}`. Do not allocate a new IID for a merge.

For an `out` row, `0x45DA90(player,16,index,quantity)` re-finds a sufficient owned stack and invokes its quantity virtual with `-quantity`. A positive ordinary General remainder sends S2C9 then DB8 with negative nominal delta and reason16. Whole plural consumption sends S2C9 count0, DB3 `ddwdbddd {IID,PID,index,oldCount,16,versionLowByte<<8,0,0}`, and erases the owned entry. Missing/small stacks return zero and produce `CActionItem::Action() Can't remove Quest Item. (pid:%d, index:%d, num:%d)`; subsequent actions still execute. Negative/overflow counts, special prefixes, nonplural/equipment classes, factory failure and mid-script state changes remain outside the positive General acceptance lane.

## Data persistence and acceptance boundaries

Main independently confirms DB13/14 and all `dwbb` fields above. Existing sibling static evidence owns the receiving original Data functions `0x414600` and `0x414690`: [Data cases13/14](../../../DataSvrT/docs/behavior/OPCODES_11_17_STORAGE_QUEST_PROPERTY.md#cases-13-and-14---quest-flags). Original insert SQL is `INSERT INTO Quest VALUES ( %d, %d, %d, %d)` at `0x414646`; update SQL is `UPDATE Quest SET [Flag] = %d, [Clear] = %d WHERE [PID] = %d AND [Quest] = %d` at `0x4146D6`. Both submit `LOG_DB(7,16,PID,0,0,quest,flag,clear,0)` afterward. The sibling's explicit insert column list allows the Clean Repack trailing QuestTime/QuestRepeat/MonsterCount defaults. These are reused Data reverse notes and inspected sibling code, not a newly active Data IDB or original SQL runtime comparison. Existing sibling wrappers already call the quest audit route.

Item reason16 writes and quest writes are separate one-way messages; no transaction/correlation field groups the complete script. A complete sibling acceptance must verify item rows, Quest rows, exact item/quest SQL audits, unchanged foreign ownership, selection reload and restoration. An independent Data failure can leave runtime notices ahead of durable state. The initial capture above was read-only static recovery. The later implementation and persistence verification below have separate inputs and scope.

## Initial independent authored acceptance design

Use the existing disposable login/selection/world-entry fixture, country1, level1, PID4321, shared authored map and a foreign PID5432 sentinel. Start with no Quest15020 row and no reward definition60016 item; define plural ordinary General60015 as a requirement and60016 as a reward. Their names come from authored `Fixture.txt` strings. Obtain requirement items through the existing normal merchant or ground-pickup path, rather than mutating a private quest map. Keep all original asset/config files outside Git. Author only these quest records in the disposable `Config\\Quest.txt`:

```text
(quest (index 15020 1)
  (case (if (quest 15020 0) (notclear 15020) (level 1))
        (then (link 15020 4)))
  (case (then (html 74567))))
(quest (index 15020 4) (linked 1)
  (case (then (save 15020 1) (html 74566))))
(quest (index 15020 2)
  (case (if (quest 15020 1) (item (60015 2)))
        (then (item (out 60015 2)) (save 15020 2) (html 74568)))
  (case (then (html 74569))))
(quest (index 15020 3)
  (case (if (quest 15020 2) (notclear 15020))
        (then (item (in 60016 0 3)) (clear 15020 3) (html 74570)))
  (case (then (html 74571))))
```

1. Before entry, C2S51 produces no quest output. After entry, direct choice4 is quiet because linked1. Choice1 (`key 0x3AAC0001`) internally follows choice4: S2C86 `{15020,1,0}`, S2C74 page74566; Data has one DB13 `{4321,15020,1,0}`. A repeated choice1 gives only page74567. Optionally configure a kind-three nearby actor `(quest 15020 1)` and prove its C2S22 entry reaches this same first branch on a separate fresh profile.
2. Choice2 without a sufficient item gives only page74569. Acquire General60015 count3 through normal gameplay, then choice2: source S2C9 count1/reason16, S2C86 `{15020,2,0}`, S2C74 page74568; Data DB8 delta-2/reason16 before DB14 `{4321,15020,2,0}`. Repeat is page74569 only. Repeat with exactly count2 to prove S2C9 zero/DB3 and owned-entry removal. A pair of count1 nonmerging stacks must not satisfy the requirement merely because their sum is2.
3. Choice3 creates General60016 count3 with normal new IID: S2C7, S2C86 `{15020,3,1}`, then page74570; Data DB6 reason16 then DB14 `{4321,15020,3,1}`. Repeating it returns only page74571, with no second reward. A separate existing-reward stack tests the reason16 merge instead. At effective inventory count60, the new reward is still admitted because reason16 is exempt.
4. Retire normally, verify durable requirement remainder1, reward3, Quest flag3/clear1 and all audits. Reload the same PID: S2C87 contains `{15020,3,1}` before inventory, and choice1/2/3 take their defaults without rewards or writes. Confirm the foreign player's Quest/items remain unchanged, then restore all disposable rows. Run all four Main/ sibling Win32 configuration pairings, fencing SQL with the relevant worker queue rather than assuming unrelated socket timing.
5. Add independent controls for ordered AND/first-match cases, an unconditional empty default suppressing later actions, no-match diagnostic, direct/internal links, save equal/lower/increasing flags and clear-at-equal suppression. Include a deliberate invalid reward definition followed by save/page to prove actions continue after factory failure. Preserve exact per-stream order and normalized runtime/IID bindings. Verify original executable SHA-256 before each original differential. Do not claim original clock, concurrency or SQL-failure parity from native deterministic tests.

The implemented owners are `QuestDefinitions.h` for immutable typed records and full-width runtime tuples, `QuestConfig.cpp` for authored parsing, `QuestInteraction.cpp` for fixed-width wire coding, `ClientQuest.cpp` for session transitions and actions, and `DatabaseQuest.cpp` for the existing Data transport. `ClientInventoryMutations.cpp` extracts the verified merchant insertion/quantity operations and adds only the evidenced reason16 capacity exemption. Application startup supplies the registry through optional trailing parameters, preserving existing callers. NPC placements retain the packed quest key. The first counted persisted row seeds each runtime tuple, while the existing snapshot still preserves original counted duplicate rows before reporting and discarding duplicate runtime entries.

Quest monster-drop/kill counters are a separate open extension: none of the recovered condition parser's ten classes is a generic kill-count predicate. The authored item requirement provides a complete ordinary quest progression without pretending to recover quest-specific monster drops. Random rewards, guild contribution propagation, specialty recalculation, guide/reset internals, alternate item classes, linked cycles, full original authored-catalog execution and durable original Data comparison remain explicitly unverified.


## Rebuilt and persistence verification

Both complete Win32 solutions build with v145, C++14, MultiByte and the Windows subsystem; both main executables retain PDB/MAP outputs. The expanded native run enables every inherited exercise flag, the original authorized monster-catalog loader and `MAINSVRT_TEST_QUEST_INTERACTION`. Debug passed all 45 checks, followed by a focused pass of the new exact quest error-route assertions. Release passed all 46 checks including those assertions. Counts include wrapper diagnostics separately from native groups.

The native authored fixture is Q15020 with source definition60020 and reward60021, PID8117/UID9036 `QuestFixture` / `questacct`, level2/class0, stats60/1/1/1/5, HP149/MP157, x/y7168, Z7 for scripted entry and Z0 for live SQL. Generation206 is kind3 at7232/7232, exactly64 pixels diagonally away, with `(quest 15020 1)`. Fresh starts have no quest row, skills or wallet. Separate native sessions prove pre-entry rejection, linked-only direct silence and nested forward link entry, exact new/update flag frames, whole and partial requirement debits, merge rewards, reason16 admission of a61st item, and rejection of two separate one-count stacks. Ordered controls check empty defaults, a no-case error, a failed reward followed by save/page, failed item removal followed by page, and three equal/lower flag errors followed by later HTML and increasing clear actions. The wrapper checks exact PID/key/index/count/flag text and the error-file route. These deterministic cases prove rebuilt branches independently of the original process comparisons.

All four Main-harness/sibling configuration pairings passed the live quest fixture against stable Data979b344 and the corresponding Auth fixture. Source IID5440/index60020/count2 is consumed through reason16 DB3; one newly allocated index60021/count3 reward remains. Quest15020 is inserted as1/0, updated to2/0, then completed as3/1. Uninvolved PID8118/UID9037 `QuestOther` retains IID5441/index60020/count5 and Quest15020 flag1/clear0. The fixture drains both item IID queues and performs owner and foreign character-load readbacks in their PID queues. A second normal account login and selection then receives S2C87 `{15020,3,1}` before the count3 reward inventory; it retires while loaded-only, with no second property save, reward or flag write. It checks the single ordinary HP149/MP157 property save, every column in the inserted/deleted/unchanged inventory rows, all three Quest changes and the unchanged sentinel. SQL and retained text audit checks require exactly five nine-field tuples per run: three MainType7/LogType16 quest records, one MainType1 reason16 item deletion, and one MainType2 reason16 reward insertion. A second ordinary login/character selection receives S2C87 `{15020,3,1}` before the reward inventory, then retires loaded-only without a second property save or mutation. Auth checks include both matched account login/logout pairs; the entire disposable catalog returns to its pre-run baseline after restoration.

The live runner switch is `-VerifyQuestInteraction -VerifyDataSqlAudit`; it sets `MAINSVRT_TEST_SQL_QUEST_INTERACTION` internally. Native coverage uses `MAINSVRT_TEST_QUEST_INTERACTION=1` with `Invoke-ConfigTests.ps1`. The exact standalone process comparisons and archived traces are tracked separately below. No reference executable, original configuration, IDB, game assets or durable user database is committed or modified.

Remaining families, individually owned: other general-state dependent timer/effect producers beyond the implemented [gstate/FishTrap flow](QUEST_GENERAL_STATE.md); `specialty` action and derived recalculation; `exp` high-level cap, high-PU SQL durability and specialty/milestone boundaries; `itemrand` generation; guild contribution propagation after the implemented point actions; `guide` selection tables; `redistribute` reset internals; nonneutral teleport states and protocol-invalid acknowledgments; Money, quest-item, prefixed and equipment constructors/removals; signed/oversized counts and IDs; allocation/queue/Data failure differences; link cycles and concurrency; and execution of the full original 487-record catalog. Static recovery of an immediate call does not mark any of these delivered.


## Matching-original standalone processes

The final ordinary, controls, merge and capacity profiles each passed the authenticated original, Debug and Release normal application processes, twelve process runs. [Runtime fingerprints and normalization](../reverse/quest-interaction-runtime.json) and [archived exact contracts](../../tests/parity/traces/quest-interaction-ordinary.txt) retain inputs and compared bytes. These use the authored map/player128/128, kind-three generation206 at192/192, PID4321, source IID7/index60020 and reward60021; no original game configuration or asset is required. Ordinary starts with2 source units and proves whole consumption. Controls, merge and capacity start with3 and prove a1-unit remainder. Merge retains reward IID8 and changes5 to8. Capacity starts at60 rows, keeps60 after the partial debit and inserts the61st reward row. Controls produce three exact equal/lower flag errors and still run later HTML, the increasing clear4 write and its HTML.

Each process verifies NPC22 start through the linked node, direct-linked and pre-start guards, C2S51 progress/completion, ordered private client/Data notices, defaults/repeat suppression and the full ordinary logout property save. The matching-original executable hash is checked before each differential. Only bound runtime player/NPC IDs and validated load-calendar fields are normalized; complete inventory/property records, page/quest fields, item indices/IIDs/counts/reasons, Data13/14 writes and logout bytes remain compared. The controls' errors arise after client actions, so the bootstrap fixture's `RuntimeErrors` flag delays their log assertion until that stage rather than waiting for an error file during startup.

`-VerifyQuestInteraction -CasePattern '*quest-interaction*'` on `Compare-Bootstrap.ps1` runs these four contracts. The rebuilt native and SQL checks above own further controls and durable reload; this standalone comparison does not claim original Data SQL durability or full catalog coverage. [Verification commands and local proof log hashes](../reverse/quest-interaction-verification.json)

Contribution and skill-point actions now have independent original, native and sibling SQL acceptance: [point rewards](QUEST_POINT_REWARDS.md). Signed32 runtime totals remain distinct from wire/persisted words.
