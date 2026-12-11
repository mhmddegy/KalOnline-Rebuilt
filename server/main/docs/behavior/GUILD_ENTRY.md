# Guild entry and cache

## Evidence and implementation scope

The matching D7 Original establishes ordinary no-alliance character guild entry. Static ownership, member layout, packet writers, scene projection and read-only requests are recorded in [the upfront contract](../reverse/guild-entry-prerequisites/CONTRACT.md). [The Original cold/cached trace](../reverse/guild-entry-original-initial.json) exercises two complete sessions in one process. The separate [clock capture](../reverse/guild-cache-timer-prerequisites/CONTRACT.md) establishes the cache sweep producer and lifetime. [The combined runtime proof](../reverse/guild-gear-prefix-runtime-integration.json) now verifies the cold/cached fixture against both rebuilt configurations. Only checked actor/session/calendar fields are normalized; literal guild bytes, requests and outputs remain exact.

`GuildRegistry` owns decoded members and session IDs. `GuildPackets` owns variable trailer decoding and directional message modes, events and errors. `ClientGuild` owns association, output routing, queries and retirement. Saved guild ID, member rank and combat/general role are distinct fields.

## Normal entry

A cold selection sends Data1 with the requested guild ID and alliance-detail byte1 when its alliance is not known. An existing cached guild sends load ID0/detail0; lookup refreshes a nonzero idle deadline. The saved player GID remains in the fixed load body. The final DWORD after all variable collections is a snapshot load ID, not an always-zero footer. A nonzero ID introduces name, date, experience, message, six titles, five permissions, alliance ID, members and alliance count. Nonzero alliance/castle inputs remain explicit unsupported cases.

Skill and quest snapshots precede guild installation. Construction resolves Language912..917 before loaded titles overwrite those defaults. Association precedes inventory activation and map creation. It sends94/6 member information and94/8 totals, optional connect announcements and today's message. Members are sorted using signed PID ordering. Online level requires connectTell and a live association. The Original fixture has a rank1 member with PID==GID, guild level1, zero contribution and experience, and date123.

C2S46 mode7 reads permissions using PID==GID as the leader criterion; mode8 reads totals. An unassociated player receives94/0/1; a nonleader permission query receives94/0/22. Other nested operations are unresolved except ordinary secession, separately scoped below. A missing guild/member logs its recovered diagnostic, clears only the player's in-memory GID and permits normal entry. Data load result2 still follows character-load error7.

## Scene and ownership

Scene50 includes guild ID/date even when title/name are suppressed. Displayed names require rank<6 and guild level2..4, preserving the recovered level masks. Current level changes update the registry projection. Retirement removes the session linkage without owning a player reference cycle; the final departure starts a600000ms idle deadline.

The existing calendar callback invokes `Expire(sampledTick)` at each logical minute boundary before combat-role decay. It preserves initial local-time seconds, the initially-due logical tick, catch-up and the shared sampled DWORD. Expiry requires nonzero unsigned deadline<now. Equality retains the entry; an active entry clears its deadline; inactive entries are erased. It emits no packets. Controlled-clock tests cover the initial two-second callback, multiple minute crossings, equality, strict expiry and stop.

## Remaining audit

Both complete builds pass0warnings/errors and both focused native suites pass34 PASS lines; the cold/cached normal-entry contracts match Original in both configurations. [Build/native scope](../reverse/guild-gear-source-verification.json). Natural expiry after more than ten minutes, concurrent duplicate member association, pending-clock shutdown races, alliance/castle state, other mutable guild commands, richer member/broadcast profiles and broader SQL failure/ownership behavior remain open. Decoder storage bounds are deliberate native bounds, not a claim that the Original checks its strcpy inputs. The current shutdown owner's ordering is not a complete reconstruction of Original shutdown races.


## Actual Auth/Data acceptance

[Four strict Main/Auth/Data pairings](../reverse/guild-gear-sql-runtime-integration.json) now pass the independent guild catalog using both Main configurations and both canonical peer configurations. Each pairing verifies two cold/cached entered sessions, actual variable Data bodies, guild outputs/queries/scenes, two exact29-field saves, two Auth pairs and zero guild-scoped item/guild/member mutations. Full global17 item state and foreign29 player fields are preserved. The default harness's deliberate storage/wallet mutations are separately validated and strictly reset before the guild baseline assertion.

The first SQL run's misplaced global Item assertion and raw failure rows are retained. Only the fixture assertion phase and ownership filter changed; production/native images were unchanged. All four successful catalogs and that failed catalog/DSNs were removed, verified through read-only metadata queries. The new console driver images are separate from the already matched production EXEs. This is actual rebuilt interoperability, not full Original SQL equivalence.


## Ordinary secession source stage

[The complete mutable-guild prerequisite](../reverse/guild-membership-prerequisites/CONTRACT.md) and [matching Original fixture](../reverse/guild-secession-original-runtime.json) distinguish removal from logout. `GuildRegistry::Secede` removes membership, applies the recovered signed contribution/level logic, retains the cache and returns live recipient projections. Rank1 refuses31 independently of the permissions PID==GID rule. The normal mode10 handler clears saved/live GID/presentation, queues Data45 with the three-day epoch deadline, sends sight94/9, remaining-member32 independent of ConnectTell, and private33. The handler retains its source player through possible sight-delivery retirement.

The neutral Original fixture proves rank1 refusal, rank6 departure with another online member, both sight recipients, no-guild queries, cached member removal, later scene GID0/date0 and three complete saves/Auth retirements. Two observer-only failures (reserved local variable, then copied contract filename) are preserved separately. Both current solution builds0/0 and native35 PASS lines each include secession model/arithmetic/ownership/literal tests. [Build/native](../reverse/generated-secession-source-verification.json). Both rebuilt neutral secession process contracts now match Original. [Combined process proof](../reverse/generated-secession-runtime-integration.json). [Actual secession SQL](../reverse/quest-secession-sql-runtime-integration.json) now passes all four pairings after the matching-F5 Data statement-ownership correction. Active ride, positive-contribution recipients and broader mutable operations remain unverified runtime scope.


Each secession SQL pairing verifies one Player.GID update, one retained GuildMember.GID0/three-day Date update, three exact29-field saves, four Auth pairs, a cleared-member loaded-only reload, unchanged guild/global17-item/foreign rows and no other mutations/audits. The original peer's partial update and exact-DDL success control remain preserved. Canonical Data code `e06fd45` uses one local CDB across the two unchanged unconditional statements; the old failing build's SQL_ERROR had no diagnostic record, so a particular race/SQLSTATE is not asserted. OriginalData45 runtime failure-continuation and broad concurrency are still separate audits.

Invitation command key erratum: matching D7 instruction46111A pushes0x387 (903), while previously cached Hex-Rays text reported135. Read-only no-cache decompilation agrees with903 and correct guild-owner call arguments. The rejected135 fixtures remain preserved; loaded language135/non-null guild-pointer snapshots do not prove key903 handling. Use the [raw/no-cache erratum](../reverse/guild-invitation-memory-runtime/COMMAND-KEY-ERRATUM.md) before the corrected neutral Original run; no invitation success is claimed by those failed diagnostics.
