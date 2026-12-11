# Ordinary defense equipment: recovered contract and original traces

The initial body-armor scope below is now extended by the verified neutral [shield and sword2h delivery](SHIELD_TWOHAND.md). Positive blocking and broader equipment effects remain open.

Static recovery and three original-process profiles are verified. The five ordinary body slots are implemented on `codex/ordinary-armor`; both Win32 solutions build and both expanded native suites pass. All three original/Debug/Release process profiles and all four rebuilt sibling SQL pairings pass. Do not treat loading armor as successful by dropping its row, clearing wear unconditionally, or supplying zero defense.

The hash-checked original passed normal C2S65/66 with incoming25→19→25 damage, re-equipping before the exact HP80 save; initial Info1 activation with defense6 before inventory, full appearance and normal removal; and reversed load delivery with a valid first signed IID, a duplicate slot and an ineligible class. The latter retains all rows, clears only the latter wear bits and emits their exact DB5 requests without a denial. The [runtime capture](../reverse/ordinary-armor-runtime-original.json) identifies trace directories, inputs, normalization and contract fingerprints. Reproduce with `tests/parity/Compare-Bootstrap.ps1 -Reference <original> -ReferenceOnly -VerifyArmor -CasePattern '*ordinary-armor*'`. These scripted peer observations do not establish SQL durability or rebuilt parity.

The active IDB input and an independently read Clean Repack `MainServer - 3.exe` both have SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The PE is x86, image base `0x400000`, entry `0x4A1A83`, timestamp `0x447E4CD4`. All 50 captured half-open ranges match raw PE section-mapped bytes. The [capture](../reverse/ordinary-armor-evidence.json) records section metadata and hashes, range hashes, instructions and full function pseudocode. IDA state and the source executable were read without modification. Recheck the executable hash before a future differential.

## Classification and the viable slice

`CInitItem::Set` at `0x41D6D0` stores the first class key at definition `+0x44` and subtype at `+0x48`. The key initializer gives `defense` class 1 at `0x4AC219–0x4AC234`. `CItem::NewItem` at `0x425D00` first applies the country mask, then routes class 1 to the ordinary defense constructor `0x42A310`, except subtype 20 (`mask`) and 22 (`standard`), which have distinct constructors `0x425F80` and `0x426000`. The ordinary object is 0x7C bytes and uses vtable `0x4B6E58`.

| Config subtype | Numeric subtype | Occupancy bit / appearance word | Authored catalog record lines |
| --- | --- | --- | --- |
| shield | 3 | 1 | 15 |
| helmet | 4 | 2 | 83 |
| upperarmor | 5 | 3 | 69 |
| lowerarmor | 6 | 4 | 69 |
| gauntlet | 7 | 5 | 66 |
| boots | 8 | 6 | 63 |
| mask | 20 | distinct class behavior, outside this slice | 3 |
| standard | 22 | distinct class behavior, outside this slice | 11 |

Those counts are a line inventory of the read-only supplied `Config/InitItem.txt`, whose fingerprint and first record for each subtype are in the capture; they are not a claim that every configured effect is supported. The five ordinary body slots are one viable complete first implementation: accept neutral-prefix armor with supported flat defense effects through load, normal equip/unequip, scene appearance, defensive combat and persistence. Shield uses the same ordinary defense class but also checks occupancy bit 12 (two-hand interaction), so shield acceptance needs its own mixed-equipment cases. Mask, standard, ornaments, transformation equipment and other classes remain separately owned gaps.

The supplied first upperarmor record is index 6, country 2, `(level 8)`, `(limit Knight 1)`, with `(defense 12) (dodge 1) (absorb 1)`. The first five body records have indices 6–10. The wear minimum comes from the second **limit** argument stored at `+0x64`, not the separate displayed/configured `level` field. Class requirement is definition `+0x60`; negative means unrestricted. Class-zero Knight is registered at `0x4AC585–0x4AC5AC`.

## Persisted and client rows

The shared [26-byte persisted layout](CHARACTER_INVENTORY.md#persisted-row) remains the input. Factory `0x426060` reads its index and calls the defense virtual initializer at vtable `+0x50`, `0x42A590`. It consumes IID, prefix, Info, quantity, maximum/current endurance, version, XAttack, XMagic, XDefense, XHit, XDodge and protection. It advances over the final two database bytes without retaining them. Prefix resolution uses `0x425CB0`. Maximum/current endurance and the five extras are separate runtime dwords populated by byte reads; version remains base item `+0x54`.

XAttack/XMagic/XHit above 20, XDefense above 10 and XDodge above 1 are reset to zero and produce the respective `CItemDefense::Init() Error (PID:%d m_nX...:%d)` diagnostic. The capture preserves the literal calls and instruction order; do not reuse weapon class diagnostics for armor. Even valid XAttack, XMagic and XHit are retained for client output but are **not applied** by ordinary defense's effect routine.

Client serializer `0x42A3C0`, vtable `+0x48`, writes the common 15-byte `dwbdd` row (IID, index, resolved prefix, Info, quantity), then maximum endurance, current endurance, version, XAttack, XMagic, XDefense, XHit, XDodge, protection and **two zero bytes**. Thus armor also uses a 26-byte client row, but does not echo the persisted upgrade-level/rate bytes. The existing weapon serializer cannot be reused unchanged. A neutral fixture should deliberately seed nonzero final database bytes to detect accidental echo, while verifying SQL preserves them through DB4/5.

## Activation, slots and appearance

`CPlayer::_Create` at `0x457ED0` walks the signed-IID inventory tree, locks each object, calls its load-wear virtual at `+0x54`, serializes it and unlocks it. All property notices emitted by wear activation therefore precede the completed inventory packet S2C4. The property snapshot S2C66 follows that packet and must contain the new dodge, defense and absorption totals.

Defense activation `0x42A800` acts only when Info bit 1 is set. It checks class, minimum level, slot occupancy, and for shield the additional bit-12 conflict. Slot is `subtype - 2`; occupancy lives in player `+0x234`. Setting a slot uses `0x427BB0`; testing uses `0x427BE0`. Success stores the definition index word at player `0x41C + 2*slot` and invokes effect virtual `+0x68`. Failure clears **only** wear bit 1 with `0x427B90` and queues DB5 `{IID}`. It sends no S2C67 denial for that load correction. The first eligible equipped item in signed IID order owns a conflicting slot. Activation does not issue DB4 for an already persisted valid item.

The 14-byte appearance block starts at player `+0x41C`: word zero is the supported sword; word one shield; words 2–6 helmet, upperarmor, lowerarmor, gauntlet and boots. Ordinary player-create output copies all 14 bytes. Keep each slot's owning IID independently; an armor item must not occupy or overwrite the sword's runtime fields. `PutOff` clears only its own occupancy bit through `0x428CD0` and its own appearance word.

## Entered client requests and output order

C2S65 and C2S66 reach entered dispatch ranges `0x453C52–0x453CE4`. Both require `(state & 9) == 8` and decode an IID dword. `CPlayer::PutOnItem` (`0x45DB40`) and `PutOffItem` (`0x45DC50`) first check trade state under the character lock, then resolve owned inventory under the item lock. A trade blocks quietly. Put-on also checks the stall map and sends owner-only S2C67 `{52}` for a listed IID. Missing/foreign IIDs stay quiet.

Defense virtual put-on `0x42AC10` performs class/limit checks **before** testing the wear bit and occupancy. Denial sends owner-only S2C67 `{12}`. An already worn eligible item stays quiet. An occupied same slot sends owner-only S2C67 `{10}`. For shield, an occupied bit 12 blocks quietly after the ordinary-slot check. There is no endurance, current-HP, total-stat or separate `wear`-field gate in this ordinary handler; do not invent one.

Success has this exact order:

1. Set occupancy and appearance; set Info bit 1.
2. Apply definition specialties, prefix specialties, XDefense, then XDodge. Owner property notices occur at their corresponding steps.
3. Broadcast S2C5 `ddw {playerWorldId, IID, definitionIndex}` through the player's current-tile sight route; wearer and eligible observers receive it.
4. Send one-way DB4 `d {IID}`.

Defense put-off `0x42AD60` requires both wear bit 1 and its slot's occupancy. It clears occupancy, appearance and wear bit; removes effects in the same definition/prefix/XDefense/XDodge order; broadcasts S2C6 with the **removed index**; then sends DB5 `{IID}`. Repeated unworn requests stay quiet. The original checks occupancy, not equality of an IID stored in the slot; a well-formed accepted model keeps that slot ownership invariant. The client wrappers own trade/stall checks; protocol writers own bytes; session transition ownership stays in `ClientSession.cpp`.

These actions mutate in memory before the final one-way Data call. The static functions expose no rollback or dedicated acknowledgment. Do not advertise atomic durability on a queue or Data failure. Existing [manual sword DB4/5 evidence](MANUAL_SWORD_EQUIPMENT.md#persistence) establishes the shared Data SQL updates by IID (`Info | 1`, `Info & -2`) with no associated audit or reply; this armor task did not switch IDBs or independently re-run Data recovery.

## Flat defensive effects and damage

`CInitItem::ApplySpec` (`0x41ED70`) and removal (`0x41EDE0`) iterate specialties in symbol order. The parser `0x41DD00` creates dodge symbol 17 as property 10, defense symbol 20 as property 15 with the **same one supplied value in both lanes**, and absorb symbol 21 as property 16. The optional trailing property mode is retained and can switch to percentage handling; restrict the first slice to the default flat mode. Authoring order does not change output order: dodge, defense, absorption.

Defense effects at `0x42AAF0` and removal at `0x42AB80` call the definition effects, then a resolved prefix's effects, then add/remove XDefense directly to **both** defense lanes using property15 and XDodge using property10. XDefense has no weapon-style polynomial. Neutral-prefix acceptance must not silently claim recovered armor prefix stats: those consumers and combinations remain separate recovery work even though their calls are identified.

The player's flat-property virtual at `+0x5C` is `0x459840` (vtable pointer at `0x4BA6BC`), not base-property updater `0x458800`. Its property15 branch adds/subtracts two arguments from player dwords 36/37 and sends S2C69 `bw {15, GetDefense(0)}`. Property10 adds/subtracts flat dodge and sends `bw {10, totalDodge}`. Property16 changes absorption and sends `bw {16, totalAbsorption}`. All serialize the low word. A defense-only +6 item yields `06 00 45 0F 06 00`; removal yields `06 00 45 0F 00 00` for neutral remaining equipment.

`GetDefense` at `0x438F30` is `flat[lane] + percent[lane] * flat[lane] / 100`; absorption `0x438F70` uses the analogous formula. Dodge `0x43DB90` uses flat dodge including effective Dexterity/3, plus its percentage term. Base property revision `0x40AE20` does not create physical defense from Strength/Health. The initial ordinary armor slice therefore has evidence-backed defense equal to the sum of its accepted flat definition and XDefense contributions, rather than a new guessed base-defense formula.

For ordinary monsters the player's incoming-defense adapter `0x451F40` recognizes attacker virtual `+0x40` true and chooses `GetDefense(attackerAttackType)`. The type comes from the monster definition through `0x439860`. Its absorption adapter `0x451FC0` uses the existing absorption total for that branch. The alternate attacker branch adds class/type/level defense and 15 absorption and is outside the neutral-monster fixture. `GetFinalDamage` `0x43AD50` applies level adjustment, subtracts defense, returns zero for a nonpositive remainder, then subtracts integer percentage absorption. Use the existing neutral [monster retaliation lane](MONSTER_RETALIATION.md#neutral-monster-to-player-hit) with attack type zero and fixed incoming roll 25. Defense6 changes a positive hit to 19; removal returns it to 25. XDefense2 on that item produces defense8 and loss17. These are static predictions, pending original process observation.

## Concrete functional and persistence acceptance

Use an authored synthetic record, language key1, country1, registered surface, level-two class-zero profile with Dexterity5, HP149, neutral buffs and prefixes, supported weak speed-only sword, and the existing fixed-25 neutral ordinary monster. Use two entered clients in sight so the wearer/observer scopes and later create appearance can be verified. Keep HP recovery and entry-protection clocks under fixture control as in existing retaliation tests. The pure defense record is:

```text
(item (name 1) (index 40002) (class defense upperarmor) (country 1) (limit knight 1) (endurance 4) (specialty (defense 6)))
```

Seed an owned armor IID7001 with quantity1, prefix0, Info0, maximum/current endurance4/3, version197, all extras0 and final persisted bytes7/8. Add eligible armor IID7002 for the same slot, another subtype, and class/limit-denied definitions. Preserve a foreign owner's armor row. All fixtures below are **planned**, with no pass implied.

1. Load and enter normally. Verify a 26-byte armor row in signed IID order with final client bytes0/0 while SQL still has7/8. Initial S2C66 defense is0; appearance word3 is0. A fixed successful monster hit loses25, yielding HP124 in a separate run or reset fixture.
2. Send C2S65 `{7001}`. Require owner defense notice6, then common S2C5 `{worldId,7001,40002}`, then DB4 exact `07 00 04` plus IID bytes. Observer receives only the sight event. No private HP notice or current/max HP change occurs solely from equipping this defense-only definition. A later player-create contains40002 in word3 and retains the sword word.
3. With defense6 active, the neutral successful 25-point monster hit loses19; require common S2C62 with loss19, and HP130 in a clean HP149 run's logout save. Test both attack-type defense lanes with a meaningful native case; armor's definition affects both. Do not rely on a seeded roll accidentally missing as evidence of defense.
4. Exercise quiet duplicate equip, occupied-slot denial10, requirements denial12 before slot conflict (including an already worn now-ineligible item), missing/foreign IID, pre-entry and truncated requests. Verify independent body slots coexist and one slot's removal leaves the other's totals and appearance intact. Preserve existing sword equip/combat behavior.
5. Send C2S66 `{7001}`. Require defense notice0, then S2C6 carrying40002, then DB5 exact `07 00 05` plus IID. Repeated put-off is quiet. A subsequent create has word3 zero; a clean fixed-25 incoming hit again loses25.
6. Disconnect while equipped after an additional equip; fence the owned IID's Data queue using the established sibling fixture approach, verify exact Info transitions0→1→0→1, all other owned extension fields unchanged, and foreign row unchanged. Restart/reload the same PID through Auth/Data and ordinary selection. Expect defense6 notice before S2C4, Info1 in the client row, S2C66 defense6 and appearance word3=40002, with no new DB4. Then remove normally, fence and verify Info0 on SQL and a second reload. Logout HP must retain the measured incoming loss. Restore all fixture rows afterward.
7. A second load case seeds two Info1 upperarmor rows with signed IIDs chosen to differ from delivery order. The first eligible signed-IID item remains worn; the later conflicting row is retained with wear cleared, exactly one DB5 and no denial. Add a denied-class or denied-limit equipped row and verify the same load correction, without rejecting the character selection. Verify no speculative clear/write for a valid independent slot.
8. A focused modifier case checks XDefense2 and XDodge1: definition defense6 notice, then defense8 notice, then dodge2 (base Dex5/3=1); removal emits defense2, then defense0, then dodge1. Populate XAttack/XMagic/XHit with valid nonzero values and verify retained client fields with no attack/magic/hit changes from those persisted defense-class fields. Check the documented over-limit corrections and two discarded upgrade bytes independently.

After both Win32 native suites, compare the authored neutral baseline, equipped, unequipped and persisted-equipped contracts against the freshly hash-verified original and both rebuilt configurations. Run all four Main/Auth/Data sibling pairings with the owned SQL/readback fixture. Archive scoped contracts separately from the future full matching-original byte audit. Real supplied armor definitions require supported dodge/absorption (and any other encountered effects), actual country2 and appropriate limit gates before claiming supplied-catalog gameplay support.

## Native implementation ownership

`world/ItemDefinitions.h` should own a distinct ordinary-defense definition/subtype and the recovered flat defensive specialties, shared wear requirements where justified, and explicit support status for unsupported effects. `config/ObjectConfig.cpp` should decode the real `defense` class and each supported subtype. Do not classify all class1 definitions as the same supported object: mask/standard have distinct constructors.

`protocol/CharacterInventory.*` should own a distinct defense extension representation/codec, five clamped modifiers, discarded final DB bytes and zeroed final client bytes; preserve signed IID and duplicate behavior. Shared item extension helpers may be factored with the weapon codec where the actual bytes agree, with explicit armor output differences. Keep ownership and row quantity behavior consistent with the original nonstack item gate.

`world/CharacterProfile.*` should own seven equipment appearance slots plus slot-owning IIDs and flat defensive totals/getters. The defense representation must be used by S2C66 in `protocol/CharacterPropertyPackets.cpp`, scene codecs in `protocol/PlayerScenePackets.cpp`, and monster damage in `net/ClientMonsterAi.cpp`, whose current input still supplies zero defense/absorption. Keep effective dodge synchronized with base-stat changes and level paths; avoid recalculating accepted flat contributions away during stat allocation, experience promotion, revival or reload.

`net/ClientEquipment.cpp` should coordinate ordinary load/equip/unequip and call property and persistence codecs in the recorded order. If it grows, split defense effect handling under the same subsystem and update project and filters together. `ClientSession.cpp` should remain the dispatcher/transition owner, `ClientListener.cpp` the socket-I/O owner, and `peers/DatabasePeer.*` the existing DB4/5 write owner. New property selectors10/15/16 belong in the subsystem protocol header; client/Data opcodes remain direction-scoped in `PacketOpcodes.h`.

Residual work includes armor prefix stats and their order with base-stat effects; percentage/multiplier effects; mixed wear Info bonuses0x7FF00, 0x80000 and 0x100000; shield/two-hand and blocking interactions; durability loss/repair/protection; standard/mask lifetimes and buffs; all other configured specialty consumers; armor storage/mail/merchant/drop/pickup paths; and original trade/stall/failure timing. None may be represented by an unsupported row silently disappearing or by pretending its equipped defense is zero. The separate General/Money prefix-identity slice does not establish Weapon/Armor prefix-stat parity.


## Rebuilt implementation and verification

The native model and protocol are split into `world/ArmorEquipment.h`, `protocol/ArmorItem.*` and `net/ClientArmor.cpp`. The generic equipment dispatcher handles swords and armor with class-specific effects. Five body definitions accept flat dodge, defense and absorption in original Symbol order. Shield, mask, standard, percentage effects, known nonzero prefixes and mixed wear-bonus Info remain unsupported instead of losing rows or applying guessed values. Mail attachments and partial storage explicitly reject armor pending their class-specific flows.

Both Debug and Release Win32 full solutions built with v145/C++14/MultiByte and produced EXE/PDB/MAP. Both expanded native suites passed 43 reported groups with eighteen world feature flags including `MAINSVRT_TEST_ARMOR=1`. Armor checks cover all five slots together, requirements from limit despite authored level99, exact owner/observer property/event/Data order, quiet and denied requests, direct XDefense and XDodge effects, retained unused weapon extras, incoming25/19/25 with HP80 saved, persisted worn signed-IID correction and full self appearance. A codec check retains explicit unsupported subtype/effect entries, clamps five modifiers and zeroes the two client tail bytes. Over-limit load diagnostics preserve database row order and modifier order and report the corrected zero, matching the captured PE instructions.

The live SQL fixture uses UID9038/PID8119, armor IID5442, weak sword5444 and foreign sentinel5443/PID8120. Its authored arena is (3072,7168) with monster (3040,7168). The first session takes exactly25/19/25 damage, equips again and saves HP80/wear1; ordinary reload verifies full metadata and defense6 activation, then removes armor and saves HP80/wear0. Expected wear transitions are0/1/0/1/0. All SQL extension metadata remain untouched, including persisted7/8 client-zero tail bytes. The harness fences item IID and owner PID queues before reload and final SQL checks. Run Invoke-DataSessionTests.ps1 -VerifyArmor with rebuilt siblings; record actual results separately from native checks.


The original and both standalone applications passed all three armor profiles in `%TEMP%/mainsvrt-parity-50d6fa57fd96422fac1ac757f74535a4`: normal wear/incoming damage/removal/re-equip and HP80 save, persisted equipped activation/removal, and reversed-delivery load correction. The earlier Debug comparison also passed all three in `%TEMP%/mainsvrt-parity-9407c135984b4d2dbab3d58f257fde15`. The full application comparisons use freshly verified original fingerprints and preserve the source inputs in disposable directories.

Native acceptance covers five coexisting body slots, flat dodge/defense/absorption notice ordering, persisted XDefense/XDodge addition and removal, class/limit and occupied-slot denials, duplicate/foreign/truncated and pre-entry guards, mixed inventory row widths, zeroed final client extensions, actual shared incoming25/19/25 attack results and exact HP80 logout save, signed-IID precedence, retained conflicting rows with one DB5 each, and equipped self-scene appearance. Shield, mask, standard and percentage specialty definitions remain registered as unsupported. The final expanded native command enables the eighteen existing/new world flags plus Auth handoff; Both configurations report43 PASS groups, including the final XDefense3 case that distinguishes direct flat armor defense from the weapon polynomial.


## Durable acceptance and remaining comparison scope

All four Main/Auth/Data pairings passed. Main Debug and Release each ran against Debug Auth/Data in `%TEMP%/mainsvrt-data-session-db834085fcf14cf98a2ce711d2cf8634` and Release Auth/Data in `%TEMP%/mainsvrt-data-session-3c403463b9534f1bb83ab8c8ae84d2b2`. Auth used the rebuilt game-listener fixture; Data used the stable SQL-audit implementation. The separate UID9038/PID8119 fixture entered at (3072,7168), received exactly25/19/25 incoming damage, re-equipped and savedHP80/wear1, then logged in normally through Auth/Data, verified persisted worn activation and full item metadata, removed armor and savedHP80/wear0. Same-IID and same-PID queue fences precede readback. SQL requires exactly four wear updates (0 to1 to0 to1 to0), two HP80 full saves, unchanged quantity/endurance/version/all extension bytes, unchanged sword and foreign owner sentinel, and restoration of the entire disposable seed. Wear writes have no original SQLLog audit; SQL row-effect triggers and Auth MainType8 login/logout checks are separate evidence.

The first live attempt in `%TEMP%/mainsvrt-data-session-27a3fab63de54f4fba6a3fffa05fd1c8` failed the fixture's adjacent-monster lookup before any armor mutation. Its authored generator starts at the deferred million-tick deadline; the new live helper had advanced only to the earlier local clock plus1000. The helper now advances to at least that generator deadline while keeping later attacks monotonic. Both complete sibling matrices subsequently passed without a production timing change.

The final native modifier case uses XDefense3 with definition defense3 and checks defense3 then6 on equip, defense3 then0 on removal, followed by the separate XDodge notice. The corresponding weapon polynomial would add4, so this test detects accidental weapon reuse. The native config retains `(level 99) (limit knight 1)` while a level-two character equips it, proving the actual limit-field gate. Native coverage also tests all five body slots with dodge, absorption and modifiers; the matching-original process comparisons cover the neutral upperarmor defense6 route. Original runtime comparisons for positive dodge/absorption, armor prefixes, invalid-modifier diagnostics and broader effects remain open. The property consumers and invalid-modifier diagnostics are PE-backed implementations, not additional original runtime claims. Armor storage/mail/drop/merchant flows are blocked while their distinct metadata contracts remain unrecovered.
