# UpperSlash against ordinary monsters

UpperSlash now executes through normal C2S16 with actual learning, upgrading, monster combat and saved selection reload. Both full Win32 builds,55 native checks per configuration,15 matching-original process comparisons,9 Thunder regression comparisons and all four sibling SQL pairings pass. The matching original is SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. All45 independently section-mapped PE ranges match the active Main IDB. The capture retains bytes, instructions, full function bounds and decompiles. [Primary evidence](../reverse/upper-slash-evidence.json)

## Actual registration and progression

The preserved `Config/InitSkill.txt` names class0/index7 UpperSlash. Its ordinary catalog row is `(limit 24 0 3 5) (maxlevel 5) (mp 15) (delay 0 0 0)`: learn at level24 with the class-zero specialty mask and Thunder3/rank5 prerequisite. Generic learning and upgrading at `0x47F7A0`/`0x47F970`, with gates `0x480E40`/`0x481000`, already support this registered skill. Initial learning costs one SU; upgrading rank1 to2 requires level25 and costs one SU. Loading a registered row copies a distinct object; later duplicate rows replace earlier ones without a maximum-rank clamp. Upgrading changes the existing object and retains its deadline.

The factory calls constructor `0x48E080` at `0x4AEB78`, assigns key7 at `0x4AEB98`, and inserts it at `0x4AEBAC`. Its vtable is `0x4BC910`. Execute slot+4 is the shared physical-skill routine `0x481750`; this does not make UpperSlash identical to Thunder. The following original hooks determine its separate behavior:

| Slot | Function | Behavior |
| --- | --- | --- |
| +0 | `0x480E80` | Common alive, map, state, weapon, MP and eligibility gates |
| +0x10 | `0x48E0A0` | Physical roll +60 +20*rank, then inclusive random0..rank |
| +0x14 | `0x41EB10` | Zero secondary adjustment |
| +0x18 | `0x48E0E0` | Contribution/hostility percentage50 |
| +0x1C | `0x48E5A0` | Zero additional fatal chance |
| +0x20 | `0x48DF00` | Configured MP +rank |
| +0x24 | `0x481F10` | Effective weapon speed +sum of the first two configured delays |
| +0x34 | `0x48FC80` | Physical damage type1 |
| +0x38 | `0x481040` | Owner property8 MP debit |
| +0x50 | `0x482000` | Shared physical-skill damage pipeline |
| +0x54 | `0x48E0F0` | Hit bonus rank +rank/2 |

## Dispatch, clocks and RNG

Entered C2S16 is `bbd {index,targetKind,targetRuntimeId}`. It clears entry protection through the existing shared path, then dispatches only a present learned slot. Monster kind1 is the first supported consumer. The original neutral monster route has no attacker-distance test; target map and terrain eligibility still apply. Failed eligibility leaves the skill deadline and MP intact. A nonzero first configured delay causes visible actor action0 on such failure; the actual zero-delay UpperSlash catalog remains quiet.

Every learned object owns its own DWORD deadline at+0x40. `0x480F20` samples now, replaces that deadline with now+fullInterval, and returns fullInterval if unsigned now>=oldDeadline; otherwise it returns wrapped now+fullInterval-oldDeadline. A second fresh time sample sets the player's shared normal-attack deadline to now+effectiveWeaponSpeed. UpperSlash and Thunder therefore have independent skill clocks, while either cast paces the next normal attack. There is no skill-ready rejection: early accepted casts scale damage and still spend MP. Invalid requests must not create or reset a deadline.

`0x482000` first rolls physical attack, then UpperSlash's extra inclusive0..rank draw, then inclusive1..100 hit. A fixed physical range consumes no draw; rank0's inclusive0..0 bonus consumes no draw. Hit chance includes signed level revision, dodge and UpperSlash's rank+rank/2 bonus. A miss spends MP and publishes a zero-loss result. The neutral sword has zero secondary accumulator and additional fatal chance. Positive post-defense damage still consumes the zero-chance fatal draw. Damage scaling uses the low DWORD product and unsigned interval division before the signed level/defense/absorption path; actual loss clamps to remaining HP.

## Contribution, effects and persistence

The50 hook is not an extra HP hit or stun. Ordinary monster damage `0x43ABB0` passes actual clamped loss and the skill's percentage to virtual+0xD4, `0x43D210`. It adds `signedDword(max(percent,-100)*loss)/100` to loss using original DWORD arithmetic, then records that adjusted amount in both the owner ledger and total denominator. UpperSlash221 contributes331. Strictly greater accumulated contribution changes the selected target. `0x43ECC0` also uses these weighted values for EXP shares; HP, direction, recovery and Rage use actual loss. Neutral unpartied authored fixtures cover this consumer. Buff-derived contribution changes, parties and departed-player settlement remain separately owned.

Accepted execution orders damage effects and any private Rage, kill64, EXP/property notices and visible death61 before owner-only MP69/8. It then broadcasts S2C63 centered on the attacker: `bddbbwwb {index,attackerId,targetId,1,rank,primaryLoss,secondaryLoss,flags}`,19 total bytes. No new immediate property save is introduced. Generic DB9/10 persists learned rank and SU; normal DB2 logout saves HP, MP, EXP and Rage. Skill deadlines are process state and restart fresh after load.

## Implemented ownership and acceptance

Production ownership is `world/PhysicalSkill.*` for typed skill hooks and contribution arithmetic, the shared damage resolver in `world/NormalAttack.cpp`, per-index learned deadlines in CharacterProfile, the normal ClientSkillCombat transition, and the ordinary-monster ledger consumer in ClientCombat. Thunder remains a separately verified policy in the same pipeline. No generic success stub is added for other active skills.

The functional fixture is actual class0/LV25/specialty1, base stats60/1/1/1/5, full HP548/MP341, SU3, prerequisite Thunder3/rank5 and a neutral worn sword. Learn7/rank1 spends one SU, upgrade7/rank2 spends one SU; normal saved selection must reload rank2/SU1. Author the sword so physical attack is fixed121, speed1000 and hit1000. Use a same-level ordinary monster with HP549, EXP15, no drops or modifiers. Controlled native/live seeds validate rank2 adjusted attack221, an early500ms hit110, and clamped lethal218: MP324/307/290, EXP15 and Rage54. Process cases must bind actual RNG/timing to bounded valid loss and exact debit/save rather than assume controllable original RNG. Separate native cases exercise miss/order, rank0 no-draw, duplicate load, low-MP/weapon/prerequisite gates, independent Thunder/Upper clocks, shared normal pacing, observer order, weighted target selection and split EXP.

Reserved SQL identities are UID9052/PID8133 UpperFixture and UID9053/PID8134 UpperOther, owned swordIID5464 and foreign5465, sword index60050, monster index60051. Account names stay within16 characters. The standalone loopback proof uses map0 `(14336,7168,0)`, adjacent monster `(14304,7168)`; the integrated live arena is documented below. Foreign raw metadata, owned rank/SU/MP/EXP/Rage, one-way audits, fences, both Auth logins and baseline restoration are required. Both Win32 builds, complete inherited native flags, new normal-entry cases, matching-original comparisons and all four sibling SQL pairings have passed. [Verification manifest](../reverse/upper-slash-verification.json)

Player targets, guild-war states, positive fatal/secondary modifiers, other skill classes, party allocation and broad combat buffs remain explicit gaps. Authored neutral sword/monster inputs do not claim the shipped weapon catalog has these modifiers. Matching-original queue failure and high-range signed edge execution remain static-only unless exercised independently.

## Verified native and matching-original scope

The full Debug and Release solutions build with v145/C++14/MultiByte and application EXE/PDB/MAP outputs. Each full native suite reports55 PASS markers. The three new socket profiles enter through ordinary Auth/Data protocol peers and client packets:

- Actual Thunder3/rank5 prerequisite, Upper learn1/SU2 and upgrade2/SU1; rank3 remains denied at LV25. Controlled losses221/110/218 spend17 MP each and settle EXP15/Rage54. An observer receives the shared results and death; Rage, MP, kill and EXP retain private ownership. A second HP2000 target verifies full Thunder161 at the same tick as Upper221, an independent half Upper110, normal attack60 paced by the shared clock, and a paid Upper miss with hit98 and no Rage. The final scripted save is HP548/MP224/EXP15/Rage109/SU1.
- A separate pair gives the owner Upper221 and challenger normal250. The monster retains the owner's weighted331 over250 and retaliates25 against that owner. A final clamped Upper78 leaves weighted448/250 and EXP9/5, with exact HP523/MP307/Rage29 versus the challenger's Rage25. This distinguishes unweighted EXP8/6 and target ownership.
- Later duplicate Upper rank0 replaces rank100. The ordinary precombat passive MP tick is explicitly checked (28→31). Rank0 deals181 for15MP without the small bonus draw. Upgrade0→1 preserves the old deadline; at500ms it deals101 for16MP and leaves zero. Subsequent low-MP/missing-target requests remain quiet. The exact final save preserves SU2 and Rage28. This is clamp-free loaded/native scope, not a claim normal upgrades reach100.

Model checks independently cover range-draw/bonus/hit/fatal order, inclusive bonus endpoints, rank0 no-draw, hit boundaries, deadline scaling, HP clamp and signed DWORD contribution arithmetic. The inherited Thunder native profile and all nine Original/Debug/Release Thunder process comparisons pass after sharing the physical-skill resolver.

The five Upper process profiles (15 final-image executions) cover actual learn/upgrade, ordinary kill, measured early pacing, insufficient funds and two independent contributors. The original's RNG is not seeded by these comparisons: full losses must lie in221..223 or the exact clamped remainder, and shortened losses must fit independently measured dispatch bounds. Every actual MP debit, passive recovery, Rage increment, bound scene identity, private/observer field and full property save is checked before its documented normalization. Strict Rage→kill→EXP→death→MP→result order is checked where each event is present. The weighted process case gives exact EXP9/5. [Runtime records and retained failure traces](../reverse/upper-slash-runtime.json)

An early authored process arena used sight0/range0. Original AI abandoned the unreachable attacker and erased previous owner ledger entries while retaining total contribution, producing EXP2 or5 from the final-hit share. The corrected arena retains sight128/range32 and uses a fixed-zero incoming attack with long speed; each bound zero-loss retaliation frame is checked exactly. No EXP production change or relaxed15-point award was used. Controlled native and SQL fixtures pause AI visits during the cast sequence and retain their separately authored fixed25 monster.

## Sibling SQL durability

Both Main harness configurations pass with rebuilt Debug peers and with rebuilt Release peers: four pairings, disposable databases/DSNs and loopback listeners. DataSvrT `2ef959c` supplies operation-local DB9/10 statements and original audit interleaving. A same-PID fence and load after learning/upgrading proves rank2/SU1 while MP remains341 and EXP/Rage remain0, before any full save could mask a point-write failure.

Each live owner then casts221/110/218, with MP324/307/290, EXP15 and Rage22/33/54. The first normal logout and ordinary Auth/Data selection reload preserve HP548, MP290, EXP15, Rage54, rank2 and SU1. A second entered logout saves the same values. SQL verifies exactly the insert7/rank1 and rank1→2 update, both SU3→2→1 operations, two full saves, no item or quest writes, four complete nine-field skill/point audits, matched Auth pairs, raw owned/foreign sword metadata and the complete foreign player/prerequisite. Baseline rows are restored after each harness. The foreign sentinel is HP500/MP300/SU5/EXP17/Rage9 and skill3/rank4; its Info136/version145 sword carries distinct endurance and all eight extra bytes.

Native deterministic edge cases and per-index clock interaction remain distinct from original process scope at normal rank2. Original forced-seed RNG boundaries, deadline wrap, raw rank0 and high-rank loads are not newly claimed as runtime comparisons. The general gaps listed above remain owned separately; this slice enables only evidenced Thunder3 and UpperSlash7 in the neutral physical-skill route.

## Integrated live arena

The standalone SQL proof used map0 `(14336,7168,0)` with monster `(14304,7168)`. Integration with quest teleport established that the recovered world grid shares geometry across logical map fields: teleport's map1 acknowledgment to14336/7168 receives the already-generated Upper monster's complete S2C51. The strict exit-permission fence correctly rejected that queued scene. The live SQL arena therefore moves to `(15360,7168,0)` with monster `(15328,7168)`, over25 tiles from teleport's target. Owned/foreign seed, reload expectations, generated tile and stationary subtile wall move together. Native and original process inputs keep their independent authored coordinates. No production map behavior or packet assertion is changed.
