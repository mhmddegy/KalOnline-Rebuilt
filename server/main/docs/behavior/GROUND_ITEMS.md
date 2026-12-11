# Ordinary monster drops and ground-item pickup

The Clean Repack Main executable with SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4` matches the active MainServer IDB in all 64 compared ranges. The companion Clean Repack Data executable has SHA-256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`. [PE ranges and Data instructions](../reverse/ground-item-evidence.json)

## Drop selection

`CMonsterReal::Die` at `0x442360` sends the private S2C 64 kill notice, allots experience at `0x4423A2`, and invokes the configured drop pass at `0x4423D3`. The death-action S2C 61 follows at `0x4423FC`. In the neutral solo path, `AllotExp` at `0x43ECC0` records the contributor with the highest positive adjusted award at `0x43F06C` and can clear the owner at `0x43F18B` if the total award is too small. The drop pass resolves this runtime player ID at `0x437DD0` before visiting the ordinary groups. A fixture with a single level-two player, a level-one monster with base EXP 8, and zero starting player EXP yields a positive award of 6 without promotion. [Experience ownership](MONSTER_EXPERIENCE.md)

`Config\ItemGroup.txt` loads at `0x44C153`. The ordinary grammar uses a child `group` and an outer `itemgroup`. The named form and tuple order were recovered from the parser key table, `0x42FFB0`, and `0x430460`. These are new fixture values.

```text
(group (index 21) (item (1000 60008 0 1)))
(itemgroup (index 22) (group (1000 21)))
```

- `(item (threshold itemIndex prefix [count]) ...)` stores ordered child entries. Count defaults to 1 at `0x430187`. `(group (threshold childGroupIndex) ...)` stores ordered references to already registered child groups. An unresolved child resolves to null. Duplicate keys at either level are rejected at `0x4302B0` and `0x425B10`.
- An authored monster `(itemgroup 22 1)` supplies the outer ID and attempt count. The parser at `0x437455` uses arrays beginning at `+0x4C` and `+0x60` and increments the used count at `0x4374C4`. The first five pairs occupy disjoint words. The signed comparison at `0x43745B` admits used count five. In that case the ID write at `0x437488` replaces the first attempt count and the count write at `0x4374AE` replaces the used count before increment. The supplied configuration has five six-pair records. Each gives a sixth attempt count of 1, so iteration visits two pairs. The rebuild models the eleven shared words and accepts resolved used counts 0–6. Reads beyond those words remain open. Ordinary group attempts execute in definition order.
- `0x4305A0` rolls 1 through 1000 inclusive and chooses the first outer threshold greater than or equal to the roll. `0x430200` rolls independently over the same range and selects the first qualifying child entry. The parsers store the thresholds directly. No qualifying entry, a null selected reference, a nonpositive count, or a missing item produces no item.
- `0x437DFF–0x437E3E` doubles the attempt count once when event mask `0x01` or system mask `0x100` is set. The static branch is implemented. Original runtime coverage currently uses ordinary attempt counts.
- `0x426290` checks the requested template flags at `0x42634E`. The ordinary drop call supplies mask 0 at `0x437F1F`. The item factory separately checks the definition's country mask against `1 << serverCountry` at `0x425D1C`. Use the same country in the generated item and monster definitions as the process configuration. Use `(country 1)` for the existing country-one Main/Data fixtures.
- The original class keyword `general` maps to class 3 at `0x4AC259` and instantiates `0x42CF10`. Its set callback at `0x4268E0` forces count 1 for a nonstackable definition and preserves the chosen count for `plural 1`. The neutral General constructor leaves Info, prefix, and version zero. The version override is conditional on country 2 and a separate template field.

## Ground entity, notices, and clocks

`0x40B060` samples both pixel axes over the inclusive interval from 16 below to 16 above the monster's coordinate. It redraws the pair until both absolute offsets are at least 8. The drop is linked at the sampled tile `(x >> 5, y >> 5)` through `0x491360` on the monster's surface. The regular path requires a registered map cell there. A failed placement releases the object before any ground notice.

The item's scene ID is a dword assigned at `CBase +0x1C` through the common process counter at `0x402137`. Character and monster objects use that constructor too. The original also consumes counter values for definitions and other startup objects, so a process comparator should bind emitted IDs to their observed roles. The persistent IID field at item `+0x24` begins at zero. The separate database-seeded allocator at `0x4273B0` runs only when a fresh item receives an owned inventory slot in the scope here. A ground spawn requires no Data write.

Ground creation at `0x426D00` stores the surface, coordinates, and ownership key. It publishes S2C 54 at `0x426FD9`. The General item's visibility snapshot callback at `0x426980` sends the same frame to a viewer. The visibility removal callback at `0x426950` sends S2C 59. Broadcasts use the common tile rectangle with radius 25 inclusive and surface bounds clipped to `[0, 16384)`.

General vtable `0x4B7118` slot `+0x38` points at the zero-result collision predicate `0x48F1F0`. A ground item therefore participates in sight visits without obstructing a monster's sampled movement.

| Direction and opcode | Body format | Fields in order |
| --- | --- | --- |
| S2C 54 | `wdddd` | Definition index, scene ID, X, Y, count |
| S2C 59 | `d` | Scene ID |

Ground creation schedules a timer visit at 60 seconds and records a 180-second expiry at `0x426D37`. Timer 0 in `0x426640` rearms for 60 seconds while unsigned current tick is below the saved expiry. At an eligible visit at or after expiry it unlinks the item, broadcasts S2C 59, and retires the item with reason 11. For the transient generated item, zero persistent IID suppresses the DB3 branch at `0x426A6C`. Timer 1 at 120 seconds clears the temporary ownership and generated-drop marker and emits no notice. A successful pickup clears the ground expiry and surface fields, leaving later timer visits without a ground record to retire. The raw absolute-tick wrap behavior and thread interleavings have no process proof yet.

## Request, ownership, and inventory transfer

Decoded C2S 32 enters the case at `0x453B9E` through jump-table entry `0x4565A0`. The state gate is `(state & 9) == 8`. Its body is `ddd {sceneId, tileX, tileY}`. The client obtains tile X/Y by shifting the S2C 54 pixel coordinates right by five.

`0x4938A0` selects the supplied tile on the player's surface and holds the player's inventory lock and the tile write lock while it resolves the item. The lookup at `0x4965B0` checks the resident's item kind and exact scene ID. The Chebyshev distance from player to item must be at most 64 pixels. Unregistered or wrong tiles, missing or retired items, and greater distances produce no result in the ordinary branch. An owned solo item accepts its recorded runtime player ID. A nearby nonowner receives S2C 67 body `b {23}`. A zero owner key permits a nearby player to pick up the item. The separate party branch consults party membership and distribution.

For eligible solo pickup, the call at `0x4939A6` invokes common insertion with reason 12. It unlinks and clears ground state only when insertion returns success, then broadcasts S2C 59. Inventory notices and Data writes happen before the removal send. Repeating a successful pickup sees no resident. The stack search at `0x45D270` precedes the slot limit so a merge can succeed at 60 effective slots. A required new slot at that limit returns S2C 67 body `b {40}` and leaves the item on the ground. The effective count is total inventory rows minus the tracked exempt count.

The load loop calls virtual `+0xC4` at `0x457855` and adds to the counter at `player+0x450` when the predicate is true. `0x456738` subtracts that counter from the row count. The General and ordinary sword predicates return zero through `0x48E5A0`. The Quest class 4 slot at `0x4B730C` returns one through `0x48FC80`. Money class 5 returns true for the separate type hook `+0xA4` at `0x4B73CC` and false for its capacity hook at `0x4B73EC`. The type branch installs the wallet pointer at `0x4577A1` and skips the exempt counter update at `0x45784B`. The rebuilt inventory materializes General, ordinary swords and Money, all of which consume capacity.

| Operation | Owner notice | Data write |
| --- | --- | --- |
| Add a new neutral General row | S2C 7 `dwbdd {iid, index, prefix0, info, count}` at `0x426B7F` | DB6 `dwbddbbdb {iid, index, prefix0, info, count, maxEnd0, version, pid, reason12}` at `0x426BFE` |
| Merge into an owned matching General stack | S2C 9 `ddb {existingIid, newTotal, reason12}` at `0x42D73A` | DB8 `ddwdb {existingIid, pid, index, addedCount, reason12}` at `0x42D769` |

The General DB6 writer sets prefix and maximum endurance to zero explicitly. Data stores the same maximum value in maximum and current endurance. The S2C 7 payload is 15 bytes. The S2C 9 payload uses the resulting total, while DB8 carries the positive delta in its 15-byte payload. General stack compatibility compares template identity and Info masked by `0x88`. Country 2 additionally compares version. A generated ground stack consumes no IID when it merges. The transient source has no row for a companion delete.

Clean Repack Data parses DB6 and DB8 at `0x4110DE` and `0x4111BC`, inserts the owned row through `0x4140BF`, and applies the scalar quantity increment through `0x414235`. DB6 emits audit group 2 with reason 12. DB8 skips its group-4 audit for reason 12 when the absolute count delta is below 1000. The commands have no dedicated success reply. The durable acceptance check needs the exact SQL or reloaded row after the corresponding IID queue has drained.

The original queues the owner notice before submitting the one-way Data write, for both insertion and merging. Common insertion does not make pickup success depend on the Data writer's local return value. The rebuild follows that call order and retires the ground object after the transfer. The process fixtures verify each stream's bytes and the client removal sequence; they do not prove a fixed arrival order across separate sockets or original transport-failure behavior.

The General stack callback calls the shared positive-count helper at `0x42D709`. A sum above `0x7FFFFFFF` clamps the in-memory and client total to that limit, while the DB8 writer at `0x42D769` retains the requested positive delta. The source item still leaves the ground. A real SQL increment near the signed database limit and the corresponding original error behavior remain unverified.

## Acceptance scope

- Author a normal level-one monster at `(128,128)` in one registered cell, with neutral settings and `(itemgroup 22 1)`. Use a level-two solo player within range and an empty starting inventory except for any verified combat equipment. Capture the positive experience award, S2C 54, death action, and combat result in order. The drop lies at X/Y between 112 and 144 with each offset at least 8. Use the observed scene ID and tile in the C2S 32 request.
- Verify the nonstackable pickup once with exact S2C 7 and DB6 fields, then S2C 59 to the owner and a nearby observer. Verify one generated IID distinct in purpose from the scene ID, one owned inserted row, absence of a second write on duplicate request, and subsequent inventory reload. For a process differential compare the identity bindings and admissible random coordinates across the matching original and both rebuilt configurations.
- Repeat with `plural 1` and a child count greater than one. Use an existing neutral General stack of the same definition to verify the exact DB8 delta, owner notice total, preserved IID and extension fields, and absence of DB6. Keep the capacity, owner rejection, deadline, and duplicate checks independent of item selection RNG.
- Use the existing General inventory encoders and the Data-seeded IID allocator for ordinary pickups. Drive new and merged rows through the normal network entry points.

## Matching-original process comparison

The fingerprinted original and both standalone Win32 builds passed the country-one new-item, stack-merge, and later-viewer process cases. Each observed EXP 6 before S2C 54, followed by S2C 61 and the lethal result. The decoded drop identity and coordinates passed the original scatter bounds. A wrong tile and the same request from 80 or more pixels away stayed quiet. Loot spawn sent no DB command and a duplicate pickup was quiet after retirement. All three normalized frame contracts matched byte for byte.

The new-item case reported the exact neutral S2C 7 row, then DB6 for IID 13 with reason 12 and S2C 59 for the original scene ID. The stack case selected an authored quantity of 2 and changed IID 7 from 5 to 7. It emitted the exact S2C 9 total and DB8 delta with reason 12, with one S2C 59 and no insertion command. In the later-viewer case PID 5432 saw the unchanged S2C 54 at entry and received S2C 67 code 23 for a nearby early pickup. The owning PID 4321 then received the inventory row and both viewers received the same S2C 59. An output fence confirmed no observer inventory change, and the observer logged out with the exact original profile.

Run `Compare-Bootstrap.ps1 -VerifyMonsterLoot -CasePattern 'running-client-monster-loot-*'` with the Clean Repack reference and the two standalone Win32 executables. The fixed contracts clear individually validated runtime entity IDs and scatter coordinates. The full monitor captures retain actual values. These process cases use scripted Auth and Data peers and complete before the ground deadlines. The rebuilt native timer cases use injected ticks for owner release and expiration. [Archived original traces](../../tests/parity/traces/README.md#monster-loot)

## Native and sibling verification

Both Win32 native suites passed all thirteen groups. The ground cases covered a Money wallet consuming one of the sixty slots, merge at capacity, new-item refusal, movement and late sight, ownership release at 120 seconds, expiry visits and a 180-second deadline. Final focused runs also passed twelve deterministic outcomes from loaded group records, default and forced nonstackable counts, quiet zero-count and unselected attempts, and a saturated client total with the unchanged DB8 delta. The stack-limit case verifies removal and duplicate suppression without allocating a persistent IID.

Both Main configurations passed the disposable `Invoke-DataSessionTests.ps1 -VerifyGroundItems` fixture with Debug and Release AuthSvrT/DataSvrT pairs. Data persisted a fresh count-1 row, changed owned IID 5405 from five to seven, retained the other owner's stack, and performed one logout save with EXP 12. The fixture reloaded both items, checked the insertion audit and small-merge audit suppression, and restored the disposable catalog.

The full item audit requires exactly one insertion and one quantity update, with all persisted extension fields checked. It also rejects any item write or full property save for foreign PID 8107. The synthetic SQL table explicitly gives the eight extension columns omitted by DB6 neutral zero defaults. This fixture requirement does not establish the original deployment's SQL schema. The eight-option progression, equipment, Thunder, travel and ground matrix passed all four Main/sibling configuration combinations before the final enqueue-order and stack-limit correction. The focused ground matrix passed all four combinations again for the final code, and the nine matching-original loot executions passed again. The shared greeting, capacity, login, version and Thunder regression also passed all three process implementations.

## Supplied catalog load

The supplied `Config\ItemGroup.txt` has 632 child groups and 364 outer groups. The matching original and both standalone Win32 builds reached readiness and shut down with the catalog copied verbatim into their disposable startup-only fixtures. The source and all three copies had SHA-256 `4F4FB3BC4771AA9570BE09E1EEAE91636758B913BE194BD69ED38DA82C3ADF2A`. This exercises the full catalog grammar and registration. It leaves live selection of the catalog's other item classes open.

From the repository root, set `$originalRoot` to the original server directory and use the existing readiness fixture with the catalog as its one input substitution.

```powershell
$groundCatalogParityRoot = (Resolve-Path -LiteralPath './tests/parity').Path
$catalog = Join-Path $originalRoot 'Config\ItemGroup.txt'
$before = (Get-FileHash -LiteralPath $catalog -Algorithm SHA256).Hash
$groundCatalogInput = [IO.File]::ReadAllBytes($catalog)
$compare = Get-Content -Raw (Join-Path $groundCatalogParityRoot 'Compare-Bootstrap.ps1')
$compare = $compare.Replace('$PSScriptRoot', '$groundCatalogParityRoot')
$anchor = '$selectedCases ='
if (!$compare.Contains($anchor)) { throw 'Bootstrap case selection anchor missing' }
$caseInput = '$cases["startup-ready-shutdown"].Files["Config\ItemGroup.txt"] = $groundCatalogInput'
$compare = $compare.Replace($anchor, $caseInput + [Environment]::NewLine + $anchor)
& ([scriptblock]::Create($compare)) -Reference (Join-Path $originalRoot 'MainServer - 3.exe') `
    -DebugExecutable './bin/Win32/Debug/MainSvrT.exe' -ReleaseExecutable './bin/Win32/Release/MainSvrT.exe' `
    -CasePattern 'startup-ready-shutdown'
if ((Get-FileHash -LiteralPath $catalog -Algorithm SHA256).Hash -ne $before) { throw 'Source catalog changed' }
```

Party distribution, Money spawns, Quest pickup, other item classes, buff effects, event-enabled runtime comparisons, player-origin drops, special map notices and original wall-clock owner release and expiration remain open. Equal positive awards from two solo contributors also remain unresolved: original `0x43D2FD` keys the damage collection by player pointer, its comparator at `0x48D9EF` orders pointers, and the strict greater-than winner test at `0x43F056` retains that first equal award. The rebuilt contribution collection orders runtime IDs, so the selected owner can differ on a tie. The verified process cases have one contributor.
