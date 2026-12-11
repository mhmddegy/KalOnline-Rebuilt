# Mage Protect Range

The active Clean Repack IDB and matching `MainServer - 3.exe` agree across eighteen ranges listed below. Its SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The supplied configuration defines class1/index5, level25, maximum rank1, MP64, and delays800/5000. The asset remains outside Git.

## Cast and transient state

Factory call `0x4AFA0B` constructs `0x48ED30` and registers key `0x10005` at `0x4AFA2E`. The vtable at `0x4BE348` delegates preparation to `0x406970`. Its execute slot `0x487EF0` reads `bd` after the skill index and resolves the full DWORD through the player registry, independently of the kind byte. The eligibility gate `0x485AE0` requires two normal players on the same map, caster general state `0x200` clear, equipped weapon slot zero and sufficient MP. Self and nonparty targets are eligible. This handler has no separate cast deadline or distance calculation. Invalid or missing targets emit caster-sight S2C61 `db {casterId,0}` at `0x487F41` or `0x487FF0` without payment.

The instructions at `0x487F64–0x487F70` push `{300,14}` and restore eight stack bytes. Factory case14 produces a 300-second group-2 effect with magic `0x8000` and operation zero. Callback `0x408DA0` broadcasts S2C71 `dI` from recipient sight and changes no property. The caster pays configured MP through property8, then caster sight observes compact S2C63 `bddbb {5,casterId,recipientId,0,rank}`. An accepted duplicate keeps the first effect deadline and still pays and announces. Expiry uses the signed deadline at `0x406990`. Original knockout's group mask includes group2. The rebuilt holder saves no persistent Data marker, and its current MP follows property retirement. [Shared group-two effects](WILD_SKILLS.md)

## Consumption by a ranged hit

The target damage owner `0x451530` computes reduced damage through `0x43AD50` at `0x4515CC`. Only a positive result reaches the Protect Range check. At `0x451646–0x45166A` the owner requires target magic `0x8000` and attacker virtual `+0x9C` equal to 1. The player vtable at `0x4BA6FC` resolves the latter to `0x452110`, whose player predicate is class2. It consults class, independently of weapon subtype. Ordinary monsters use an attack-kind field from their definitions in the analogous slot, including at `0x439860`. Positive ranged monster AI remains an independent implementation gap.

When both tests succeed, `0x451671` finds and removes effect14 through `0x40B6A0`, firing the magic-state clear before the attack's visible result. The damage owner zeros both losses and returns before the fatal draw, last-damage timestamp, target HP, or role mutation. The shared player-damage model carries a separate consumption outcome to distinguish this result from a miss, weapon block or zero reduced damage. The rebuilt normal archer attack, Shot and Flame Arrow lanes apply it. Their skill payments and combat result order remain owned by the respective callers.

## Verification scope

The guarded `Compare-Bootstrap.ps1 -VerifyProtectRange -CasePattern 'running-client-protect-range-*'` fixture drives two loaded ordinary players through scripted Auth and Data peers. It checks preparation, missing-target and insufficient-MP abort, nonparty and self targeting, duplicate payment without a repeated state, normal archer hit or Shot clearing protection and producing zero loss, the unchanged target exit-permission clock, then a positive unprotected hit and owned retirement. The two profiles pass Original, Debug and Release across 103 matching common records. Both builds are clean and native suites pass 45 groups each, including the three supported ranged damage handlers, melee, miss and zero-damage cases, and fatal draw order. Natural expiry, knockout ordering with other active effects, other attacker families, actual learning and SQL remain open. [Runtime evidence](../reverse/protect-range-runtime/README.md)

### Natural Shot branch observed during comparison

The initial normal-attack profile passed Original, Debug and Release. Its Shot profile reached the first protected hit in Original, cleared the effect before paying MP and emitted zero loss. The following unprotected Shot emitted `... A7 00 00 00 03` on both actor streams, or loss 167 and flags 3. The observer expected the valid ordinary branch `... 86 00 00 00 01` and stopped before comparing the rebuilt Shot lane. The failed comparison was captured in an isolated temporary parity directory (`mainsvrt-parity-6530567edec248449ba7ff814e8c3d61`).

Shot vtable `0x4BC6F0` slot `+0x1C` points to `0x48FAD0`, which returns 10. Player damage records that amount at `0x4515A3` and adds it to the attacker's fatal chance at `0x43EAD3`. On a positive physical skill hit, `0x451781–0x4517AC` halves the reduced damage before invoking the fatal callback. With reduced damage 134 and zero bonus fatal power the original adds `trunc(67*50/100)=33`. `0x4818EE` combines the damage and fatal flags. The rebuild applies the same player Shot fatal odds, power and forced mask. Native coverage fixes the roll at 10 or 11 to verify both branches independently. The corrected Shot profile recorded ordinary loss134 on Original and Debug and fatal loss167 on Release. Each verified branch retains its actual flags and resulting save in an independent artifact. [Comparison and outcomes](../reverse/protect-range-runtime/README.md)

Additional original PE ranges for the observed fatal branch follow.

| Virtual address | Length | Range SHA-256 |
| --- | ---: | --- |
| `0x4BC6F0` | 80 | `9fd782d80a499a3aae2752cbaf3f7df76103c75aa5143afbfcc4ce78dc08f022` |
| `0x48FAD0` | 16 | `78f6defdba2a2d33a6fa1d95fd3bdd068e32b80b158a483c03cf6fe61b4370b3` |
| `0x451781` | 57 | `f65d50778bc6d3ad5c1453c21c4bf12177a7b35bd8cec2ccf725ab79d0a039b1` |
| `0x43EAC0` | 114 | `7efabb5f9174b49e74de9c2c864bc90633ed28e7523817c465ed348e27a3886d` |
| `0x4818DB` | 26 | `ec87c1e58a6ca490f417c69a301dd893babd02660cdea9e3c876a653af76c0c4` |
| `0x48FC80` | 16 | `c3fbe9accd2b9f616dfe2fe663b56c1ffdea50f8b10ffe1ff1250b30021154e2` |
| `0x40AAA2` | 18 | `6afbdf7661fe71ff4fcb1370d5f943b145899de1cba17bac4d5bdb1c62a4e441` |

## Matching PE ranges

| Virtual address | Length | Range SHA-256 |
| --- | ---: | --- |
| `0x4AFA0B` | 64 | `f0f43c35f4d8976c3103fca9cf1519defd0e36e3c7126de034edb9bdc313c410` |
| `0x48ED30` | 31 | `387b1e5df8f632ad7b52b74e4683db3fd172b94aed49be74b2c79ed3adfc9349` |
| `0x4BE348` | 80 | `2b2098c0d704807dfc6cd552ee3deaaffa2e05718c09d3632e88540e113b71d2` |
| `0x485AE0` | 149 | `bfe350b6172f84dc2f7fbf1ed41023f2aa293f819b82077e13212981070854b7` |
| `0x487EF0` | 287 | `edb2f7938a3e9c7f8679b86617b21fce67942076fb81c324dfc57f7df312fba6` |
| `0x48EFB0` | 16 | `34ac24460e4125db421fd23ccb0455a1703389baed56dd5cff760e818dc75603` |
| `0x402C57` | 100 | `5fc1782d6ea62100532875c8d6aeb74509d9ee7026b2477e88151c0a02ee7aaf` |
| `0x408DA0` | 199 | `53a66265d58fc74b00bfbc2e1b9d2d07298db21da38e419fc62be5c10b0039d4` |
| `0x408E70` | 233 | `30ec0be2598bea11cd8001c8ad31dab23f3d58e7144e0127106f75aee0a2af75` |
| `0x408F60` | 340 | `341b7004f882ea75f84ae2e390388ca90b27f96db13f9c5efe85ecfe9e23bbfa` |
| `0x4515BC` | 211 | `15dc2b88419737e6337ccc49917b4a7937878d85c9f99563623798cc15758c19` |
| `0x452110` | 34 | `4723ce29efbbdbe5501e4b86651861dacd70d911f4a7c0339be50bf2efd925e4` |
| `0x4BA6FC` | 4 | `b244ac42f47b914e92fc955aef4946fc56ac898c19e0ccb6bd08e49883494b1a` |
| `0x40B6A0` | 166 | `3cc0ba921f2f2a0ac0100606ad11afe8775567e48d8bdb706e923776760dbf3b` |
| `0x406990` | 38 | `870aa9843dba0af9e78aebc740424e00e6d43fc66b6e87f0af74257c84077dde` |
| `0x439860` | 27 | `13c10d97c160d05534e042f44812fba33aa941f2b0b64def678d604dccc6d0dd` |
| `0x45176A` | 34 | `bdb89f562d606b9f27b00d3a6712090af9aa89f85abf998998671b465eaa733b` |
| `0x451C24` | 18 | `0ec67adf247de7a3be8e2c26fe2c01609bad383d863aee00fec3fe8d079deebe` |
