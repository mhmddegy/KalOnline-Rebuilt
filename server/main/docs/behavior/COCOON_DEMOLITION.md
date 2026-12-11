# Cocoon Demolition

The active Clean Repack Main IDB and executable agree over the ranges below. The executable SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`.

- C2S84 slot68 shares `0x47FC90` admission and `0x481750` with Fatal Blow. Its constructor `0x48F620` installs vtable `0x4BF6A8`. Overrides are the power callback `+0x10=0x48AFC0` and physical callback `+0x50=0x48AFE0`. The supplied class -1 definition has species0, tier2 minimum, Rage400 and interval1200+15000. Each clone has its own deadline. Neutral Rage suppression, missing-target abort and normal target damage ownership follow the [shared Fatal Blow contract](COCOON_FATAL_BLOW.md).
- `0x48AFC7–0x48AFD0` adds twice the raw actor level at `+0x3C` to the physical power roll. `0x48AFE0` rolls that base before physical hit. Only a physical hit enters `0x480F80` through vtable `+0x28` for the level-difference control roll. Positive differences clamp at +3 and use table indices11–13. Equal or lower differences index0–9. The matched original DWORD chances are 89,83,74,65,56,48,32,19,5,3,0,91,93,95. The use of Fury skips the physical hit draw and still performs the control draw.
- On a successful control roll `0x48B03C–0x48B045` passes exactly type7 and duration5 seconds to `0x402610`. The target dispatches its effect attachment at `0x48B051` before secondary and ordinary physical damage. Factory case7 at `0x40297E` creates the group4 effect through `0x405DE0`. The ordinary monster callback at `0x407010` publishes magic mask `0x100` through S2C71 and schedules its active delay. `0x4070A0` owns duplicate shortening and `0x407200` visits expiry through `0x407080`. A hit can stun even when defense reduces HP loss to zero.
- The normal monster damage owner at `0x43AD50` applies its signed level correction before defense. The fixture's level40 actor and level37 monster produce a +1 correction from `0x4D8398[3]`, so the fixed power136 lands for137. Damage and monster aftermath precede the private S2C69 Rage400 debit and sight S2C63 `bddbbwwb` {68, actor, target, 1, 0, primary loss, secondary loss, result flags}. The skill leaves no persisted effect.

## Acceptance

The three-image comparison matches 39 common records covering a neutral ordinary monster against a race-zero tier3 caster. Demolition deals137 after the level correction, then an immediate independent Fatal Blow deals188. Original and Release also match the S2C71 attach and expiry frames; Debug observed a successful hit without an attached control effect. Both builds were warning-free, and both native suites passed 46 groups including the control cutoff and zero-loss stun. Player targets, the Debug timed branch, secondary damage, special monster permissions, repeat-stun timing and actual SQL remain open.
[Runtime proof](../reverse/cocoon-demolition-runtime/README.md), [Original v1 diagnostic](../reverse/cocoon-demolition-runtime/ORIGINAL_V1.md).

## Matching PE ranges

Virtual address, compared length and SHA-256 of the identical file-backed range:

```text
0x48afe0 244 a85704684e17b35be965d2a0e877b122b6b5813e7cb4b91105d8d445df748aa4
0x48afc0 25 297a060ef70c2a82c4ef83f45ed31d22617906338eb43cd268e22a5514f31e87
0x48f620 31 8af3533bf6c6fb8bfe9b0e695d8a99cb04e3efe28d538bd25a13837529c206a9
0x4bf6a8 88 227425d57d5b6eb04c1f360abb1a7d594ae70a2202403d67cc590057b363da8c
0x480f80 117 14d31f0269179ea20f944d568762299f41a09b94d175c5c79ea49f0df0c265d0
0x4d8cac 56 cee84da12f172a1b548f2ba8db99610d687357582c44f3b4d92f5a426ed726a2
0x40297e 84 4e386f40120b6cf2f221c57b34f7ab7b628f4fda2320d4fc3d02aedcf09b8d42
0x405de0 57 ae3af778350d2781f2f9b7707d9f2a5f4434153d986345a8c93b8db31789007f
0x4b4708 32 93e32d917de67f1bb57b5e53b851e367b092a740aafa298f84e53668c4837db8
0x407010 97 dcd1dc67468c0050c8086d3b443e8d693493e0d83bbd5ada78ce921d6b0a63f7
0x407080 31 ae8105f7f48274c1c399fc5134c057d41c13c851971afd2de42a8202a095ba5b
0x4070a0 341 605c8b0b6e3c750fb64ad572e66134486b770e4b8479a08cf8ac7b557fcb2090
0x407200 81 3ece5a4d45da752c475e827f3ff5db9aab399c38218d22dc5d66f45d7c16bc03
0x4b906c 4 1e40055c08fe20385e229dde9c2188891494af6fc1b1f54a78a2fcda14107694
0x40b3d0 207 f83dbe2432353d51d5de7202e69748ea579092d87b2f74eda7712d6209caf063
0x4d8398 32 8deadc899eb2b7d292be74368f4abea7bf979da2aa970073dd560d58c15fa1ae
0x43ad50 146 46791b68533e8cd94416f7090b4be6cc84e7e2d0090ef17e4cc10aeb01afb029
```
