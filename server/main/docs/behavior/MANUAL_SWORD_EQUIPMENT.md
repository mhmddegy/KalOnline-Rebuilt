# Manual equip and unequip for a one-hand sword

The Clean Repack Main PE, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`, agrees with the active IDB across the entered dispatch, both player inventory wrappers, both ordinary weapon handlers, the property update calls and the sight broadcast. These are static observations.

## Requests and eligibility

`CPlayer::Process` subtracts 11 from the decoded opcode. Jump-table target 65 at `0x453C52` is C2S 65 and target 66 at `0x453C9B` is C2S 66. The jump table at `0x45654C` indexes the opcode minus 11. Its entries for original opcodes 65 and 66 point to these two targets. Both require `(state & 9) == 8` and read a dword IID using `ScanPacket("d")`. The equip wrapper is `CPlayer::PutOnItem` at `0x45DB40`. The unequip wrapper is `CPlayer::PutOffItem` at `0x45DC50`.

Both wrappers first snapshot the active trade pointer under the character lock and return quietly if a trade is active. They then take the item lock and look up the selected IID in the player's inventory. Equip checks the player's stall map before the inventory lookup at `0x45DBA2`. A listed IID sends owner-only client opcode 67 with body byte 52 at `0x45DBC2`. Unequip has no stall lookup in this wrapper. Missing inventory IDs stay quiet. The wrapper calls the corresponding item's virtual handler only after a successful lookup.

The wire contract for an ordinary one-hand sword uses `CItemWeapon::PutOn` at `0x428140` and `CItemWeapon::PutOff` at `0x428770`.

| Request and condition | Result |
| --- | --- |
| Equip with class denied or player level below the definition limit | Owner-only S2C 67 body 12 at `0x428187`. This check comes first. |
| Equip of the same sword whose Info already has mask `0x01` | Quiet return at `0x4281A2`. |
| Equip of a different eligible sword while weapon wear bit 0 is occupied | Owner-only S2C 67 body 10 at `0x4281C2`. The existing weapon stays equipped. |
| Unequip when the item lacks Info mask `0x01` or the character lacks weapon wear bit 0 | Quiet return from `0x42877C–0x428796`. |

The ordinary path has no automatic replacement, separate attack-state check, durability check or equip cooldown. The two-handed and shield checks are separate branches. An eligible equip sets weapon wear bit 0 at `0x4281FD`, publishes the definition word in the first appearance slot at `0x42820F`, sets the configured range at `0x428222` and sets item Info mask `0x01` at `0x42822D`. Unequip clears the wear bit, appearance, range and item Info mask at `0x4287A2–0x4287DB`. Neither operation resets the existing action timestamp.

## Owner properties and sight output

Equip applies the definition effects through `CItemWeapon::ApplySpec` at `0x427E70`. Unequip invokes `CItemWeapon::FreeSpec` at `0x428000`. Both definition iterations use ascending Symbol order at `0x41ED70` and `0x41EDE0`. In the supported subset the order is Hit, physical Attack, Magic and attack speed, followed by the persisted XAttack, XMagic and XHit effects. An absent definition effect or zero persisted extra emits no notice for that effect.

| Effect | Owner-only S2C 69 body |
| --- | --- |
| Hit | `bw {9, totalHit}` |
| Physical Attack | `bww {27, totalMin, totalMax}` |
| Magic Attack | `bww {28, totalMin, totalMax}` |
| Attack speed | `bw {17, totalSpeed}` |

Each notice uses the value after its own update. On unequip the definition-removal notices can still include persisted extras, because those are removed later at `0x4280AB`, `0x4280FC` and `0x42811F`. XAttack and XMagic each add or subtract `value * (2*value + 7) / 9` from both respective attack totals. XHit is flat. The unarmed speed getter returns `0x7FFFFFFF` when the flat speed is zero at `0x43D8FB`. Its removal notice therefore carries the word `0xFFFF` at `0x45ABF9` for a neutral character. The supported sword effects leave current and maximum HP and MP unchanged. Prefixes, mixed Info bonuses, and other definition effects need separate coverage. [Persisted weapon fields](CHARACTER_INVENTORY.md)

After the owner property notices, the original broadcasts in the player's sight around its current tile. Equip sends S2C 5 at `0x428749` and unequip sends S2C 6 at `0x428CA8`. Both use `ddw {playerWorldId, IID, definitionIndex}` and include the wearer and eligible nearby observers. The unequip event still carries the removed sword's definition word. Later player-create packets use the new appearance slot value.

## Persistence

The DB write follows the client property notices and sight event in both handlers. Equip writes Main-to-Data opcode 4 with `d {IID}` at `0x42875F`. Unequip writes opcode 5 with the same IID body at `0x428CBE`. Both are one-way. The Clean Repack Data PE, SHA-256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`, confirms the SQL literals at `0x42C168` and `0x42C1A0`. The handlers execute at `0x413F8C` and `0x413FFC`. Equip updates that IID with `Info | 1` and unequip uses `Info & -2`. Other item fields are preserved. The archived Data bodies contain no associated audit or reply call. [Data equipment mutations](../../../DataSvrT/docs/behavior/OPCODES_04_10_ITEM_SKILL.md#case-4---putonitem)

## Proposed acceptance

Load an entered level-one class-zero character with an owned generated sword, Info zero, no prefix or extra effects, and `(specialty (aspeed 1000))`. Keep a second eligible viewer in sight to check the wearer and observer scopes. Use a second owned eligible sword and an ineligible class or level definition for the guard cases.

1. Request C2S 65 with the first IID. The wearer gets `06 00 45 11 E8 03` before the `0D 00 05` event header and the `ddw` body. The other viewer gets the sight event. Data receives `07 00 04` and the four IID bytes.
2. Repeat the same equip, request the second sword, and request the ineligible sword. Check quiet repeat and owner-only S2C 67 bytes 10 and 12 respectively. The first weapon remains active.
3. Request C2S 66 with the equipped IID. The wearer gets `06 00 45 11 FF FF` before the `0D 00 06` event and the original IID and index. The other viewer gets the sight event. Data receives `07 00 05` and the IID bytes. Repeated unequip stays quiet.
4. Read back the appearance word in a fresh scene. Before detach it carries the selected definition. After detach it is zero. In disposable SQL, verify the ordered `0 → 1 → 0` Info updates and unchanged item quantity, modifiers and unrelated rows. A fixture-only trigger on the owned IID can capture both updates without relying on cross-connection response timing.
5. For property sequencing, use Strength 60, Dexterity 5, Intelligence 1 and Wisdom 1 with definition bonuses Hit 4, Attack 3/5, Magic 6/9 and speed 1000. Persist XAttack 1, XMagic 2 and XHit 3. Equip emits Hit 20, Attack 23/37, Magic 2/6, speed 1000, Attack 24/38, Magic 4/8, then Hit 23. Unequip emits Hit 19, Attack 21/33, Magic -2/-1, speed word `FFFF`, Attack 20/32, Magic -4/-3, then Hit 16. The signed totals serialize in the corresponding low words.

The focus is ordinary owned swords with neutral Info and supported property effects. Stall and trade runtime, mixed equipment, other subtypes and failure timing remain open.

## Original runtime

Both Win32 native suites checked loaded-only gates, all seven ordered property notices in both directions, owner and observer events, and exact Data writes. They verified class and level denial before the occupied-slot check, quiet repeats, foreign and unworn IDs, truncated requests, and the later equipped and cleared appearance words. The authored character's HP and MP stayed unchanged.

The fingerprint-confirmed original and both standalone Win32 rebuilds passed the manual-equipment extension of the inactive-combat case. C2S 66 produced speed `FFFF`, sight event 6 and Data opcode 5. C2S 65 produced speed 1000, sight event 5 and Data opcode 4. Repeated requests produced only the subsequent explicit exit-permission fence. The character then killed the fixture monster with the re-equipped sword. This run also confirms the dispatch table's original opcodes 65 and 66. The earlier static note had added 11 twice to the switch labels.

Mixed Info wear-bonus masks stay outside the implementation. The broader signed property sequence is PE-backed and verified in the rebuilt fixture. Original runtime coverage for those effects, trade, stalls, prefixes and other item classes remains open.

Both Main Win32 harnesses also passed with Debug and Release AuthSvrT and DataSvrT. The disposable SQL trigger recorded the initial duplicate correction followed by four manual transitions in order. The test reloaded the same character, verified the final wear bits and complete item fields after every update, preserved a different owner's row and restored the fixture.
