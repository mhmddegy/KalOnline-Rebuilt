# Monster 314: first natural hatch

## Scope

The ordinary race-1 AI4 generator recognizes the supplied 314 family and its 60001 test remap, not arbitrary AI4 or standalone race-7/8 generators. Gate: single skill 16 rank 1, class -2 value1 312 and packed value2 0x010301, egg 312 race 7 with sole skill 15 rank 1, larva 313 race 8 AI2. [Instruction and original evidence](../reverse/MONSTER_AI4_EGG_PREREQUISITES.md) records the older diagnostics and failures separately.

The one-second monster visit arms skill 16 after 12 seconds; subsequent selections use 120 seconds, excluding Attack. A successful preparation emits S2C61, then a self-target S2C63 and a generator request. The child retains its parent generator independently of the parent's world entry. The egg constructor sends state 0x2000 only to same-map player tiles 0..24 on both axes. The placement-dependent appearance independently carries 0x2000. At 140 seconds it requests two larvae and visits the same generator twice before action 9 and removal. Larvae have the statically recovered 120-second expiry. Retiring a child decrements the owning summon record, not a normal map-generator slot.

## Reproduction

Use tests/parity/Compare-Bootstrap.ps1 with -Reference pointing to the matching D7 image, -DebugExecutable and -ReleaseExecutable pointing to the canonical Win32 builds, -VerifyMonster314Egg -CasePattern running-client-monster314-egg-observe. The guarded wrapper snapshots and validates its inputs. The fixture reads only the hash-checked supplied monster and skill definitions; it uses disposable loopback peers, country 2 and a synthetic map-0 patch at tile 128. No installation or database is changed.

## Bounded acceptance

The test compares the four initial appearance frames (314, first 312 and both 313) byte-for-byte after blanking only ID, coordinates and facing. Other assertions bind skill 16 to the actual parent, the appearance state to 0x2000 without an out-of-range constructor broadcast, two distinct larvae to the pre-death window, and action 9 to the first egg. The test requires a hatch interval within one recovery tick of 140 seconds. Retirement checks include PID and save shape, marker insertion/update when KO was observed, and Auth logout. Startup title and logs use the ordinary strict comparator.

The [three decoded contracts and client traces](../../tests/parity/traces/monster314-hatch-centered/) use the same normalized four-frame appearance snapshot (scene file SHA-256 53A245B60E802357F37625175F78BBC565CE6BFF012EC6FA20DBCC62AA63FF69, CRLF). All times are milliseconds; the egg time is measured from scene entry, the larvae and death times from the first egg appearance. Each canonical Win32 build had zero errors and warnings; each native suite reported 45 passing checks.

| Image | SHA-256 | Egg | Larvae | Egg death | Retirement |
| --- | --- | ---: | --- | ---: | --- |
| Original | D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4 | 14237 | 140035, 140038 | 140040 | KO marker, save, marker update, logout |
| Debug | 259EA7620BA27784522680A01709C1CC1538CB4F35CF2E949CD281ACAAAB9E55 | 13505 | 139987, 139989 | 139991 | living player, save and logout |
| Release | 98EE8CCFA7539928A41FB2754F6F70ACC9C7EF53EDC3F0FD314FB5F4C7E122AB | 13507 | 140050, 140052 | 140054 | living player, save and logout |

The original knocked out the player; neither rebuild did. The test follows each observed path, not a fixed combat roll. These are equivalent bounded hatches, not byte-identical sessions or evidence that parent targeting agrees.

Not established: full map-4 generator coverage, alternate country or definition combinations, exact random movement or combat, blocked/retried placements, concurrent parent or child kills, the post-hatch larva lifetime at runtime, SQL persistence or live client behavior.
