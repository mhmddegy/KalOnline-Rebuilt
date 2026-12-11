# Persisted character inventory

DataSvrT writes opcode 4 with the request ID and load outcome at offsets 3 and 7. For an ordinary successful load, the profile body begins at offset 8. The name terminator precedes the 52-byte fixed profile suffix. A one-byte skill count and its two-byte skill rows come next. The following one-byte inventory count has up to 72 rows from the equipped and unequipped inventory query. A separate one-byte storage count has up to 100 rows in the same format. These writes are in the sibling DataSvrT source `src/DBSvrT/net/DBSocket.cpp` at `LoadPlayer` and `AppendItemRow`.

## Persisted row

Each DB row occupies 26 bytes. Main reads its index in `CItem::CreateItem` at `0x426082`. The base initializer at `0x426810` and the weapon initializer at `0x4277C0` consume the 24 remaining bytes. The storage loop advances by all 26 bytes at `0x45792A`.

| Offset | Width | Field |
| --- | --- | --- |
| 0 | 2 | Item definition index |
| 2 | 4 | Item instance ID (IID) |
| 6 | 1 | Prefix |
| 7 | 4 | Info flags |
| 11 | 4 | Quantity |
| 15 | 1 | Maximum endurance |
| 16 | 1 | Current endurance |
| 17 | 1 | Version |
| 18 | 1 | Extra attack |
| 19 | 1 | Extra magic |
| 20 | 1 | Extra defense |
| 21 | 1 | Extra hit |
| 22 | 1 | Extra dodge |
| 23 | 1 | Protection |
| 24 | 1 | Upgrade level |
| 25 | 1 | Upgrade rate |

Multibyte values are little-endian. Info bit `0x10` distinguishes storage in the sibling SQL queries.

## Item registry and client delivery

`CInitItem::Set` resolves the name through the language map at `0x41D734`, reads the index at `0x41D7AA`, looks up the two class keys at `0x41D7D4` and `0x41D7F9`, and builds the country mask at `0x41DB8F`. The item record is registered at `0x41DCF2`. Inventory load resolves each index at `0x426090`. An unknown index logs the diagnostic at `0x4260A6`, advances over the remaining bytes at `0x4260B9`, and contributes no inventory item. A definition also needs to allow the current country at `0x425D1C`.

The character inserts resolved inventory items under their IID at `0x45D0F6–0x45D109`. The ordered tree compares signed 32-bit IIDs at `0x418701–0x418703`. Its insertion path returns an unsuccessful result for a duplicate key at `0x445F7C`. The character releases the rejected item and leaves the first registration in place.

`CPlayer::_Create` requires a registered surface and a successful player registration at `0x457EEE–0x457F26`. It begins client opcode 4 at `0x457F3E`, writes the one-byte inventory count at `0x45800F`, and serializes existing items in IID order using the virtual call at `0x457FD9`.

General items use the base serializer at `0x426750`. Each client row is 15 bytes, ordered as a four-byte IID, two-byte index, one-byte prefix, four-byte Info, and four-byte quantity. The general item vtable at `0x4B7118` routes the wear-state slot to the no-op at `0x4021A0`. Weapon output at `0x4275E0` appends all 11 extension bytes. Defense output at `0x42A3C0` appends nine extension bytes and two zero bytes. The initial verification scope covers the general serializer.

## Persisted one-hand swords

The rebuilt inventory can mix 15-byte General rows and 26-byte one-hand sword rows in signed IID order. The sword keeps the persisted extension bytes. The extra attack, magic and hit fields are cleared above 20, extra defense above 10 and extra dodge above 1, following the original initializer at `0x427966–0x427A2E`. Precise diagnostics for those corrections remain open.

During ordinary character activation, the first eligible sword with Info bit 0 set occupies the weapon slot. Later conflicting or ineligible sword rows clear that bit and queue the original DB opcode 5 with their IID. The equipped index occupies the first word of the 14-byte equipment appearance block in player creation.

The original `CInitItem::ApplySpec` iteration at `0x41ED83–0x41EDD1` applies supported definition bonuses in Hit, Attack, Magic and attack-speed order, independent of the authoring order. `CItemWeapon::ApplySpec` at `0x427E70` then applies persisted extra attack, magic and hit in that order. The property updates precede the inventory packet. Only swords whose configured specialties are supported enter this inventory path. Prefix effects, other weapon classes and unsupported specialties remain open. Manual supported one-hand swords are covered by [manual equipment](MANUAL_SWORD_EQUIPMENT.md).

Both Win32 component suites verified the exact equipped sword row, attack-speed notice before inventory, self appearance, normal entry and logout with a generated level-one character. Matching-original runtime comparison remains open. [Combat prerequisite](MONSTER_COMBAT.md#entered-request-and-equipped-weapon)

Each Main Win32 harness also ran with rebuilt Debug and Release AuthSvrT and DataSvrT. The load returned two exact sword rows with the first equipped, sent one attack-speed notice and showed that sword in the scene. A disposable SQL trigger recorded one DB5 update clearing the duplicate sword's wear bit. Character reload and SQL readback preserved both owned rows, all item extensions and a separate owner's sword. The runner restored all fixture rows after each run.

## General item metadata

`CInitItem` initializes its plural field at offset `0x5C` to zero at `0x41D3FF`. `CInitItem::Set` reads the `plural` integer at `0x41D8F1` and stores it at `0x41D8FC`. The General item constructor at `0x42CF10` retains the definition. Any nonzero configured value takes the stacked quantity path at `0x42D6EF`. The base DB initializer saves the persisted version byte at item offset `0x54` at `0x4268B3`. General client rows keep the same 15-byte layout when either field is populated. [Inventory quantity writes](INVENTORY_QUANTITY_WRITES.md)

The confirmed Main PE and active IDB match at `0x41D380–0x41D4F1`, `0x41D6D0–0x41DBE4`, `0x426060–0x426103`, `0x426810–0x4268D9`, `0x42CF10–0x42CF39`, and `0x42D6E0–0x42D856`.

## Ordinary HP refresh item use

The entered-session branch of `CPlayer::Process` decodes client opcode `33` at `0x453CE4`–`0x453D28` and reads an IID dword. `CPlayer::UseItem` at `0x45DD00` checks trade state and resolves that IID in the character's inventory before calling the item. `CItemGeneral::Use` at `0x42CFB0` calls `CInitItem::Use` at `0x41EE50` and consumes one item with reason `9` after the configured specialty succeeds.

`CInitItem::Set` dispatches `specialty` at `0x41D9E0`. The nested form `(specialty (refresh hp 100))` resolves the `hp` property at `0x41E62A` and reads the amount at `0x41E64C`. `CSpecRefresh::Use` at `0x41FE40` gates on `CChar::IsNormal` at `0x40B280`. That check requires positive HP, a character that is still live, general state clear of `0x23`, and movement state clear of `0x80000`. The additive current-HP property is `7`. The property branch writes client `69` with `{7, newHP}` in `bw` order at `0x45903B` before the quantity notice on client `9`. The ordinary stack decrement and last-unit deletion use the same Data frames as the recovered inventory quantity encoder.

The confirmed Clean Repack Main PE and active IDB match in the dispatch, use, parser, refresh, eligibility, HP update and item write ranges. A fixture can register a two-unit General stack with the specialty above and seed a level-one, class-zero character with health stat one and current HP 10. The expected HP is 110 after the first use and the unequipped maximum of 132 after the second. Verify the exact client and Data frames, quiet unknown and exhausted IIDs, quiet use with no configured specialty, and HP in the normal logout save. Equipment, cooldowns and other specialties require their own implementation and checks.

The item class key initializer registers `refresh` at `0x4AC451`–`0x4AC478`. General item construction at `0x425D89` accepts that subtype. An eligible use at full HP still reaches the property notice and consumes one unit. The original HP property hook at `0x45FEB0` sends party members, including the healer, client opcode `85` from `0x44E610` in `dbdd` order `{runtimeID, 7, currentHP, maxHP}`. Main shares the unequipped maximum HP calculation between the property update and party snapshot codecs. It queues persistence before changing its cached inventory and HP, so a local queue failure leaves both unchanged.

Both Win32 component suites verified the exact HP and quantity notices, the reason-9 decrement and versioned deletion, and the HP value in the logout save. Invalid, pre-entry, unsupported, and exhausted item use stayed quiet. All four rebuilt sibling pairings verified the two inventory mutations and persisted HP 132 in disposable SQL. The party property notice is mapped and implemented with the existing party broadcaster. Direct exercise of that notice, additional original normal-state flags, and matching-original runtime comparison remain open. [Main fixture](../../tests/unit/README.md#live-datasvrt-fixture)

## Ordinary MP refresh item use

The General specialty `(specialty (refresh mp 100))` uses the same entered opcode `33`, owned IID, level and positive-HP checks as HP refresh. The original key initializer associates `mp` with current-MP property `8` at `0x4AC711`–`0x4AC73C`. The additive branch at `0x459064` stores current MP plus the configured amount and clamps it to `CChar::GetMaxMP` at `0x459082`. A normal character can refresh from zero MP. A successful use at maximum MP still consumes one unit.

`CChar::ReviseProperty` adds `8 * level + 140` at `0x40AE5D`. `CPlayer::ReviseProperty` adds `wisdom + 2 * wisdom * wisdom / divisor`, with integer division and class divisors `13, 10, 12` at `0x4D6A1C`. `CChar::GetMaxMP` at `0x43AF90` adds flat and percentage modifiers to that base when present. The rebuild uses the unequipped base for the supported profile.

Main writes client opcode `69` in `bw` order with `{8, currentMP}` at `0x45911B`, then returns to the ordinary reason-9 item-consumption path. The MP branch sends a local property notice and uses no party property update. The same stack decrement or versioned last-unit deletion persists inventory. The existing character save carries the updated MP.

The matching Clean Repack PE and active IDB agree at `0x40AE20`–`0x40AE62`, `0x451D20`–`0x451D96`, `0x4D6A1C`–`0x4D6A27`, `0x4AC711`–`0x4AC73C`, `0x43AF90`–`0x43AFC2`, and `0x459052`–`0x459127`. Both Win32 component suites verified a generated level-one character with wisdom one and MP 10. Its two uses yield 110 and 149, and each exact property notice precedes the quantity notice. The tests also check both Data writes, the entered gate, reuse after depletion and the final save with both refreshed values.

All four rebuilt sibling pairings passed `-VerifyMpRefresh` alongside HP refresh and the full priced sale. Both Main harnesses also passed the MP fixture independently against Release AuthSvrT and DataSvrT. SQL recorded the owned stack decrement, last-unit deletion and saved MP 149. Other characters' properties and unrelated fixture rows were preserved. Equipped and derived MP, additional original normal-state flags, party runtime observations and matching-original runtime comparison remain open. [Main fixture](../../tests/unit/README.md#live-datasvrt-fixture)

## Neutral fixture

The disposable fixture uses a synthetic registered surface and this `InitItem.txt` record with language key 1 and country 1.

```text
(item (name 1) (index 40001) (class general etc) (plural 1) (country 1))
```

The visible inventory fixture uses a unique positive IID, zero prefix and Info flags, quantity one, and version 197 with all other extension bytes zero. Account storage has a separate row with distinct field values. The harness checks the exact initial inventory snapshot before the loaded-session acknowledgment and checks that the SQL rows stay unchanged. A focused check reads the model directly and verifies version retention and both configured and default stacking values. [Account storage](ACCOUNT_STORAGE.md)

Both synthetic runs also passed signed IID ordering, retention of the first duplicate, omission of missing and country-excluded definitions, and selection retry after a truncated persisted row. The rebuild rejects equipped rows and registered definitions outside the supported General class. Original missing-definition diagnostics, localized name resolution, additional item use forms, equipment, storage operations, derived item properties, and matching-original runtime verification remain open.
