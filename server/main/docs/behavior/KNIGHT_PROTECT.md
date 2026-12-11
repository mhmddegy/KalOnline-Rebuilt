# Knight Protect and monster hostility

The active Clean Repack IDB and corresponding `MainServer - 3.exe` agree in the virtual ranges below. The original SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The supplied skill definition uses class 0 and index 14 with base MP 25, minimum level 15 and maximum rank 3. The game asset remains outside Git.

## Cast and party ownership

The class-zero skill registration at `0x4AEE12` constructs `0x48ECB0` and installs `0x4BE258`. Virtual `+0x40` returns true through `0x406970`, permitting the common learned C2S43 preparation. The execute slot `0x4879D0` reads `bd` after the skill index. The stored byte goes unused and `0x4879FA` looks up the DWORD in the player registry. Callback `0x487900` requires normal caster and recipient, equal map, caster General `0x200` clear, caster weapon slot zero, sufficient MP, player type, and different player instances. The caster's party field at `player+0x3F8` must be nonzero and equal to the recipient's. Party registration writes that same field at `0x44D439`. There is no radius or cast-deadline check in this handler.

For rank R the cost getter `0x48ECD0` produces configured MP plus `25R`. The exact call at `0x487A4D` pushes type 13, `300(R+1)` seconds, and magnitude `-(10R+40)`. The 12-byte caller adjustment confirms three arguments. Factory instructions `0x402C0F–0x402C36` construct group 2, magic mask `0x4000`, percent operation 2 and property 37. The vtable offset `0xB4` attaches the effect to the recipient before payment. `0x408DA0` adds the magic mask first and property 37 second. The magic setter sends sight S2C71 `dI`; property 37 adjusts `player+0x10C` silently at `0x45C68A`.

An accepted cast pays through property 8 and sends private S2C69 `bw {8,currentMp}`, then caster sight S2C63 `bddbb {14,casterId,recipientId,0,rank}`. `0x408F60` discards a duplicate group-2 clone without refreshing its deadline or magnitude. The caller ignores that result, so a valid duplicate still pays and sends the compact result. Missing, self and nonparty recipients are quiet. Current progression code already routes the original upgrade thresholds at level 53 and 62 from `0x487AE0`.

## Threat and state lifetime

The first magic lookup in `0x43D210` sets ECX to the attacking player at `0x43D23A`. While the attacker has magic bit `0x4000`, `0x43D256` adds the signed `player+0x10C` value to the incoming contribution percent. For base loss or threat B and combined percent P the contribution becomes `B + trunc(max(P,-100)*B/100)`. The low-DWORD multiplication and signed division match `0x43D27D–0x43D28C`. The resulting amount affects accumulated contribution and target selection. HP loss follows the attack's own calculation. Mock pushes a zero base adjustment at `0x4828C4`, calls its no-stack-argument power getter, then calls the same monster slot at `0x4828DE`. Rank-one Mock normally contributes 200 and contributes 100 under rank-one Protect.

The deadline uses the original signed tick-difference check at `0x406990`. Removal by `0x408E70` clears the magic bit and reverses the adjustment. Ordinary party departure removes groups `0x18` at `0x44DD27`, which retains group 2. The knockout mask `0xFFFFFF5F` at `0x451C2C` includes group 2. The rebuilt lifecycle uses the same transient deadline, clears Protect on knockout, and sends no persistent Data marker. Ordinary retirement persists the caster's actual MP.

## Verification scope

The guarded `Compare-Bootstrap.ps1 -VerifyKnightProtect -CasePattern 'running-client-knight-protect'` fixture loads an armed knight and a second knight, validates preparation and refusal, joins both actors into a party, and checks the state message before the 50 MP payment and compact result. A repeated cast pays another 50 MP and emits no duplicate state frame. After party departure, the original unprotected 200 threat remains selected against the peer's first and second 100-point Mock casts. The third protected cast raises the total to 300 and transfers retaliation to the peer. The fixture checks both actor streams and owned Data and Auth retirement. The corrected Original, Debug and Release traces produce the same 73-record contract, and both corrected builds are clean. Native assertions on the preceding cohort passed for rank 1 and 3 parameters, modifier gating, duplicate deadline and additive percentage composition. Natural expiry, mixed-effect knockout ordering, actual learning and upgrade, other rank casts, longer sight separation, and actual SQL need separate coverage. [Runtime evidence](../reverse/knight-protect-runtime/README.md)

The first attempt passed Original and stopped in Debug after the protected peer's first Mock. Debug received the same C2S16 cast and continued retaliating against the previous actor, with no Mock payment or result. An earlier neutral-scope fence in the rebuilt Mock handler rejected `0x4000`. The original permission path `0x4827F4` through `0x480E80` and `0x46AE50` tests its existing attack-state masks and allows Protect's `0x4000` bit to reach the contribution calculation. The rebuild now passes that bit to the property-37 consumer. [Failed peer trace](../reverse/knight-protect-runtime/v1-debug-peer.txt)

## Matching PE ranges

| Virtual address | Length | Range SHA-256 |
| --- | ---: | --- |
| `0x4AEDFD` | 55 | `f2abe7e13ca09a83e246d1beef465fcdb8c77c5100ba510af126589903987962` |
| `0x48ECB0` | 31 | `9a155d52ceb90cbca1745df131dab39d2f2ddfef11112cb9a6e25b1314d7f15c` |
| `0x4BE258` | 80 | `1d9403095fc63664150e85b0e50ecf83c8217be13074bb9ccf834e272e47ff50` |
| `0x487900` | 201 | `5c4bd3bf0461438cde036b7ff5a7ec4e7a68530832fe0061c035158df2738901` |
| `0x4879D0` | 255 | `beec97368845c312c2e290843a0dd03e1e56ecc8649ef73b576ae79c1e0d7179` |
| `0x48ECD0` | 33 | `72ae8f2a23ea28d0456de34deed7fae9e49e36857f55fd1d002a5a0c24cc8a1e` |
| `0x487AE0` | 75 | `32778b3d4605be5ed7d53fb3217f4b70fe754ada41c75ff06c088d1d30baa4f2` |
| `0x402BE2` | 121 | `825cc932db23401ec971026ee1fe337eb75d05575c004c08d07575bd36aa5c98` |
| `0x406420` | 101 | `20d8868c40cc3eaf6ea05815076e41c6d8918680856cf4f4d817389b4543d633` |
| `0x4B491C` | 44 | `ff3639e15e883c70a91a1200c383efbd872fae0859ec799583346bcdfd737a9e` |
| `0x408DA0` | 199 | `53a66265d58fc74b00bfbc2e1b9d2d07298db21da38e419fc62be5c10b0039d4` |
| `0x408E70` | 233 | `30ec0be2598bea11cd8001c8ad31dab23f3d58e7144e0127106f75aee0a2af75` |
| `0x408F60` | 340 | `341b7004f882ea75f84ae2e390388ca90b27f96db13f9c5efe85ecfe9e23bbfa` |
| `0x4090E0` | 115 | `03367764bca44cd5aa4e58154aef151e3f88b0b9bb55fb737d72ab5b10e5afcd` |
| `0x406990` | 38 | `870aa9843dba0af9e78aebc740424e00e6d43fc66b6e87f0af74257c84077dde` |
| `0x43D233` | 92 | `0de1d8420609d054aca74fad9a402652f36d2aa4de9a25b63059b8fb638ff77c` |
| `0x45C670` | 65 | `6954ac003c38dcefffd7503df13431cb4a54f355c7b3f9e91783ea3d6e32eb34` |
| `0x451C24` | 18 | `0ec67adf247de7a3be8e2c26fe2c01609bad383d863aee00fec3fe8d079deebe` |
| `0x44DD22` | 10 | `3479c03b320ca9b61381c699a6f5379eb8432fc20b23ec1fb7c94a95816c510d` |
| `0x44D430` | 26 | `bf07cb07b2ee4dc889e057b7553a2c1173bb1be25956290433921a91a0abdb4b` |
