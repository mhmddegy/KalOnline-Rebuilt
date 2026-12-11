# Player-origin item drop and pickup

Entered clients can drop supported owned General and Money items, and another player can immediately pick them up. Whole objects retain their persisted IID and scene identity; split objects receive a persisted IID only if pickup creates a new owned slot. Static recovery, rebuilt native acceptance, original socket comparisons and disposable SQL verification are separate scopes below.

The active Clean Repack Main IDB and independently read original PE match in the initial **45** captured ranges. Original SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`, x86, image base `0x400000`, entry `0x4A1A83`, timestamp `0x447E4CD4`. The evidence JSON retains the preimplementation range hashes, pseudocode and instructions. Later prefix and country captures supplement it. [Initial evidence](../reverse/item-drop-evidence.json) · [Compared contracts and inputs](../../tests/parity/traces/README.md)

## Function ownership and request

Pickup's dispatcher is independently captured as well: the C2S32 jump-table entry at `0x4565A0` targets `0x453B9E`. Instructions `0x453BA7–0x453BAA` require `(player.state & 9) == 8`, excluding knockout even while the character remains entered. The body decodes three DWORDs and calls `0x4938A0` at `0x453BFF`. Both the dispatcher range `0x453B9E–0x453C09` and its table entry match the original PE. The existing pickup handler needs this same guard alongside the new drop request.

Decoded **C2S 26 is item drop**, not quest. Jump-table dword `0x456588` is `0x453B47`; dispatcher `0x453B47–0x453B9D` requires `(player.state & 9) == 8`, decodes `dd`, and calls player drop `0x45D7E0` at `0x453B94`. Fields are full-width **owned persistent IID**, then **signed 32-bit requested count**. The decompiler's `char` prototype for the first argument is misleading: the dispatcher pushes a DWORD and the lookup passes its address to the inventory map at `player+0x42C`.

`0x45D7E0` samples exclusion state `player+0x44C` under the player lock and quietly returns if nonzero or count is signed-nonpositive. It takes the inventory lock `player+0x3FC`, looks up the exact IID in this player's inventory, and calls item virtual `+0x90` with `(requestedCount, player)` at `0x45D87E`. Absent/foreign IID and failed eligibility are quiet. There is no NPC or prior interaction requirement.

General vtable `0x4B7118` and Money vtable `0x4B7328` both use `0x427210` for this eligibility callback. In the ordinary country-one lane it requires current signed quantity at least the positive requested count and `(item.info & 0x88) == 0`. System bit `0x2` bypasses the flag restriction and the country-two branch, but still requires sufficient quantity (`0x427219–0x427231`). For country two with template DWORD `+0x9C` nonzero, eligibility additionally requires the signed DWORD at `player+0x3C` to be strictly greater than `dword_4D6068[item.version]` (`0x42724E–0x427261`). The meaning and valid bounds of that country-two table remain open; do not substitute an invented timestamp test. Ordinary nonplural General count is one. An oversized request is rejected, not clamped.

## Placement and split versus whole

Only after eligibility does `0x45D893` call the shared scatter helper `0x40B060`. Each pixel coordinate lies in player coordinate ±16 inclusive, with both absolute offsets at least 8; rejected pairs are redrawn. Tile coordinates are the sampled pixels arithmetic-shifted right five. `0x491360` links on the player's surface (`player+0x140`) only when its tile's cell is registered. It takes the tile write lock and inserts the item resident through `0x496520`. It does not test terrain/collision obstruction in this path. Failed whole placement leaves the owned object unchanged; failed split placement destroys only the new temporary object. No inventory or Data output occurs for either failure.

At `0x45D8B0`, signed current count greater than requested count chooses a **split**:

1. `0x426110(templateIndex, prefix=0, requestedCount, sourceVersion)` makes a fresh class instance. Country availability and class factory rules still apply. The common constructor `0x4258F0` gives it a fresh scene ID, persistent IID zero, info zero, no ownership keys, and marker zero. Supported `pay=0` templates retain the constructor's version zero, including in country two. The positive-pay country-two initializer has a separate source-version branch; that template family remains unsupported. Splitting copies neither arbitrary flags nor equipment fields.
2. Link the candidate on the sampled tile. Invoke its ground callback `+0x7C` with `(player, pixels, tile, whole=0, 0, 0)` at `0x45D915`.
3. The ground callback records the dropping player's PID in the candidate's `item+0x20` bookkeeping field, and sends the ground creation. This PID is distinct from the pickup restriction keys at `item+0x48/+0x4C`, which remain zero.
4. Only after the ground callback returns, debit the original item with virtual `+0x78`, `(player, reason=11, -requestedCount)` at `0x45D92C`. The source IID and owned row remain, with reduced quantity. No new persistent IID is allocated at split time.

Current count equal to the request chooses **whole** (`0x45D95D`): link the actual owned object, call ground callback with `whole=1` at `0x45D991`, then erase it from the player's inventory map via `0x45D140`. The actual object's existing scene ID, persistent IID, info, quantity, version and other state survive. Do not allocate a replacement scene ID or IID. The callback sends owner removal and a Data ownership transfer before broadcasting the ground creation. The item's bookkeeping PID remains the previous owner in memory; the DB7 destination is zero.

## Exact ordinary output and ordering

| Effect | Direction and format | Fields in serialization order |
| --- | --- | --- |
| Whole owned removal | S2C 8 `db` | existing IID, reason byte 11 |
| Whole owned row becomes ground | DB7 `dddwbd` | existing IID, previous owner PID, destination PID zero, definition index word, reason byte 11, unchanged count DWORD |
| Any ground creation | S2C 54 `wdddd` | definition index word, scene ID, sampled pixel X, sampled pixel Y, ground count |
| Split source remainder | S2C 9 `ddb` | source IID, remaining count, reason byte 11 |
| Split source decrement | DB8 `ddwdb` | source IID, owner PID, definition index word, negative requested count, reason byte 11 |
| Ground removal after pickup/expiry | S2C 59 `d` | scene ID |

For split General, `0x426D00` broadcasts S2C54 before `0x42D6E0` produces the source S2C9/DB8. Whole General `0x426D00` queues S2C8 then DB7, then S2C54; the inventory erase follows. Whole Money uses `0x42DD20` with the same wire fields and ordering. There is no extra drop acknowledgment, DB6, DB3, property save, or wait for Data acknowledgment at successful drop time. These are call-order statements; cross-socket arrival order is not guaranteed.

Whole Money subtracts its entire count from process currency-change counter `dword_4E2014` at `0x42DD96` and clears `player+0x448` at `0x42DD9F`. Split Money publishes the candidate first, then debits the existing wallet through `0x42DB00`; reason11 includes the nominal negative delta in that statistic. A player-origin drop receives no monster-only 20% scaling and no mentoring marker. Subsequent pickup credits the picking player's normal wallet accounting, so an undisturbed drop/pickup pair contributes net zero process currency change. [Currency accounting](CURRENCY_ACCOUNTING.md)

## Pickup and persistence implications

Player-origin ground objects are **immediately unowned for pickup**: the player branch in General `0x426D00` and Money `0x42DD20` does not set restriction keys or schedule timer1. There is no 120-second grace period. Another nearby player can use ordinary C2S32 `ddd {sceneId,tileX,tileY}` immediately. Existing surface/tile lookup, inclusive 64-pixel range, merge-before-capacity logic and success-only unlink apply. [Ground pickup](GROUND_ITEMS.md)

Common insertion `0x45DE10` has persistence branches the generated-monster lane does not exercise:

| Pickup destination | Split source IID zero | Whole source IID nonzero |
| --- | --- | --- |
| New owned slot | Allocate a new IID only now; S2C7 then DB6 with reason12 | Preserve existing IID; S2C7 then DB7 `dddwbd {IID,previousDropperPID,newOwnerPID,index,12,count}` |
| Compatible existing stack | Destination S2C9 and DB8 reason12; no source DB3 | Destination S2C9 and DB8 reason12, then source DB3 reason12 |

The new-slot original-IID branch is selected by `v5=a3[9]` at `0x45DEE2`, and passed to the Insert callback at `0x45DF77`. General insertion `0x426B40` and Money `0x42D9C0` both retain the old bookkeeping PID before setting the recipient PID. Consequently the pickup DB7 previous-owner field is the original dropping PID, although the earlier drop DB7 already assigned the durable row owner zero. The Main evidence establishes the bytes; Data's handling of this old-owner audit field and the actual durable transfer must be independently accepted.

For merge, `0x45DE51` credits the recipient stack first. The source `+0xCC` callback (`0x427400`, Money wrapper `0x42E570`) then sets the source bookkeeping PID to the **recipient**; source retirement `+0x5C` (`0x426A60`) emits DB3 only if source IID is nonzero. Thus whole-source deletion is `DB3 ddwdbddd {sourceIID,recipientPID,index,sourceCount,12,(sourceVersionLowByte<<8),0,0}` after destination DB8. This is not a deletion with the previous dropper PID. Its SQL/audit behavior needs a real disposable Data fixture. Successful insertion/merge precedes S2C59 to all sight viewers. Repeated pickup is quiet after unlink.

General merge compatibility is template identity and flags masked by `0x88`, plus version equality in country two (`0x42D860`). Money uses template identity only (`0x42D900`). Capacity failure for a required new slot sends S2C67 `{40}` and leaves the ground item; merges can succeed at capacity. Do not force an IID allocation for merge.

## Lifetime and resource ownership

Both ground callbacks set expiry `GetTickCount()+180000` and schedule timer0 after 60000 ms. The shared timer `0x426640` rearms at 60-second visits while unsigned current tick is below expiry. At the eligible visit it unlinks, broadcasts S2C59, then retires with reason11 through `0x426A60`. A split candidate's zero IID suppresses DB3. A whole dropped object's retained IID produces `DB3 ddwdbddd {IID,previousDropperPID,index,count,11,(versionLowByte<<8),0,0}`. This deletes the ground-owned durable row; there is no second wallet debit. Timer1 is absent for player-origin drops. Successful pickup clears expiry and surface, so an old timer visit cannot retire the inventory item. Tick-wrap, timer/allocation failure and concurrency outcomes remain runtime-open.

## Authored acceptance fixture and residual work

Use the normal disposable login/selection/world-entry fixtures with two separately owned profiles and the existing authored map generator. No original game assets are required. Reuse the ordinary country-one plural General definition grammar from the merchant fixture with a new synthetic index (for example 60015), zero flags/prefix/version, a count 5 stack for PID 4321, and Money definition 31 with balance 100. Place PID 4321 and PID 5432 near `(5120,5120)` with valid registered surrounding cells, and bind scene IDs from observed notices rather than predicting process counter values. Supply authored `Fixture.txt` name entries 2 and 3 and these `Config\InitItem.txt` records:

```text
(item (name 2) (index 60015) (class general etc) (plural 1) (country 1))
(item (name 3) (index 31) (class money etc) (plural 1) (country 1))
```

1. General split2: owner retains source IID count3, both viewers see a count2 ground S2C54 before owner's source S2C9 reason11, and DB8 is delta-2. No drop-time DB6/7/3. Other player immediately picks up into an empty slot: new IID, S2C7/DB6 reason12, both viewers S2C59. Repeat with an existing recipient stack: preserved recipient IID and DB8, no source DB3.
2. General whole3: source owner receives S2C8 reason11, DB7 to owner0; both viewers receive S2C54 count3. Other player immediately picks up into a new slot retaining the source IID and causing DB7 reason12. Repeat with a recipient stack to assert DB8 then DB3 using recipient PID. Verify both durable inventories and same-PID restart/readback, and restore the disposable baseline.
3. Money split37 and whole remainder63: assert wallet pointer/count, identical ground rules, reason11 DB8 or DB7, currency statistic-37/-63, immediate other-player pickup and corresponding credit, no mentoring accrual, and stable durable balances after logout/reload.
4. Independently test zero/negative/too-large count, unknown/foreign IID, flags8 and128, system-bit2 bypass, repeated whole request, wrong pickup tile, distance65, capacity refusal, merge at capacity, and a sampled unregistered-cell placement. Keep exact raw frames and normalized entity-binding contracts per build. Boundary/random placement cases must avoid assuming a fixed process RNG sequence.
5. Verify whole and split expiration separately: one whole-source DB3 only at expiry, no split-source DB3, no timer1 notice, no duplicate retirement after pickup. Use deterministic native ticks, then a bounded original process lifetime comparison before claiming original clock parity.

`ClientItemDrop.cpp` and its protocol codec now implement the request through normal entered-session dispatch. `GroundItem` retains the original source PID and persisted inventory item. Existing pickup distinguishes DB6 allocation from retained-IID DB7 transfer and erases persisted merge sources only after the destination credit. Expiry deletes only a retained source row. Placement tokens reject a timer from an earlier placement of the same scene object, including pickup followed by re-drop. Generated monster owner-release behavior remains separate from immediately public player drops.

## Verification and remaining scope

Both standard Debug and Release Win32 solutions build with zero warnings/errors and EXE/PDB/MAP outputs. Each final native suite passed 43 checks with all nineteen optional groups enabled. The drop group covers signed/count/ownership/flag guards, System2 bypass, entered knockout refusal, pickup tile/distance and capacity, merge at capacity, failed cell placement, retained scene/IID round trips, whole versus split expiry, and actual pickup/re-drop before old deadlines. Supported country-two `pay=0` templates use the common predicate without System2; their split resets version117 to0 and their whole transfer retains145. Nonzero `pay` definitions and their version table remain unsupported. [Country evidence](../../tests/parity/traces/item-drop-country-static.json)

Original, Debug and Release each passed both country-one two-player profiles, six final process cases. The profiles differ only by an empty prefix registry versus `(prefix (index 7) (sell 35))`. They verify General split/new allocation and whole-source merging, retained-IID whole pickup and same-scene re-drop, Money split37/whole63 credited to an existing200 wallet, and a version145 General split with a final versioned DB3 deletion. Main's load resolves General and Money prefix bytes through the registered prefix identity: absent7 serializes0, registered7 serializes7. The SQL raw prefix remains unchanged by DB7. Ordinary prefix identity/grammar are recovered; retained stat attributes do not establish weapon/equipment effects. [Prefix evidence](../../tests/parity/traces/item-drop-prefix-parser-static.json)

All four Main/Auth/Data configuration pairings passed `Invoke-DataSessionTests.ps1 -VerifyItemDrop -VerifyDataSqlAudit`. UID9033/PID8114 at `(6144,6144)` transfers General and Money to UID9034/PID8115 at `(6152,6144)`. The receiver retains whole IID5431, prefix7/version145 and every original SQL extension field; fresh General ends at5 and wallet5433 at300 with Info136/version166 unchanged. Source5430/5432 are deleted only after their transfers/merges. Two complete property saves preserve the exact positions and vitals; PID8116 and item5434 remain untouched. Both source and destination IID queues are fenced before owned and foreign readback. SQL triggers require exactly twelve item effects, including the intermediate PID0 states. The fixture restores seeded game data and separately checks expected audit rows.

DataSvrT commit `979b344` restores original SQL `Log` inserts. Its independent original/Debug/Release eleven-frame DB3/7/8 differential passed exact rows, timestamp bounds, failure continuation and wire silence. The Main drop matrix checks all nine fields of every one of its seven SQL audit tuples per harness, plus the existing text audits; NPC regression checks its four SQL tuples too. Auth audit assertions select MainType8 separately. Extra Data text `LOG_DB(...)` output remains an explicit original-versus-rebuild difference. [Data persistence contract and follow-up](../reverse/item-drop-data-contract.md)

The mixed four-pair matrix also passed NPC commerce, General and Money monster loot, Thunder, proceeds, postage and payable mail. Final native/build logs are `%TEMP%/mainsvrt-item-drop-build-20261128-105135`; focused and mixed SQL transcripts are `%TEMP%/mainsvrt-item-drop-validation-final`; final original/rebuild wires are `%TEMP%/mainsvrt-parity-ed622929f55c4ed39a56e8e347875f05`. Original wall-clock three-minute expiry, DWORD wrap, arbitrary concurrent actors, failure injection, paid/country-two version-table items, other item classes and broader prefix effects remain open. Native injected-clock lifetime checks are not an original wall-clock comparison.

Quest execution remains a separate slice: C2S51 carries a packed quest key and kind-three NPC replies reach the same interpreter. This item-drop verification establishes no quest execution or armor behavior. Their source recovery and implementation remain owned in the task board.
