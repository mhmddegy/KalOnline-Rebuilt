# Normal player attacks against a generated monster

The Clean Repack Main PE, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`, agrees with the active IDB across the attack dispatch, damage calculations, creature vtables, equipment load path and retirement routines below. These are static findings. The fixture uses generated weapon and monster records.

## Entered request and equipped weapon

`CPlayer::Process` subtracts 11 from the decoded opcode at `0x452EEE`. Jump table case 4, at `0x45320C`, therefore handles C2S 15. It tests `(state & 9) == 8`, reads `bd {kind, targetId}` at `0x453237`, and calls `CPlayer::Attack` at `0x453284`. Kind 1 selects a monster by its announced world ID. `CMonster::FindMonster` at `0x43A240` looks up that ID and takes a temporary reference under the registry lock.

The entry path sets general state `0x2000` and an action timestamp at `0x458494–0x4584A7`. The entered attack dispatch clears that state and updates the timestamp at `0x45325E–0x45326F`. `CChar::SubGState` at `0x40AC20` changes the flag without a packet. The attack routine at `0x45C740` requires a normal attacker, general state bit `0x4` clear, and weapon wear-state bit 0 set. It also checks `CanAttack`, matching map IDs, and a normal target. On a neutral surface, `CanAttack` accepts a monster when the relevant state masks are clear and the target tile has no guild-war attribute `0x100000`. Normal character state includes positive HP and no deletion flag at `0x40B280`. The fixture uses a nearby monster, a positive equipped attack interval, and paced inputs.

For this attack, first recover loading an already-equipped one-hand weapon. `CPlayer::_Create` at `0x457ED0` walks the inventory under its item lock. It calls each item's `SetWearState` at `0x457FBC` before serializing it into the inventory snapshot. `CItemWeapon::SetWearState` at `0x427AA0` requires Info mask `0x01`, an allowed wearer class and level, and an empty weapon slot. It then sets weapon wear-state bit 0, the weapon appearance index, and attack range, and applies its specs at `0x427B5E`. The rebuilt inventory loader supports the ordinary one-hand sword profile used by this fixture.

A test-only one-hand sword can use the following definition. The fixture provides language name 2 and a permitted country. The class limit defaults to any class and the minimum wearer level defaults to zero at `0x41D409–0x41D413`.

```text
(item (name 2) (index 60002) (class weapon sword) (range 1)
      (specialty (aspeed 1000)) (country 1))
```

The selected weapon row has quantity one, Info `0x01`, prefix zero, maximum and current endurance 100, and neutral remaining extension bytes. The DB row begins with the definition word and IID. The original client row writes the IID before the definition word, then Prefix, Info, quantity and 11 extension bytes at `0x4275E0–0x4277BC`. The extension order is MaxEnd, CurEnd, Version, XAttack, XMagic, XDefense, XHit, XDodge, Protect, upgrade level and upgrade rate. The specialty parser constructs attack speed property 17 at `0x41E4C1`. Applying the configured speed produces client `06 00 45 11 E8 03` at `0x45ABF9` before the inventory snapshot. This fixture avoids other weapon specs, prefixes, and item effects. Player creation uses the equipped appearance word. Ineligible persisted wear clears Info mask `0x01` and sends the Data put-off request at `0x427B7B`. The duplicate-wear correction has a separate persistence fixture. Manual equip and unequip remain open. [Persisted inventory format](CHARACTER_INVENTORY.md)

## Normal hit, miss and action clock

After eligibility and timing checks, the attacker turns toward the target at `0x45C887`. The race-6 target's block slot at `0x4B8334` returns zero. `CChar::CheckHit` at `0x43DA00` takes the attacker hit value minus the target dodge, applies the signed level-difference revision from `0x4D8130`, and clamps the sum to `[-41, 41]` for the ordinary no-modifier path. The table at `0x4D82C8` gives the positive rate, or its complement for a negative sum. The hit succeeds when the rate is at least `Random(1, 100)`. A miss has no HP effect and reports attack-result damage values and flags of zero.

`GetAttack` at `0x43D970` draws inclusively from minimum through maximum attack. For damage, `CChar::GetFinalDamage` at `0x43AD50` applies the signed level correction from `0x4D8398`, subtracts the target defense, and deducts absorption from a positive remainder. With equal levels, neutral stats and no modifiers, the race-6 target uses zero level adjustment, defense and absorption. The attack interval is fully elapsed in the fixture, so the ordinary paced swing uses the full rolled attack. Race 6 clears secondary damage at `0x44103C`. Its damage routine adds any fatal bonus at `0x4410FB` and clamps the reported HP loss to current HP at `0x44110B–0x441129`. The fatal check at `0x43EAC0` still draws from 1 through 100 when the normal fatal chance is zero.

`CPlayer::Attack` broadcasts the result around the attacker at `0x45CBDA`. Client opcode 62 uses `ddwwb {attackerId, targetId, hpLoss, secondaryDamage, flags}`. Flag bits 0, 1 and 2 represent damage applied, fatal hit and block. In the fixture an ordinary hit sets flag byte 1. It emits no separate monster HP packet.

The instruction sequence distinguishes effective and full attack speed. `0x45C80B–0x45C824` compares the current tick and next action as unsigned and subtracts the remaining time from the effective interval. `0x45C84F–0x45C858` writes the current tick plus the full interval as the next action. `0x45C933–0x45C939` multiplies the attack by the effective interval with a low-dword result, zeroes the high dword and divides by the full interval. The effective value scales the damage when a swing follows an earlier one before the full interval elapses.

`CChar::SetDirection` at `0x40B180` scales a nonzero vector so its largest magnitude is at most 127. It packs X into the high byte and Y into the low byte. In the generated fight, an eastward delta of `(32, 0)` leaves the attacker facing `0x2000` in later appearances.

## Death, registry removal and generation

The race-6 damage routine subtracts reported HP loss at `0x44113C`. On lethal damage it sets HP to zero and broadcasts client opcode 61 with `db {monsterId, 9}` around the monster at `0x44116F`. It then calls `CBase::Delete` at `0x441182`. The deletion flag is set atomically and the first caller invokes the virtual `OnDelete` synchronously at `0x4117A0`.

`CMonster::OnDelete` at `0x43A3F0` clears the target, invokes the virtual remove method, and removes the object from its tile at `0x43A435`. The race-6 remove slot at `0x4B8368` resolves to `CMonster::Remove` at `0x43A6B0`. That method erases the world-ID entry under the registry lock. The attack's temporary reference stays valid through the resulting opcode-62 broadcast at `0x45CBDA` and is released at `0x45CBEF`. An observer in sight of both actors receives the death action first and the attack result second.

Race-6 deletion does not send opcode 56. Opcode 56 reports a visible creature leaving a viewer's sight. After death the creature is absent from future lookups and scene scans. The base remove method does not decrement the generator area's live count, so a one-of-one race-6 area stays full after this death and does not replenish. This path produces no reward, loot or persistence write.

Ordinary race-1 AI 1 or 2 takes the separate real-creature damage path at `0x43ABB0`. It tracks hostility and reactions, and lethal damage executes the reward, drop, buff and death action calls in `CMonsterReal::Die` at `0x442360`. It then deletes the creature at `0x43AD11`. `CMonsterReal::Remove` decrements the generator area at `0x43D04A`, allowing a later due generator cycle to refill it. These are distinct ownership paths. The first direct attack fixture only needs the inactive race-6 subtype. [Monster generation and scene packets](MONSTER_GENERATION.md)

## Native fixture

Load a level-one class-zero character with Strength 60, Dexterity 5 and positive HP, the generated weapon above, and no other combat modifiers. Spawn a level-one race-6 creature with configured HP 25 on a clear tile within sight. Capture both world IDs from scene traffic. Verify the ASpeed notice, exact weapon row, and the appearance word before testing the attacks. Retain a second observer in sight of both actors for the broadcast sequence.

For this profile the hit amount is 16, giving a 66 percent rate, and the physical attack range is 20 through 32. The original range function takes an unsigned remainder at `0x406E2B`. The first six draws of server random seed 3 after its ordinary warm-up give a hit roll of 30, attack 20 and fatal roll 45, then hit roll 22, attack 24 and fatal roll 82. A deterministic component fixture can supply that sequence at the attack boundary. Entry and other runtime services may consume earlier draws in an unmodified server run.

1. Send decoded `08 00 0F 01` followed by the monster ID as a dword. The successful first attack sends `10 00 3E`, both actor IDs in attacker-then-target order, then `14 00 00 00 01`. The monster remains registered with 5 HP.
2. After the configured attack interval, send the same request. Expect `08 00 3D`, the monster ID and `09`, followed by the attack frame with `05 00 00 00 01`. The reported loss reflects the remaining HP. The death sequence includes no opcode 56.
3. Check that the retired ID stays quiet on a later ordinary attack and that a fresh viewer sees no resident at that location. Advance the generator through a due callback and verify that the race-6 area does not replenish. Verify no combat persistence or reward output.
4. Seed a miss and send a quietly rejected unarmed request. Verify that the second viewer still observes the original monster HP.

## Rebuilt verification and limits

Debug and Release Win32 passed the two-client scripted fight through normal login, load, entry and session dispatch. The fixture compared the full frames for unarmed silence, a seeded miss, loss of 20 HP, and lethal loss clamped to 5 HP. It checked death before the attack result on both sockets, silence for the retired ID, fresh scene absence and no replenishment or combat persistence. Component tests covered the roll order, signed level corrections, damage adjustments and early timing.

The implemented lane supports neutral, visible, stationary race-6 monsters on the attacker's surface. The visibility gate bounds this implementation to the ordinary observed fixture geometry. Original behavior at greater distances, level differences outside the supported range of −99 through 99, unsupported attack intervals and modifiers, race-1 retaliation and rewards, PvP and durability remain open.

## Matching-original runtime

The hash-checked Clean Repack original and both standalone Win32 rebuilds passed `running-client-inactive-combat` with scripted loopback Auth and Data peers. A generated level-50 character entered with its persisted sword, then hit an inactive monster with 7 HP. The comparison normalized process-local IDs in the monster, death and attack frames. All three runs matched the equipped inventory, speed notice, monster appearance, death action before the clamped loss-7 result, and subsequent silence from the retired target and Data peer. The fixture accepts an exact ordinary miss during paced attempts and records the actual sequence. The normalized contract SHA-256 was `0B7DC321800E4C0029399DD69C767F9FC491C2502AD5E29BE1394A78CA582E60` for all three runs.

The standalone original, Debug and Release later passed the same comparison with the exact 57-byte S2C 66 property snapshot included after inventory. The expanded normalized contract SHA-256 was `124E27419AC37CABC8A237D367895D72829826D63EFC2C5174AAFE337BAC58F0` on all three. A further comparison restored the loaded-player S2C 69 selectors 7 and 8, verified repeated HP and MP periods before entry, and checked the recovered values in the ordinary logout save on all three executables. [Loaded-player recovery](ENTRY_VITALS.md)
