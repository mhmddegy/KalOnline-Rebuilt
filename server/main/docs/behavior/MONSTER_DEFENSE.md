# Ordinary monster dodge and physical defense

The ordinary monster property initializer at `0x43CEA0` copies configured base and flat properties before revising them at `0x43CF19`. `CChar::ReviseProperty` at `0x40AE20` adds effective Dexterity divided by 3 to flat dodge at `0x40AECA`. The neutral getter at `0x43DB90` applies the percent term to that total. Flat dodge alone therefore undercounts a definition with configured Dexterity.

Physical defense comes from the configured two-value `defense` record at `0x437793–0x4377CC`. The getter at `0x438F30` selects the corresponding flat defense and applies its percent term. The ordinary one-hand sword path selects defense index zero. Absorption is the configured `absorb` value written at `0x4377A5`, read with its percent adjustment at `0x438F70`. The neutral first path has zero percent modifiers.

`CChar::GetFinalDamage` at `0x43AD50` applies signed level correction, subtracts defense, then subtracts the signed integer percentage absorption from a positive remainder. Nonpositive damage sends a zero-damage attack result. The existing normal attack resolver already models these operations. The socket handler needs the configured target values instead of zero constants.

The constructor `0x437110` clears both property blocks. Dexterity and configured dodge default to zero. Inactive race-six initialization copies only base properties and leaves flat dodge, defense and absorption at their constructor defaults. Its existing lane keeps zero target defenses.

The confirmed Clean Repack executable SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The active matching-original IDB and raw PE matched across `0x40AE20–0x40B059`, `0x43CEA0–0x43CF64`, `0x43AF00–0x43AF88`, `0x437310–0x437AD2`, `0x43DB90–0x43DBB7` and `0x438F30–0x438F9D`. Runtime comparison and percent-modified defenders remain open.

The rebuilt ordinary handler now uses configured dodge plus Dexterity divided by three, melee defense, and absorption in the normal attack resolver. The generated defender fixture combines Dexterity 9 and flat dodge 4. A seeded roll of 62 misses its 60-percent rate. A later roll applies physical attack 20, subtracts defense 6 and absorption 25 percent, and reports 11 HP loss. The fixture also checks the private Rage update and later saved Rage value.
