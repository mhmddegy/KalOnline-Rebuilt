# Cocoon Fatal Blow

This slice uses the matching Clean Repack original with SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4` and the active read-only IDB. See the [transformation prerequisites](../reverse/transformation-prerequisites/CONTRACT.md) for the original slots and factory.

- Entered C2S84 slot67 uses the transformed, equipped egg, species and tier gate in `0x47FC90`. `0x48F600` installs slot67's vtable `0x4BF648`, with target gate `+0=0x48B1A0`, executor `+4=0x481750`, power callback `+0x10=0x48AF60`, interval `+0x24=0x480E10` and resource callback `+0x38=0x48AF90`. The supplied class -1 definition has race0, minimum tier1, Rage7 and delay800+600. Registration transfers configured duration and Rage to the clone fields `+0x28/+0x2C` and `+0x44`. The clone starts at rank zero.
- The executor at `0x48176F` decodes target kind BYTE then target ID DWORD. Active actors, matching map, weapon slot0, source combat permission and sufficient signed Rage are required. For ordinary monsters on neutral terrain the virtual permission implementation at `0x46AE50` allows the attack after its source magic gates. Target lookup failure and false permission cause S2C61 `db` {actor,0} when configured first delay is nonzero. A valid attack consumes Rage even on a miss. The complete executor retains and releases its target reference.
- `0x480F20` updates the clone's independent deadline on attempted attacks and returns either the full interval or the elapsed fraction for an early repeat. The interval getter uses the configured sum and substitutes one for a zero sum. The ordinary attack deadline separately uses weapon speed. `0x48AF60` computes the signed low-DWORD attack from the physical roll as `roll + 20 * roll / 100 + 2 * base Strength`. `0x48AF7B` reads player `+0x40` directly. Egg wear adds its Strength bonus to `+0x5C` via `0x45990C`; the effective display getter `0x43BE20` reads both.
- `0x482000` rolls base power before checking physical hit (no skill hit bonus), then uses unsigned multiply/divide for timing. The neutral player's secondary-attack field `+0x254` is initialized to zero at `0x4501D6`, so `0x46C9F0` returns zero without a second roll. The ordinary target vtable at `0x4B8FB8` resolves damage through `0x43ABB0` and provides no special block. Normal damage defense, absorption, fatal and HP clamp still apply. The skill has no separate hostility bonus.
- `0x43EB7C` checks General512 on the attacker. A transformed actor gains no ordinary monster-damage Rage, even when the hit would ordinarily qualify. Once the hit or miss finishes the shared executor spends configured Rage, queues private S2C69 property35, then sends sight S2C63 `bddbbwwb` {67, actor, target, 1, 0, actual primary loss, 0, result flags}. No MP or DB skill update occurs.

## Acceptance

The three-image process comparison passed 43 matching records for an equipped race-zero tier3 caster against a neutral ordinary same-map monster. A live Fury cast precedes Fatal Blow's two 187-damage hits and lethal 26 clamp. Each attack costs Rage7 without a transformed monster-damage award. Original v1 exposed the displayed-versus-base Strength difference, and corrected Original v2 passed before the three-image run. Both builds were warning-free and both native suites passed 46 groups. Live miss, early timing, fatal rolls, player targets, special monster policies, positive secondary damage and actual SQL remain open.
[Runtime proof](../reverse/cocoon-fatal-blow-runtime/README.md), [Original v1 diagnostic](../reverse/cocoon-fatal-blow-runtime/ORIGINAL_V1.md).

## Matching PE ranges

Each line gives the compared virtual address, length and SHA-256 of the identical file-backed range.

```text
0x4533d9 84 6ae72bdc2ed563ac136e2d85f281fffe37db4a30fa90b9d7eba7ec0994ceb02f
0x47fc90 207 04f274c910758ab8645e045f570ffc71617db0b6155f72ce63084fcf51e4721a
0x47eef0 606 c2dc12bfad284b41a9c386d25ca01c059c9e05ae663a9bbe996cddd9b9ceb070
0x47f1e0 589 fa9309686845d2dcdd0443ab50f02f083c6b4e079eb27ae2d5569c1484a20eab
0x48f600 31 dd5a94f8f1d1c7ae3d1e882b3fbf490d2c932f5a1e3b932a19974a92dd817fa6
0x4bf648 88 2b698c84d919fcaf88f8d5ee025de024a680e1e17273afaaef01191da432b6f3
0x48b1a0 133 d1252f0eaf915b6aa3b2fb47bd20eb7e3eddbb1fa1185071511e1d2836edd37e
0x46ae50 611 2f9671e90bfb72dd8ec0b571838e170a25aa2df564c23c488ce80559dca97ced
0x481750 542 e78168173deef665812104891c79bb5394c163f37ecec182c2c14ee0a97bfb25
0x480e10 45 24aff6c643ebec38b3d3febdc39c4d6a577d3f4ac5d303cf84de70b0bfb01db3
0x480f20 94 ae2a3481209563d321dd84a364611c1bc6065e3a690879f7114575bbbafc9aaa
0x482000 190 8e9ccfb883fd23be9fb97d04437e8c30b3423261d367859dfe5e502057898fc9
0x48af60 39 37b23207b30782fd6ab47288b2ed6dcbfab9dfc3558f141360010fdbad957d81
0x48af90 39 49901bb8c71f58a50524d1a854caa978a2be76212c1928bd0debad7bc1f24944
0x43d970 45 6640acac881e491d0d35be10557b59aa16e92e844e41a16421a9dd7bdec1cd8e
0x43da00 338 50aebc5b54d14165804c9ab266749af93331b96e830208e33ee5c6886ca6e6c9
0x46c9f0 887 fff64c8824fc9602e682a1b6492ab5344a5aadaa9bb146323caf83ed1c98655a
0x4501d2 13 de936e5cf5e0a595e950f2575ede024166a7e352937f00d976778054aa3890cf
0x4b8fb8 152 4ec013990745bbc18ada991f3f5e2ab00991c64e4125ce8e8bf89c80ce0e0741
0x43abb0 401 7cebe2b45b77e0597edf2a543c88e9c6d799de309a7fe66d5753fbbb278393c8
0x43ad50 341 cea6de695e52a1698127aca5487fb947b7cc3ff1cd6870d02450eae92077db94
0x43e950 355 c6050d07c6e6249ddca51626ca072a09aeb46619ac71e7299e239472fadda701
0x43eac0 114 7efabb5f9174b49e74de9c2c864bc90633ed28e7523817c465ed348e27a3886d
0x43eb40 220 a150af44499d70dec6ab9eb0dc6bc912c1159f317f03cc20b1fcedc9686c64c1
0x43be20 54 35a3b3a0c7934fbdc33fe2551ca73d19f28dfc1924ab5bc7e8bf9060172c278b
0x42ea00 110 6926f28d05179d27601f87816e1cb845d04acc6d7fa5b18ccb4b1a0b6a5e0ba7
0x4598fb 31 3c5de8fb9c8b4cdb86e0760d5cc2f3a3633d9e250a3a845c421f422cf6f3d407
0x4ba6bc 4 18257359cfa1d11be1e745f7fa3c734579edbf34498f66e185a8e8aaf7aaa230
```
