# Mage Enchant Weapon

Class1/index38 targets a player and, when admitted, attaches transient type36 for 900 seconds. It adds `8*rank+16` to both minimum and maximum physical attack and both magic attack channels, then sets magic high DWORD bit1. The cost is configured MP plus `12*rank`; duplicate casts retain the existing effect and still pay and announce. Expiry removes both modifiers and clears the magic bit. [Static evidence](../reverse/MAGE_ENCHANT_WEAPON_PREREQUISITES.md).

The matching original, rebuilt Debug and rebuilt Release agree on a targeted rank1 two-player fixture: +24 physical and magic notices, high magic bit, 62 MP per cast, duplicate behavior, both result audiences and normal retirement. [Per-image proof](../reverse/mage-enchant-weapon-runtime/README.md). Other targets and ranks, expiration, interaction with other modifiers, death, real SQL and the actual client remain unverified.
