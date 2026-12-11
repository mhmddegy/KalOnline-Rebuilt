# Owned item destruction

Status: complete bounded eleven-class destruction implemented and verified in isolation: both full Win32 builds/native81 each, six matching Original/Debug/Release ordinary+System comparisons and allfour copied Data/Auth SQL pairings pass. [Rebuilt verification](../reverse/item-destruction-runtime.json). This slice owns normal C2S63 destruction of the nine currently supported equipment classes plus General and Money. Positive-pay constructors, positive-prefix equipment effects, other item constructors and malformed states remain separate.

## Primary identity and control

The active Main original is Clean Repack MainServer -3, SHA256 D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4, x86base400000/entry4A1A83. [Capture](../reverse/item-destruction-evidence.json) records39 ranges/24433 bytes, independently section-mapped equal to the matching PE before source.

Dispatcher452ED0 case63 requires phase&9==8, decodes one DWORD and calls45D9C0. That handler snapshots the active trade pointer at player+1100 under the player gate; any active trade vetoes silently. Pending trade flags alone are not checked. It then locks inventory+1020, performs signed owned IID lookup, rejects prototype+156 pay when nonzero, and calls item virtual+0x58 (decimal88) with player and reason4. Only a true class return invokes45D140 to unlink the owned inventory entry. Missing/foreign IID stays quiet. No Info88 protection, System bypass or private-shop listing guard appears here.

The four virtual owners are weapon4B6C50→427C00, ordinary armor4B6E58→42A8F0, General4B7118→4269D0 and Money4B7328→42D920. Weapon/armor reject equippedInfo1 with private67/11 and no deletion; General/Money lack that class guard. Allowed paths send private8{IID,4}, queue Data3 using ddwdbddd, release through411780, then unlink the inventory registration. Data/client queue failure has no rollback or early return in these class virtuals. Generic malformed short-packet behavior and exact failed-queue runtime fidelity are separately unverified.

## Three audit metadata DWORDs

Every Data3 frame has30 bytes: sizeWORD, opcode3, IID DWORD, ownerPID DWORD, indexWORD, quantityDWORD, reasonBYTE, then three metadataDWORDs. Class packers intentionally omit some raw SQL fields.

| Class | First DWORD | Second DWORD | Third DWORD |
| --- | --- | --- | --- |
| Weapon | XAttack OR Version<<8 OR MaxEnd<<16 OR PrefixIndex<<24 | XHit<<8 OR XMagic<<24 | Scale<<8 OR Special<<16 OR Protect<<24 |
| Ordinary armor | Version<<8 OR MaxEnd<<16 OR PrefixIndex<<24 | XDodge OR XDefense<<16 | Protect<<24 |
| General | Version<<8 |0|0|
| Money |0|0|0|

Only the low byte of each stored item modifier participates. PrefixIndex comes from the resolved prefix object+32. It is not Prefix.sell: CPrefix::Set41F220 stores index at+32, level+36 and sell+40, and425AB0 registers/index-diagnoses+32. Prefix.sell token58 and item pay token98 are independently captured. The current weapon/armor load path intentionally rejects positive equipment prefix effects; nonzero-prefix encoder and Original-only observations must remain distinct from normal rebuilt load acceptance.

Money42D920 first subtracts the remaining quantity from process-wide signed wrapping currency change, then unconditionally sets player+1096 cached wallet IID to0, before client/Data publication. It does not check whether the removed IID was that cached wallet. Remaining carried wallets become usable again only through a later evidenced cache producer, such as ordinary selection load; this slice must not invent automatic wallet repair.

Prototype pay defaults0 at41D380; Set41D6D0 case98 stores the parsed value at+156. Current positive-pay definitions are unsupported by normal rebuilt load. Preserve raw pay metadata and the typed veto without silently making previously unsupported paid constructors usable by other services. Normal acceptance covers pay0; positive-pay Original-only/native gate observations are labeled separately.

## Listed lifecycle

45D9C0 does not erase or revise private-shop listings. A cached row can therefore outlive owned inventory deletion.45F660 later finds the cached listing but missing owned IID, emits buyer67/47, erases that stale cached entry and refreshes buyer then seller listings without money transfer. This is a primary static lead requiring an Original normal two-client proof before implementation claims; do not replace it with eager invalidation.

## Acceptance and reservation

Own UID9120/PID8201 TrashOwner/trashown, UID9121/PID8202 TrashPeer/trashpeer, foreign9122/8203 TrashOther. UID9123..9125/PID8204..8206 remain reserved for bounded extra observations. Items5800..5829 and prototypes60120..60139 are reserved. Map0 arena40960/40992,Y7168,Z0 uses cell5, local tiles0/1,Y224; supplied map implementation has64cells/axis and8192pixels/cell. It is physically distant from the existing cell3 arenas.

Planned normal input uses nine equipment5800..5808/prototypes60120..60128 with Version197..205, weapons100/99, armor4/3 and extensions1/2/3/4/1/6/7/8. Equipment and General protectionInfo136 prove no invented Info88 rejection. General5809/prototype60129 retains Version206; wallets5810/5811 use60130 with1000/200 and nonzero raw versions. Peer carries pending-control General5813, sale stock5814 and wallet5815. Foreign5829 retains full weapon metadata and role255. A neutral registered General/Money prefix7 with sell99 distinguishes resolved identity from sell and raw ignored metadata; positive equipment prefixes remain a separately labeled observation.

Complete acceptance: loaded-before-entry silence; pending trade permits destruction while active shared trade vetoes before worn denial; worn weapon/armor67/11; unknown/foreign quiet; all eleven supported classes delete whole owned counts with exact client/Data metadata. Closed and active cached listings survive deletion, listed put-on still52, then buyer stale purchase47 removes only the stale row without billing. Removing a noncached wallet clears the cached wallet ID, so a funded second carried wallet cannot buy until actual Auth/Data selection reload; the reloaded wallet then buys, and the received General can be destroyed with preserved version metadata. Confirm currency accounting, all rows/guards, ordinary retirement/reload, foreign preservation and all nine SQL audit fields.

Production ownership is a dedicated ClientItemDestruction service, directional/message-local protocol, typed three-DWORD deletion codec and shared Definition pay metadata. Existing one-DWORD deletion callers must remain byte-identical. Both full Win32 builds/native and focused matching-original comparisons plus allfour copied Data/Auth SQL pairings are required. Compose the independently verified party/equipment parent before final acceptance; no sibling source/build changes are authorized by this lane.


Original ordinary and System2 profiles now PASS the full described lane:13 exact Data3 deletions,4 wear writes,2 ownership writes,2 wallet amount writes and three full saves. Closed/open stale rows survive63 and are removed by buyer47; removing the noncached1000 wallet prevents purchase from the still-carried200 wallet until ordinary selection reload, after which the same wallet buys and ends190. Peer wallet ends110. Separate Original-only special profile proves positivepay General veto and positiveprefix Sword/Armor high-byte7 with sell99 ignored. These are not normal rebuilt positivepay/prefix claims. [Original proof](../reverse/item-destruction-original-runtime.json).

The first authored fixture attempted to list protectedInfo136 and was correctly rejected by existing trade/shop eligibility. Listed General5809 and Shield5803 now useInfo0; other8gear, pending peerGeneral and Money keepInfo136. This retains both meaningful guard families without inventing an eligibility bypass.


## Implemented ownership and verified limits

`ClientItemDestruction` handles entered63 after the shared session gate. `ItemDestructionRules` owns pay/class/equipped eligibility, with no quantity/Info88/System/shop filtering invented. `protocol::ItemDestruction` owns request/removal and original class audit packing. `ItemDeletionMetadata` extends the existing30-byte deletion codec to allthree DWORDs; the existing single-word overload delegates with its lasttwo words zero, preserving every earlier caller. The Database peer retains one-way publication before inventory erase. Money uses unsigned subtraction for the original signed32 wrapping counter and clears the cached wallet reference unconditionally. Shop listings remain cached until the real buyer's missing-owned-item check.

The ObjectConfig parser retains signed pay metadata and accepts neutral pay0; nonzero paid definitions stay KindUnsupported and block ordinary selection exactly as an unresolved class input. Native typed-gate tests do not claim normal positive-pay loading. Positive equipment prefix observations remain Original-only plus native audit-encoder boundaries; the existing unsupported prefix/effect load restrictions are preserved.

Two normal native sessions use the usual scripted C2S11 Z7 input; matching-process and connected SQL sessions use Z0. Both native sessions traverse real encrypted client entry, all thirteen deletions, four wear writes, stale purchase failures and actual selection reload. The independent literal audit words come from the Original traces, including omitted raw fields. A native currency assertion proves the whole loaded1000 wallet reduces process change by1000 while reason26 amounts remain excluded. The original negative statistic itself is statically recovered here, not newly observed through its UI/census consumer.

Allfour copied-peer pairings verify13 deletes/eight updates, every17-column Old/New row, three unchanged complete saves, all17 nine-field destruction/sale logs, A2/B1 Auth and full foreign preservation before restoring baseline. Every item transition stays ordered within its IID and every save within its PID. Independent Data queues can complete different IIDs in a different global order; the raw global trigger chronology is retained separately before reset. Original Main packet ordering remains a literal assertion on its single Data stream. The first SQL fixture incorrectly required global AuditID FIFO and used the earlier wear/pending input chronology; both rejected runs are retained, with the sibling's queue-key code and exact raw rows explaining the corrected acceptance. No data field/count/per-IID-order assertion was dropped.

Missing constructors, positive-pay/prefix effect producers, malformed/duplicate item states, allocation and queue failures, and exact simultaneous-worker behavior remain explicit. Existing non-destruction deletion callers retain their older scoped metadata contracts rather than silently acquiring this class-specific virtual behavior. The overall server parity audit and known natural FishTrap/autosave gap remain open.


Parent07a93f4 composition passes both builds/native83 each, six focused destruction comparisons and four joint Party EXP/destruction SQL pairings. Typed party owners, per-recipient bonuses and all test namespaces/cell masks are retained. [Joint proof](../reverse/item-destruction-party-integration.json). The SQL inventory query has no ORDER BY: the explicit Original/native incoming row order binds the noncached-wallet edge, while SQL acceptance proves the two persisted wallets and observable failed/restored spending without assuming its initial physical row order.

Final34dc912+current-main3b2f52d composition passes both builds with zero warnings/errors, native83 each, six destruction and15 Bow matching process comparisons, and allfour joint Party EXP/destruction SQL pairings33 markers/group. The39 destruction primary ranges24433bytes independently rehash against the matching original PE. Bow preserves its own prior SQL clock group. Its constructor shares the recovered Weapon427C00 virtual and current typed deletion model, but this slice does not add a dedicated Bow63 runtime profile. Earlier proofs retain their exact image scopes. [Final proof](../reverse/item-destruction-bow-integration.json).

## Root gameplay acceptance

Root production837f82e independently passes both builds/native83 each, allsix destruction process comparisons and four Party/destruction SQL pairings alongside eight guarded other pairings. All39 primary ranges24433 bytes match the original PE. SQL validates exact fields/per-IID order while retaining permitted global interleaving. Inherited native-only destruction flags are explicitly cleared before SQL contract selection. Constructor/pay/prefix and dedicated Bow63 gaps remain unchanged. [Root proof](../reverse/gameplay-main-integration.json).
