# Quest party membership condition

Static recovery is complete before implementation. Twenty-four complete functions and three call/token/vtable ranges independently match the section-mapped Clean Repack PE and active Main IDB, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Production is implemented; both full Win32 builds/native60 checks each and the Original/Debug/Release normal three-player byte comparison pass. [Primary bytes/instructions/decompiles](../reverse/quest-party-evidence.json).

## Parser and predicate

`party` is symbol0x45 registered at `0x4AD9D9–0x4ADA05`. Condition parser `0x47B330` case0x45 reads one full integer, allocates8 bytes and calls `0x47BAC0`. Base constructor `0x47B910` stores that signed DWORD at condition+4; the derived constructor installs vtable `0x4BC050`. The virtual predicate at vtable+4 is `0x47AC50`.

`0x47AC50` calls player helper `0x45FE50`, compares its return with condition+4 and executes `setnl` at `0x47AC67`: signed count greater than or equal to the authored threshold. No membership is count0, so thresholds0 andnegative succeed even for a solo player. There is no special positive-threshold or party-existence gate in the predicate.

Player DWORD+0x3F8 is the partyID. `0x45FE50` returns0 when it is0 or registry lookup `0x44D4E0` misses. A successful lookup retains the party under its registry lock; the caller invokes `0x412ED0` and releases the party afterward. The decompiler displays an extra player argument on this call, but the instructions push no such argument. `0x412ED0` takes party+0x20 and calls vector-size helper `0x418590`: return0 for a null begin pointer, otherwise arithmetic `(end-begin)>>2`.

This is total membership size, including the caller and every other registered member. It does not enumerate members, inspect positions/maps, or test HP, player state, proximity or leadership. Join's separate320-unit response gate belongs to invitation acceptance, not this condition. Moving an accepted member away does not reduce the count. Existing party join `0x44D9D0` caps membership at6 and inserts the member; leave `0x44DB20` removes a member and dissolves a one-member remainder, clearing that last member's partyID. Normal retirement already executes this leave path.

## Normal call path and ownership

The existing normal entered C2S51 route `0x453685–0x45370D` decodes the packed quest key and calls `0x47CB40`. Lookup/direct-linked gating is unchanged. Quest `0x47CEC0` visits cases in authored order; `0x47C880` short-circuits ordered condition AND through virtual+4; the first passing case executes `0x47C910` actions. An authored HTML-only success/fallback provides exact positive and negative acceptance without adding quest progress, item or point writes. The predicate itself writes no client/Data packet.

The configuration model owns a typed Party condition and signed threshold. Existing ClientQuest evaluates the party's stored membership count from the listener-owned party registry under the normal session mutex. It must not use nearby-world collection, online-member filtering, map checks, or unsigned conversion of the threshold. Existing ClientParty remains the membership/lifetime owner; no new party protocol or persistence is introduced.

## Acceptance before source

Normal Auth/Data selection, C2S11 world entry, C2S44 invite/C2S45 accept and C2S51 requests must establish these cases:

- Solo count0: signed thresholds-1/0 succeed;1 fails through an explicit ordered HTML fallback. Also retain integer-boundary parser/comparison checks.
- Joined pair: both leader and member satisfy2, fail3, and count themselves. A pending or declined invitation does not change the count.
- After accepted membership, move the member beyond the320 join-response gate and beyond sight; both callers still count the same membership. No invented near-party rule is permitted.
- A third normal join advances the count to3; leave restores2. Leave/retirement of a pair dissolves it and both remaining/no-party queries return0.
- Normal membership notices/rosters, caller-only HTML output, quiet predicate Data stream and exact ordinary logout saves remain checked. No quest mutation should be synthesized.

Both full Win32 v145/C++14/MultiByte builds, inherited native checks, focused normal-session acceptance and matching Original process contracts are required. Relevant SQL is only needed if the chosen acceptance adds actual persisted effects; this pure predicate/HTML lane has none beyond the already existing ordinary retirement saves. Stable sibling peers and original assets remain untouched.

Broader party concurrency, maximum-six runtime roster coverage, guild/party EXP, unsupported quest action families and malformed/overflow numeric conversion remain explicitly separate until exercised. Capturing their callers is not a completion claim.

## Rebuilt implementation and acceptance

`QuestCondition::Kind::Party` uses the existing one-integer parser. The existing ClientQuest condition switch reads the listener-owned party record and compares its stored count as signed32 against the signed authored threshold. Missing registry entries count0. No new timer, lock, wire codec, party lifecycle, online/nearby enumeration or persistence operation is added.

The authored native fixture uses class0 LV2 neutral full149HP/157MP players at2048/2048,2368/2048 and2080/2048. The pair's initial invite acceptance is exactly320 units apart. Nine choices test thresholds-1,0,1,2,3,6,7,INT32_MIN andINT32_MAX through ordered HTML success/fallback cases. Every party phase queries all applicable callers. Pending/refused invitations remain count0; pair/triple counts are2/3; moving the member to4096/2048 preserves3 despite leaving both observers' sight. Explicit third leave restores2; pair leave dissolves it; rejoin plus member retirement returns the survivor to0. Exact roster admission order, private HTML, reciprocal scene events, Auth logout and three ordinary full DB2 saves are checked; predicate execution generates no Data write.

The fixture loads and enters through normal Auth/Data callbacks and C2S11, invites/answers/leaves through C2S44/45/47, and requests predicates and the already supported authored relocation through C2S51/18. It pauses the existing injected scheduler and uses authored System2 suppression; it does not add a production test hook. A positive loaded-only party query is deliberately sent before C2S11 and must be ignored. Both focused profiles and complete60-check wrappers pass. [Build/native/image hashes](../reverse/quest-party-verification.json).

## Matching Original process acceptance

The final Original/Debug/Release process comparison passes the complete normal three-player flow, with311 identical normalized contract lines and189 predicate HTML responses per process. It includes nine signed thresholds at each phase, both leader/member queries, pending/refusal, pair/triple, out-of-sight relocation/return, explicit leave/dissolution and rejoin/retirement. Each process emits exactly three unchanged neutral full DB2 retirement saves; all three ordinary exits are0. The Original uses a SHA-identical unique path copy with its matching AntiCp DLL; source-original files remain untouched. [Full raw captures, authored inputs and hashes](../reverse/quest-party-runtime.json).

Two actual1200ms waits force the periodic position path for both a triple and its distant member. Every observed S2C83 is checked against an exact allowed membership/coordinate snapshot before it is separated from the predicate contract. The Original produces9 records and each rebuild8; their timing/count difference is retained and does not establish timer phase parity. No arbitrary client frame is discarded. The earlier fast three-way pass and an initial reserved PowerShell PID-parameter fixture error remain retained in the runtime capture.

No new SQL matrix is claimed or needed: the predicate and authored HTML actions have no persisted mutation. Existing normal full-save bytes are compared directly, and all earlier membership effects remain owned by ClientParty. Wider party capacity/leadership/concurrency and other action families remain separate.
