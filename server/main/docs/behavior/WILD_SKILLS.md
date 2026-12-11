# Wild Accuracy and Wild Strength

The active Clean Repack IDB agrees with the corresponding `MainServer - 3.exe` across all eighteen ranges listed below. The original executable SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The supplied skill configuration sets index 10 for class0 and class2 at level 42, specialty 1, max rank 1, with configured base MP 86 and 92 respectively. The asset remains outside Git.

| Skill | Factory and execute | Effect | Raw duration and flat adjustment |
| --- | --- | --- | --- |
| Knight Wild Accuracy | Key `0x0A` at `0x4AEC85`, constructor `0x48EC50`, vtable `0x4BE168`, execute `0x487510` | Type 9, magic `0x400`, player property 9 | 900 seconds, hit +3 |
| Archer Wild Strength | Key `0x2000A` at `0x4B14BE`, constructor `0x48EC90`, vtable `0x4BE208`, execute `0x487860` | Type 10, magic `0x800`, player property 11 | 900 seconds, minimum physical attack +5 |

Both use self target and require only the skill index in C2S16. Their shared eligibility entry `0x48A560` requires a normal player, caster General `0x200` clear, occupancy at weapon slot zero, and enough current MP. Both call MP getter `0x48EFB0`, which reads the configured value directly from skill+0x24. The original executions impose no further timer gate. C2S43 uses virtual `+0x40` and sends the ordinary learned preparation action. The fixture authors a nonzero preparation value to check its four echoed bytes. [Common skill dispatch](SKILL_EXECUTION.md)

At `0x487536` the knight calls the factory with exactly `(9,900,3)`. At `0x487886` the archer calls with `(10,900,5)`. Instructions clear twelve caller stack bytes after each call. The factory cases at `0x402A2E–0x402B0E` select group 2, effect mask, flat operation 1, and property 9 or 11. Callback `0x408DA0` sends sight magic state through the character virtual before applying the property. The flat writers at `0x45A72E` and `0x45A7F0` send owner-only S2C69 `bw {property,derivedValue}`. The caster then pays the configured amount and receives private S2C69 `bw {8,currentMp}`. Caster sight finally receives S2C63 `bddbb {10,selfId,selfId,0,learnedRank}`.

As with Protect, the group-2 duplicate callback `0x408F60` declines a second effect. An otherwise accepted duplicate still pays and announces the compact result. `0x406990` compares the signed tick difference for expiry. Removal `0x408E70` clears the mask before subtracting the flat amount and sending the restored property. Knockout's mask `0xFFFFFF5F` at `0x451C2C` includes these effects. The source uses the shared timed group-2 marker path for both skills and Protect. Transient markers are excluded from ordinary Data saves, while the new MP balance persists through the existing property save. [Protect](KNIGHT_PROTECT.md)

The guarded `Compare-Bootstrap.ps1 -VerifyWildSkill -CasePattern 'running-client-wild-*'` fixture entered an armed, learned caster and a nearby unarmed, learned actor for each class. Both profiles match Original, Debug and Release across 72 records. They verify the quiet unarmed request, precise preparation, sight mask, private stat and MP, paid duplicate without repeated state or stat, insufficient MP, and exact Data/Auth retirement. Both Win32 builds are clean and the native suites pass 45 groups each. Native assertions cover independent hit and minimum-attack modifiers, preservation of maximum attack, and marker duplicate semantics. Natural expiry, mixed-effect knockout timing, progression and actual SQL remain open. [Runtime evidence](../reverse/wild-skills-runtime/README.md)

## Matching PE ranges

| Virtual address | Length | Range SHA-256 |
| --- | ---: | --- |
| `0x4AEC65` | 64 | `55cceca16209762ff73745145f78f8a26b55a4e013f0936dcfb67fbd7cb0f57e` |
| `0x4B149B` | 64 | `a19f7722dc5cf38f95b68e7a1a9b339d89901f63ff4c5ab7010b56c8a654dd7a` |
| `0x48EC50` | 31 | `517cfa07385e297942ec5906188a1e322944a634b8745f31ceed783c1d0d2ac4` |
| `0x48EC90` | 31 | `910d0ef5290dbf8b75f06cf8c152365be59e70b4f315ca558510add01a9c826a` |
| `0x4BE168` | 80 | `413f9435c34be91242ddc81bc5d2a990bfb7b5df4c29dc088fc2235d5b4b1fef` |
| `0x4BE208` | 80 | `f2bb4e4c442a4dd3a3ef2f5b1da39574a11712059344160f0e99989617c245e0` |
| `0x487510` | 149 | `107b15d80ac8447653a7d97aec86191444949c13ea5bcbc0e5e1b55790f051c1` |
| `0x487860` | 149 | `3b92c8c0e6ca13cc8d0a3a0bda9e8c1bf84349450b9ffba2f682d1531b51f0d9` |
| `0x48A560` | 103 | `1f773b042601d3ef9c1076203c25cd60140c9a40ec7908a5fcf1e2cad1874eb7` |
| `0x48EFB0` | 16 | `34ac24460e4125db421fd23ccb0455a1703389baed56dd5cff760e818dc75603` |
| `0x402A2E` | 227 | `510afeaaa4ab1dce083342219d6bfd78df59f6e0b916959ac1feea5cff37a775` |
| `0x45A6EF` | 73 | `d06deb1d560a6bfe7387fde1c10b5a621525fdc30ee795866e53b1e2612e46e5` |
| `0x45A7A5` | 84 | `adf78a6b6813fe285bebacb7f8174403454b2746f4eed5ae9d875843ff54beb3` |
| `0x408F60` | 340 | `341b7004f882ea75f84ae2e390388ca90b27f96db13f9c5efe85ecfe9e23bbfa` |
| `0x451C24` | 18 | `0ec67adf247de7a3be8e2c26fe2c01609bad383d863aee00fec3fe8d079deebe` |
| `0x408DA0` | 199 | `53a66265d58fc74b00bfbc2e1b9d2d07298db21da38e419fc62be5c10b0039d4` |
| `0x408E70` | 233 | `30ec0be2598bea11cd8001c8ad31dab23f3d58e7144e0127106f75aee0a2af75` |
| `0x406990` | 38 | `870aa9843dba0af9e78aebc740424e00e6d43fc66b6e87f0af74257c84077dde` |
