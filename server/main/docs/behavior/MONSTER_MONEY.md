# Ordinary monster money drops and wallet pickup

The Clean Repack Main executable with SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4` matches the active IDB in all 40 compared ranges. The Money process cases below use the previously exercised General-item kill, ownership, and ground flow. [PE evidence](../reverse/monster-money-evidence.json) · [Ground items](GROUND_ITEMS.md)

## Configured selection and amount

`Config\ItemGroup.txt` uses `(money (threshold amount) ...)` inside a child `group`. The parser dispatch at `0x42FFB0` recognizes token 52 for that property. At `0x430017` it passes fixed index 31 into the tuple initializer. The first integer is the threshold, the second is the quantity, and the initialized prefix is zero. The record appends through `0x430084` to the same ordered entries as `item`.

The outer picker at `0x4305A0` and child picker at `0x430200` each roll 1 through 1000 inclusive. Each selects the first threshold at least as large as its roll. The child picker copies the selected amount directly at `0x4302A1`. The neutral path makes no independent amount roll.

The factory discards a selected nonpositive count and checks index 31 against the ordinary item template registry. The country gate at `0x425D1C` tests the definition's country mask. The keyword `money` sets class 5 at `0x4AC299`, selecting the constructor at `0x42D8D0`. Its set callback is shared at `0x4268E0`. The template needs `plural 1` to preserve a count greater than one. The ordinary generated instance starts with zero Info, prefix, and persistent IID.

## Spawn, ownership, and modifiers

The Money drop runs within the same death sequence and positive-EXP owner selection as the General drop. `0x437D70` resolves the solo runtime owner and `0x437C30` selects, scatters and links the item. The Money vtable dispatch at `0x4B73A4` calls `0x42DD20`, which copies the surface and point and publishes S2C 54 `wdddd {31, sceneId, x, y, quantity}` at `0x42DEFE`. The shared later-viewer callback at `0x426980` sends the same view. An ordinary generated Money item has no DB row at spawn.

Money retains the solo owner's runtime ID for 120 seconds. It uses the common timer callback at `0x426640`, with one-minute lifetime visits and a nominal 180-second ground expiry. Both expiry and successful pickup send S2C 59 using the scene ID. Original timer delivery and tick-wrap behavior still need a process observation.

The following branches modify a neutral observed amount or number of drops.

- When system mask `0x0100` is active at parse time, `0x430056` multiplies the authored amount by five. On the death path the same system mask, or event mask `0x00000001`, doubles ordinary group attempts at `0x437E38`. A later event flag change affects the number of attempts directly. Amount scaling is in the config parser.
- For a non-party drop, Money resolves the solo owner again at `0x42DE1B`. Extended-state mask `0x4` or `0x1` sets a single 20 percent bonus. The signed integer division at `0x42DE91` truncates the extra amount before adding it to the ground count. That final count is the one shown and then picked up. The party form skips this owner check.
- For an ordinary race with configured special owner flags, `0x437D70` can select a bonus tier with a separate 1–10000 roll. The Money type trait at `0x4B73CC` allows `0x437CBB` to apply the selected one-time multiplier. Tiers 1–4 are 2, 10, 50, and 300 at `0x4D62D8`. The killer's separate optional extra-drop path can start another pass with a required template mask at `0x437F85`. These modifier branches fall outside the neutral fixture.
- No guild levy call appears on this ordinary drop and pickup route. The separate `CGuild::TaxLevy` routine at `0x417F10` withdraws accumulated treasury through DB27 and constructs a Money item using reason 31. The Money item's generated-source marker does update a distinct player counter during pickup, at `0x42DA05` for a fresh wallet or `0x42E59B` on a merge. These accounting paths have separate callers and do not change the neutral wallet write. The process-wide currency statistic at `0x4E2014` also increases on new Money insertion and on the reason-12 credit. It appears in the original administration display and DB74 reporting.

## C2S 32 and the inventory slot test

The request remains C2S 32 `ddd {sceneId, tileX, tileY}`. Opening a registered surface tile, the 64-pixel Chebyshev bound, temporary ownership, S2C 67 code 23 for a nearby nonowner, and successful ground unlink follow `0x4938A0`. The available solo transfer uses common inventory insertion with reason 12 at `0x4939A6`.

The original counts a Money row toward inventory capacity. In the item-load routine `0x45778A` calls virtual slot `+0xA4`. Money returns true through `0x48FC80`, stores the wallet at player `+0x448`, then jumps at `0x45784B` past the exemption path. That path calls `+0xC4` at `0x457855` and increments player `+0x450` only for true. Money's own `+0xC4` at `0x4B73EC` points to the false-return routine `0x48E5A0`. The effective count subtracts the tracked exemption at `0x456738`. Fresh Money insertion at `0x42DA34` sets the wallet without changing the exemption.

`0x45DE10` searches for a matching stack before enforcing the 60 effective-slot limit. The Money compatibility callback at `0x42D900` compares the template pointer, without comparing Info or version. An existing matching wallet can merge at 60 effective slots. If the inventory already has 60 effective rows and there is no compatible wallet, the new wallet would need another slot. Reason 12 is outside the capacity bypass reasons, so S2C 67 code 40 leaves the Money on the ground in that case.

## Wallet notices and durable effects

| Transfer | Client notice | Data command |
| --- | --- | --- |
| First wallet | S2C 7 `dwbdd {iid,31,prefix0,info0,count}` at `0x42DA70` | DB6 `dwbddbbdb {iid,31,prefix0,info0,count,maxEnd0,version0,pid,12}` at `0x42DAEA` |
| Credit an existing wallet | S2C 9 `ddb {existingIid,newTotal,12}` at `0x42DC0F` | DB8 `ddwdb {existingIid,pid,31,delta,12}` at `0x42DC3E` |

The fresh wallet receives an IID from the database-seeded allocator after the slot check and sets the player's wallet reference before emitting the notice. Money writes zero version and endurance in DB6. Existing-wallet credit preserves its IID and metadata, and retires the transient scene item without a DB6 or companion deletion. The subsequent S2C 59 identifies the ground scene ID. The ordinary positive wallet sum uses the signed 32-bit limit in `0x42CF40`; that routine clamps the in-memory total while the DB8 writer uses the requested delta. Large-count settlement is outside the neutral slice.

Clean Repack Data uses the same DB6 insert and DB8 delta as for General items. It records group 2 with reason 12 for a new row. It suppresses the group-4 audit for a reason-12 increment below 1000. The writers have no dedicated success acknowledgment. A disposable SQL check should fence the item IID queue and compare the exact owned row and readback. [Data PE evidence](../reverse/ground-item-evidence.json)

## Authored process fixture

Use country 1, neutral system/event flags and the same solitary level-two player, level-one monster with base EXP 8, isolated spawn at `(128,128)`, and one-hit sword as the existing General fixture. No owner flags should select a multiplier. Give the monster `(itemgroup 22 1)`. The following config is synthetic.

```text
(group (index 21) (money (1000 37)))
(itemgroup (index 22) (group (1000 21)))
(item (name 3) (index 31) (class money etc) (plural 1) (country 1))
```

Use the first two lines in `ItemGroup.txt` and the last in `InitItem.txt`. Expect the kill notice, EXP6, exact S2C 54 index 31/count 37, death, and attack result. Bind the received scene ID and computed tile to C2S 32. Check S2C 7 and DB6 with generated IID 13 when the scripted Data seed is 12. On a second run seed an owned IID 7 wallet with count 100. Expect S2C 9 total 137 and DB8 delta 37 with reason 12. Both cases finish with S2C 59 and a quiet duplicate request. Exact logout and owned SQL/readback complete the acceptance check. A dedicated capacity fixture can check a first wallet at 59 effective rows, denial at 60, and a preexisting wallet merge at 60.

## Matching-original process comparison

The fingerprinted original and both standalone Win32 builds passed the country-one new-wallet, existing-wallet, and later-viewer cases. In each, the kill notice and six-point EXP award preceded the index-31 ground spawn with quantity 37. Wrong-tile and out-of-range pickup requests stayed quiet. The ground spawn produced no database write.

The new-wallet case produced S2C 7 and DB6 for IID 13. The stack case produced S2C 9 total 137 and DB8 delta 37 on IID 7. Both DB writes carried reason 12. The later viewer received the identical S2C 54 when entering after the drop and S2C 67 code 23 on a nearby pickup attempt. The owner then picked up the Money and both clients received the same S2C 59. A repeat request stayed quiet. Both fixture characters sent their complete expected logout properties.

The startup system-mask case uses `System = "8"` and a matching Data mask `0x0100`. All three executables awarded 12 EXP and spawned two distinct 185-unit drops before the death action. Picking up the first produced one exact DB6 row for 185 and left the second ground item unclaimed. This exercises both parse-time amount scaling and doubled attempts.

The optional status cases captured the currency change as signed value 37 in all three executables, after either first-wallet creation or the increase from 100 to 137. The loaded 100-unit balance did not contribute to the counter.

Run `Compare-Bootstrap.ps1 -VerifyMonsterMoney -IncludeMoneyStatus -CasePattern 'running-client-monster-money-*'` with the matching original and the two Win32 builds. Add `-ReferenceOnly` to capture the original alone. The six normalized contracts matched after clearing each verified process-local ID and the validated random scatter coordinates. These tests use scripted peers and finish before the ground item deadlines. [Archived original traces](../../tests/parity/traces/README.md#monster-money)

## Rebuilt and durable verification

Standard Debug and Release Win32 solution builds passed, producing the application and test executables, PDBs and MAPs. All fourteen native groups passed in both configurations. `MAINSVRT_TEST_MONSTER_MONEY=1` drives first-wallet insertion at59 rows, merge at60, refusal without a wallet at60, Money compatibility despite differing Info and version, ownership and sight, and the shared owner-release and expiry clocks. It checks that ground and loaded wallet balances do not affect currency change, and that successive37-unit pickups add exactly74. These clock checks use injected ticks; original wall-clock expiration remains unverified.

`Invoke-DataSessionTests.ps1 -VerifyMonsterMoney` uses account9027/PID8108 with a sword and no initial wallet. Two ordinary kills create and credit one index31 wallet to74 and leave EXP12. The harness fences the dynamic IID queue before reloading the owned rows and foreign PID8109's unchanged count91 wallet. SQL triggers require exactly one wallet insertion with count37, one update37-to74 on that same IID, and one full owned save. Every item extension field is checked, as are the foreign sword, skills, vitals and position. The small reason12 DB8 audit stays suppressed; one group2 insertion audit remains. The fixture restores its rows before the complete catalog comparison.

Both Main configurations passed with Debug and Release AuthSvrT/DataSvrT pairs, giving four configuration combinations. The same runs included General pickups, Thunder, ordinary postage, seller-proceeds creation and merging, and both payable-claim forms. The SQL and Auth audits passed and every catalog returned to baseline. Native and build transcripts are retained under the printed validation directory with configuration labels. The existing General process regression also passed all nine original/rebuild executions after the shared fixture changes.

Linked mentor payments, marker2 settlement, owner extended-state bonuses, rare multiplier tiers, party distribution, player-origin drops, other Money template layouts, negative loaded quantities, and the original wall-clock timers remain unresolved. Original `0x4577A1–0x457844` repairs a negative loaded wallet to1 with DB8 reason54; `0x42DB42` has a separate corrective branch during later amount mutation. The rebuild's normal positive-count path does not yet reproduce either invalid-row correction. The administrative `/money` command and hourly census are separate open consumers of the implemented currency statistic. [Currency evidence and scope](CURRENCY_ACCOUNTING.md)
