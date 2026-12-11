# Protection99 positive SQL fixture

Status: four strict current Main Debug/Release x canonical Data Debug/Release Auth/SQL pairings pass. They bind Main harness D3A39C61/D2A716D0 and Data B012/C50 snapshots to complete rows,audits,one save,two Auth pairs and normal selection reload. Canonical Data master is cbc4ec5cf5c35859f87cf0e1bf05eda6f85af970 (reviewed code parent e9cd21f); both canonical builds pass. [Current image-bound proof](../reverse/protection99-canonical-data-integration.json). Earlier A00F/91 protection SQL runs remain historical and are not projected onto the prefix-fix harnesses.

Account9190/PID8271 is `ProtectFixture`/`protectacct`,class0,Specialty0,LV2,stats60/1/1/1/5,HP149/MP157,PU/SU/EXP/Rage/GRole0,map0,(81920,7168,0),face/hair0. Foreign9191/PID8272 `ProtectOther` at(81952,7168,0) retainsHP77/MP88/SU5/EXP17/Rage9/GRole255 and every other baseline field. Only the owned Auth account is seeded.

| IID/index | Owner and baseline | Expected result |
| --- | --- | --- |
|6430/60300|Owned General protection source,qty4,Info136,Version197,prefix/endurance/extensions0|Three reason21 decrements4→3→2→1,then final quantity1 Data3 deletion with Version197<<8 metadata|
|6431/60301|Owned Sword,Protect0|Info136→200,Protect0→1|
|6432/60308|Owned Wand,Protect1|Info136→200,Protect1→2|
|6433/60302|Owned Shield,Protect0|Info136→200,Protect0→1|
|6434/60309|Owned Helmet,Protect1|Info136→200,Protect1→2|
|6449/60303|Owned hp14-first/protect99 General,qty2,Info136,Version197,neutral other fields|Quiet first-specialty control; preserve all fields|
|6469/60301|Foreign Sword,Protect1|Preserve full row/profile; not owned by the entered player|

All five equipment rows use prefix0,quantity1,Info136 and raw `MaxEnd13,CurEnd12,SetGem145,XAttack1,XMagic2,XDefense3,XHit4,XDodge1,Protect(as above),Special7,Scale8`. Armor publishes Special/Scale0 client-side while retaining raw7/8 in SQL. No upgrade/X*/Prefix/endurance column may change during protection.

The four successful operations run in order6431,6432,6433,6434. Each Data21 executes two separate target updates,InfoOR then Protect,followed by one source debit/deletion:12 item mutations total. Assertions compare all17 old/new fields and per-IID chronology while retaining raw global chronology. Six owned rows become five owned rows plus the unchanged foreign row. The one entered retirement must produce exactly one unchanged full save; loaded-only selection produces no second save. Both login/logout pairs forUID9190 must match,with no foreign Auth activity. Exact29-field player and17-field item baselines are restored between harnesses.

Each success has one target `LOG_DB(9,44,8271,1,IID,64,index,packedA,packedB)` and one source reason21 audit:eight complete nine-field rows per harness. Sword/Wand packedA=889089 (`0x000D9101`),packedB=33555456 (`0x02000400`);Shield/Helmet packedA=889088 (`0x000D9100`),packedB=196609 (`0x00030001`). The new Protect byte is a SQL value,not an additional audit field. The final source deletion audit is `(1,21,8271,0,6430,60300,1,50432,0)`.

`Invoke-DataSessionTests.ps1 -VerifyItemProtection99 -VerifyDataSqlAudit` imports `Protection99Fixture.ps1` and sets `MAINSVRT_TEST_SQL_ITEM_PROTECTION99`. It requires the exact native marker `PASS live item protection99 and selection reload`. The four-argument C++ API is `DriveLiveItemProtection99(port,authSocket,listener,finishBeforeReload)`. Own/foreign/fence callback sessions are0x7fff1000/1001/1002; the C++ owner drains each actual IID queue6430..6469 and PID8271's full-save queue before strict diagnostic loads and normal selection.

Only the reviewed guarded image-bundle runner may launch these tests, with the dedicated Auth ConfigTests game fixture. All four current configuration pairings pass; exact immutable input hashes and cleanup are in the canonical proof. Data21 uses operation-local statement ownership and both Info/protection updates; its reviewed code is now in canonical Data master cbc4ec5/code parent e9cd21f, rather than remaining an unexecuted candidate. No cap guess,assertion relaxation,arbitrary SQL wait or whole-Data concurrency claim is part of this acceptance.

The current protection implementation additionally passes27 normalized process contracts (24 before pause+three resumed worn,sameimages) and full native87 markers/106 visits per configuration. Defense base grade>=40 finalizes maxprotect30, while base39+prefix1 retains its authored cap. These process boundaries are independently covered by the [process proof](../reverse/protection99-process-runtime.json); this four-target SQL catalog deliberately covers the approved Sword/Wand/Shield/Helmet positive flow. Source fixture/offline evidence predates all runtime acceptance and remains historical. Charm82,prefix88/stat effects and general shared-statement concurrency remain unresolved.
