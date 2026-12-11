# Ordinary monster movement speed and pathfinding

The active Clean Repack IDB points to `MainServer - 3.exe` with SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The findings cover the ordinary race-one AI and its shared movement helpers. [Movement and scene effects](MONSTER_MOVEMENT.md) · [Raw PE comparisons and IDA capture](../reverse/monster-pathfinding-evidence.json)

## Movement intervals

The `(mspeed walk run)` property reads two integer tokens in parser case 23. It stores the first at template offset `0x104` at `0x4377F3`, then the second at `0x108` at `0x437815`. Constructor stores at `0x437219` and `0x43720C` initialize both dwords to zero. The parser branch performs no scale or clamp after conversion. The getter at `0x43D480` reads `template + 0x104 + 4 × mode`. Roaming calls mode 0 at `0x43DCE7`. Chase calls mode 1 at `0x43DE6C`.

The neutral values are step intervals in milliseconds. With positive modifier `m`, the getter returns `100 × interval / (100 + m)`. With negative `m`, it returns `interval × (100 + abs(m)) / 100`. A neutral zero interval remains zero through the getter and chase deadline addition. The separate attack-speed fallback has different behavior. Malformed tokens and other modifiers remain separate coverage.

## Straight steps and resident collision

`0x43E1C0` samples from the current pixel position at major-axis offsets 8, 16, 24 and 32. Let `D = max(abs(dx), abs(dy))`. An offset below `D` uses `start + delta × offset / D` with signed integer truncation. The first offset at or above `D` uses the exact endpoint and ends the loop. A nonzero move omits the starting point. A zero delta checks that point once. A call with `D > 32` still checks only the first four offsets.

The helper converts each sample to a 32-pixel tile and subdivision `((x >> 3) & 3) + 4 × ((y >> 3) & 3)`. Out-of-grid samples and missing cells fail. `0x43E320` checks the tile's `0x00020000` flag and the low bit for that subdivision. When terrain passes, it locks the cell region and traverses the tile's resident list. It skips the mover at `0x43E3E4` and calls each other resident's slot `+0x38` at `0x43E3F5`. The ordinary player, race-one monster, inactive race-six monster and kind-three service actor slots all point to `0x40ABB0`. This predicate compares the sampled subdivision with the resident's `+0x158` subdivision. HP, KO, Z and ordinary map aliases do not affect this comparison once the entity is resident on the tile. The goal precheck at `0x438130` uses the same flag and subdivision bit but skips residents.

## Bounded detour search

After a direct step fails its probes, `0x43E470` calls `0x40DF10` with current mover and target X/Y. The context begins at `monster+0x264`. Initialization at `0x43CF41–0x43CF8E` supplies the mover, surface pointer and attack range squared. Search rejects an equal start and target or a terrain-blocked target before resetting the context.

`0x40E270` expands offsets in order `(32,0)`, `(32,32)`, `(0,32)`, `(-32,32)`, `(-32,0)`, `(-32,-32)`, `(0,-32)`, `(32,-32)`. Nodes stay on the 32-pixel lattice through the start and preserve both starting remainders. An ordinary neighbor requires the same sampled collision check as a direct step. The diagonal tests its own line alone, with no separate flanking orthogonal probes. A zero-heuristic node at the exact goal can skip this segment test at `0x40E332–0x40E364`. The goal already passed its terrain precheck.

For bounded ordinary coordinates, the heuristic is `(max(abs(dx), abs(dy)) << 16) + dx² + dy²` in 32-bit arithmetic. Each edge adds `0x10000` to cost for diagonal and cardinal movement. The coordinate lookup list sorts by unsigned heuristic. The frontier sorts by unsigned `cost + heuristic`. `0x40E5A0` inserts before equal keys in both lists. Revisiting a coordinate with lower cost changes its parent and total. A still-open node keeps its existing list position. A popped node propagates the lower cost to its recorded children via a LIFO worklist at `0x40E4E0`.

The search evaluates the root first. At a point within `max(attackRange², 2304)` squared distance it probes the sampled line toward the target. Successful probes choose that point. The last probe still checks at most 32 pixels, and the ray or goal does not get appended to the route. Root success gives no replay point and returns false.

After a failed finish test, the search keeps the latest evaluated node whose heuristic is at most the previous best. It expands the first 50 evaluations. At evaluation 51 it can return the retained partial path without expanding that node. Earlier frontier exhaustion clears the search and fails even if an explored node had made progress. The chosen node needs a parent. Search reverses the parent chain and omits the root. The head becomes the first motion point, then `0x43E880` advances one absolute X/Y point per successful replay. Smoothing is absent.

## Replay and failure

Replay converts each absolute point to a delta against the current mover position. It repeats no terrain or resident probe. The movement installer still checks source and destination cells and signed-byte delta bounds. A cached cardinal step uses the base interval. A cached diagonal uses `14 × base / 10`, with integer truncation. A newly found diagonal also scales the base interval. A newly found cardinal preserves the interval already computed for the rejected direct step, which can be shortened near the target.

The ordinary attack-to-chase transition at `0x43D63E` sets the invalidation bit at `monster+0x28C`. The next chase calculation clears the old path before probing. Movement of the same target alone does not invalidate cached points. Failed step calculation or installation calls `0x4925C0` with `(dx 0, dy 0, stop 1, mode 0)` at `0x43DEBA`. On a valid cell this produces S2C 37 `dbbb {monsterRuntimeId, 0, 0, 0}`. The AI removes the selected hostility entry and clears the target at `0x43DED1–0x43DEE1`. The target setter resumes roam without choosing another contributor or establishing a successful move deadline. The context owns allocated nodes until reset, exhausted replay, or monster destruction.

## First authored chase lane

Use monster `(128,128)`, target `(200,128)`, attack range 32, retained sight at least 96 and `(mspeed 20000 320)`. With clear east samples, step deltas are `(32,0)` and `(8,0)`. They send S2C 36 mode 1 at X160 then X168, with movement and action intervals 320 ms then 80 ms. A later due state-2 pass sees range equality and enters state 4 before any swing.

A player previously resident at `(136,128)` can block the only east exit on an authored one-subdivision clear stripe before acquisition. After selecting that player, use the ordinary movement route to retreat to `(200,128)`. A process fixture must establish player placement before generation or derive the chase start from observed motion. Component fixtures can set clock and coordinates directly. Collision cases include different and equal subdivisions in one tile, mover-only occupancy, the global monster barrier, the selected subdivision bit, out-of-grid samples and a missing cell.

## Matching-original runtime verification

The fingerprinted Clean Repack process passed straight, blocked, and detour cases on authored terrain. In each case the first player entered before generation and blocked the creature's only roaming exit while acquiring hostility. The straight case sent the expected `(32,0)` and `(8,0)` in run mode 1. The blocked case added one low subdivision barrier at `(144,128)`. It sent S2C 37 with both deltas and mode zero and stayed quiet when the player returned to attack radius for 1,150 ms. The detour case used the Y120 start to pin a diagonal exit until retreat to `(200,128)`. The original replayed `(32,-32)`, `(0,32)` then the final direct `(8,0)`, all in run mode 1. The original measured 479 and 345 ms between detour moves, then 121 ms from the final move to the first renewed attack. In both moving cases the monster again inflicted an exact 25 HP on a successful normal strike. All three cases saved the retreat position and the exact net HP from observed events. [Reference contracts](../../tests/parity/traces/README.md#monster-chase)

All three cases passed on the original and both standalone Win32 builds. The normalized packet contracts matched the archived reference byte for byte. The fixed parts of each logout save matched on every run. The HP field was checked against each run's hits and passive updates before normalization.

| Interval | Original | Debug | Release |
| --- | --- | --- | --- |
| Straight full step to shortened step | 342 ms | 342 ms | 342 ms |
| Straight shortened step to first attack | 124 ms | 124 ms | 123 ms |
| Detour diagonal step to cardinal step | 467 ms | 465 ms | 465 ms |
| Detour cardinal step to shortened step | 341 ms | 343 ms | 356 ms |
| Detour shortened step to first attack | 129 ms | 125 ms | 125 ms |

Separate runtime fixtures still need to cover diagonal corner and symmetric tie choices, capped partial paths, replay past changing occupancy, and cross-cell visibility. Aggressive acquisition, other AI subclasses, unusual modifiers, score overflow and malformed movement-speed input remain open.

The executable and active IDB matched in 24 half-open ranges. These include the parser `0x437310–0x437AD6`, defaults `0x437110–0x437251`, interval getter `0x43D480–0x43D503`, search `0x40DE70–0x40E12C`, path methods `0x40E130–0x40E6ED`, resident query `0x43E320–0x43E46C`, step and replay `0x43E470–0x43E8B5`, and all four verified resident slots. [Range offsets and hashes](../reverse/monster-pathfinding-evidence.json)
