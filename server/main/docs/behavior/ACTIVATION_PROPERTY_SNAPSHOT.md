# Activation property snapshot

The country-one inactive-monster differential captured original S2C opcode 66 after the inventory and before the character-loaded reply. The Clean Repack Main PE used in that trace has SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Its bytes match the active IDB at the load and snapshot writer, the string and format literals, the stat getters, and the loaded-state transition. [Inactive combat differential](../../tests/parity/README.md)

## Activation and packet order

`CPlayer::_Create` at `0x457ED0` resolves the character's map at `0x457EE3` and registers the character at `0x457F1F`. Both must succeed. Failure reaches the cleanup at `0x4581F4` before writing inventory or the property snapshot. Earlier load stages may already have sent skill or quest packets.

The successful path applies loaded wear state while building inventory at `0x457FBC`, sends the inventory at `0x45803F`, and then writes S2C 66 at `0x458175`. It sets player state bit index 2 at `0x45818B`, sends S2C 27 at `0x4581B8`, and sends S2C 22 at `0x4581E5`. There is no country or stat condition between the successful inventory write and the snapshot. The same instruction sequence supplies the same format and constant empty string for all countries. The retained runtime trace covers country one.

## Wire fields

The format at `0x4BABE0` is `bsbwbbbbbwwwwwwwbIwwwwwwbbbbbd`. The string argument pushed at `0x45815B` is the NUL at `0x4B437D`, so the complete frame is 57 bytes. The word and byte fields take the corresponding low bits of the value supplied to the writer. Format `I` sends the two experience dwords low first. The frame has no separate property selector, level, class, or attack-speed field.

| Frame offset | Wire field | Source in `CPlayer::_Create` |
| ---: | --- | --- |
| 3 | Specialty mask, byte | `[player+0x1D0]` read at `0x458163` |
| 4 | Empty string, one NUL | Static address `0x4B437D` at `0x45815B` |
| 5 | Guild role, byte | `[player+0x218]` at `0x458154` |
| 6 | Contribution, word | `[player+0x1D4]` at `0x45814A` |
| 8–12 | Effective Strength, Health, Intelligence, Wisdom and Dexterity, five bytes | Stat getters called at `0x458141`, `0x458138`, `0x45812F`, `0x458126` and `0x45811D` |
| 13 | Current HP, word | `[player+0x110]` at `0x458113` |
| 15 | Maximum HP, word | `GetMaxHP` at `0x45810A` |
| 17 | Current MP, word | `[player+0x114]` at `0x458100` |
| 19 | Maximum MP, word | `GetMaxMP` at `0x4580F7` |
| 21 | Hit, word | `GetHit` at `0x4580EE` |
| 23 | Dodge, word | `GetDodge` at `0x4580E5` |
| 25 | Defense, word | `GetDefense(0)` at `0x4580DC` |
| 27 | Absorption, byte | `GetAbsorb` at `0x4580D1` |
| 28 | Experience, eight bytes | `[player+0x1D8]` and `[player+0x1DC]` |
| 36, 38 | Minimum and maximum physical attack, two words | Getters at `0x4580B7` and `0x4580AE` |
| 40, 42 | Minimum and maximum magic attack, two words | Getters at `0x4580A5` and `0x45809C` |
| 44 | Unspent property points, word | `[player+0x220]` at `0x458092` |
| 46 | Unspent skill points, word | `[player+0x224]` at `0x458088` |
| 48–52 | Fire, Ice, Lightning, Curse and Palsy resistances, five bytes | `GetResist(0–4)` calls at `0x45807F`, `0x458074`, `0x458069`, `0x45805E` and `0x458053` |
| 53 | Rage, dword | `[player+0x244]` at `0x458047` |

`GetDefense(0)` at `0x438F30` and `GetAbsorb` at `0x438F70` each return the flat value plus its percentage adjustment. The five resistances are the current values returned by the flat getter at `0x438FA0`. With neutral modifiers, Fire through Lightning use Intelligence divided by 9, Curse uses Wisdom divided by 9 and Palsy uses Health divided by 9. The writer reads the effective attack and vital totals after loaded skills and equipment have applied. In the trace the configured sword affects only attack speed, so its notice is sent separately before inventory and leaves the snapshot attack values unchanged. [Base property calculations](STAT_ALLOCATION.md)

## Matching-original trace

The generated country-one profile is class zero, level 50, with base stats `60, 1, 1, 1, 5` and current HP and MP both 10. The original snapshot reports maxima 981 and 541, Hit 16, Dodge 1, Defense and absorption zero, physical attack 55–81, and magic attack -4 to -3. The magic values appear as words `FFFC` and `FFFD`. The exact decoded frame is below.

```text
39004200000000003C010101050A00D5030A001D0210000100000000000000000000000037005100FCFFFDFF00000000000000000000000000
```

A focused rebuilt trace can compare the frame above between inventory and opcode 27. Also exercise a profile with nonzero contribution, experience, point balances, rage and resistances to distinguish neighboring fields. Character creation with a missing map should continue to omit the snapshot. The earlier inactive-combat comparison recorded that the rebuilds omitted opcode 66. A separate original trace verified that the player timer sends the two opcode 69 vital notices while the client is loaded and before it sends the world-entry request. [Loaded-player recovery](ENTRY_VITALS.md)

## Rebuilt verification

Debug and Release Win32 now send the property snapshot after inventory and before character loaded and map state. Both suites check all 57 bytes for the original fixture, plus a populated profile with nonzero contribution, experience, points, resistances and Rage. The fingerprinted original and both standalone rebuilds passed the inactive-combat differential with exact matching snapshot bytes. Both Win32 harnesses also passed weapon and progression reloads with rebuilt Release AuthSvrT and DataSvrT on disposable SQL. The modeled load uses neutral defense and absorption. Further equipment, percentage modifiers and guilded activation remain open.
