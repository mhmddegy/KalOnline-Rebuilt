# Ordinary monster movement evidence

The matching Clean Repack input has SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The active IDB points directly to that executable. Ordinary chase, bounded detours, roaming, aggressive acquisition and movement scene updates are implemented within their recorded scopes. Nonneutral movement states and other subtypes remain open. [Retaliation](MONSTER_RETALIATION.md) · [Roaming and acquisition](MONSTER_ACQUISITION.md)

## AI state and cadence

The race-one real-monster vtable at `0x4B91D8` dispatches AI to `0x43D060`, attack state 4 to `0x43D510`, and roam/chase states 1/2 to `0x43DBC0`. Movement uses its own unsigned deadline at monster offset `0x22C`. The next-action deadline is offset `0x1D4`. The 30 ms manager visit is already recovered in the retaliation contract.

In chase state 2, `0x43DD68` waits for the movement deadline. A different map or distance beyond the squared retained sight radius removes the selected hostility entry and target at `0x43DDEF–0x43DDFF`. Reaching the inclusive attack radius changes to attack state 4 at `0x43DE43`; that pass does not swing. Outside range, it obtains running speed through virtual slot `+0x98` with argument 1, calculates a step with `0x43E470`, and submits the step through `0x4925C0`. A successful chase move sets both movement and action deadlines to the current clock plus the returned step interval at `0x43DEF5–0x43DF07`. Failure requests a zero-delta stop and releases the current target at `0x43DEBA–0x43DEE1`.

The neutral movement-speed getter `0x43D480` reads template dwords at `0x104 + 4*mode`. A positive modifier divides base speed by `(100 + modifier)/100`; a negative modifier multiplies it by `(100 + abs(modifier))/100`, preserving the original integer operation order. The parser reads `(mspeed walk run)` as raw integer intervals and initializes both to zero. [Interval and pathfinding recovery](MONSTER_PATHFINDING.md)

## Chase step and collision

The direction lookup at `0x4D6E60` contains 33 pairs. Index `floor(32*minor/major)` chooses a signed direction with maximum length about 32 pixels. `0x43E470` uses that table when farther than `attackRange + 32`. Nearer targets shorten the move to approach the attack radius and scale the movement interval by the chosen major-axis displacement. Horizontal and vertical sign come from the target displacement.

Existing path points are consumed first. A diagonal path point scales the interval by `14/10`. A newly calculated blocked step invokes the separate pathfinder at `0x40DF10`. The bounded search, queue ordering, corner exception, absolute replay and failure effects are recovered separately. [Pathfinding](MONSTER_PATHFINDING.md#bounded-detour-search)

The straight-line check `0x43E1C0` samples at 8, 16, 24 and 32 pixels, stopping at the endpoint for a shorter move. It rejects out-of-grid positions. The cell check at `0x43E320` rejects attribute mask `0x20000`, the selected 8-pixel subtile bit and a colliding resident reported through its virtual `+0x38`. The rebuild includes resident-aware sampling; native checks cover changed occupancy, and ground items retain their recovered nonblocking trait. Wider matching-original resident-collision cases remain open.

## Scene packets

`0x4925C0` rejects deltas outside signed-byte range and logs `invalid monster move(%d : %d, %d)`. It checks both map cells before mutating position, updates facing through `0x40B180`, and reinserts the resident into its destination tile.

The raw instructions at `0x492822–0x492849` push the final caller mode, delta Y, delta X and runtime ID, then format `dbbb`. Opcode is `36 + (stop != 0)`. Thus normal movement is S2C 36 and a stop is S2C 37, carrying runtime ID, signed delta X/Y bytes and the movement mode byte. The chase caller supplies stop 0 and mode 1. This final byte is not a Z displacement.

The scene writer sends remove 56 to old-only sight, create 51 to new-only sight and the movement frame to overlapping sight. All use the ordinary 25-tile rectangle. The movement writer constructs a fresh create from the new coordinates and current monster properties. Cross-cell visibility and packet ordering need dedicated runtime comparisons.

## Rebuilt and runtime verification

Both standard Win32 solution builds generated EXE, PDB and MAP outputs. Both native suites passed all ten scripted groups, including clear chase with exact 320/80 ms boundaries, diagonal direct steps, old-only removal, new-only creation with current HP, blocked stop and target release, and a successful detour replay after an entered player moved onto its stored samples. The implementation preserves the original ordered bounded search and uses absolute cached points without a new collision probe on replay.

The matching original and both standalone builds passed straight, blocked and successful detour cases. All nine normalized contracts matched the [archived reference](../../tests/parity/traces/README.md#monster-chase). These cases validate actual IDs, event-derived HP and full retirement saves before normalization. The scoped timing observations and remaining original-runtime gaps are in [pathfinding](MONSTER_PATHFINDING.md#matching-original-runtime-verification).

The focused Auth/Data regression in `mainsvrt-data-session-6ab96fae42ae434fbad55b5d5c630ba6` passed both current Main harness configurations against the rebuilt Release peers. It verified stat and Vitality progression, manual equipment, monster promotion, saved-position travel and exact disposable SQL readback and audit order. Chase itself uses synthetic loopback peers in the dedicated native and standalone cases.

## Roaming and remaining evidence

Roam state 1 uses `0x43E070` for two inclusive random draws from 0 through 64, subtracting 32 from each, then normalizes with the same direction table. Both zero rejects the attempt. An accepted candidate increments the DWORD counter and stops when its low two bits are zero. Any failure decrements that counter, including a candidate rejected before incrementing. A stop still carries the movement delta and delays the next walk by 20,000 ms. Successful ordinary roaming uses the walking interval. AI2 acquisition after a stop calls `0x43E8C0`; the rebuilt flow, native boundaries and original process comparisons are recorded in [roaming and acquisition](MONSTER_ACQUISITION.md).

[Captured decompilation and comparisons](../reverse/monster-motion-evidence.json) includes the direction table and half-open raw PE/IDB comparisons. The following ranges matched: `0x43DBC0–0x43E06E`, `0x43E470–0x43E832`, `0x43E070–0x43E1BF`, `0x43E1C0–0x43E312`, `0x43D480–0x43D503`, `0x4925C0–0x493387` and `0x4D6E60–0x4D6F68`. The [pathfinding capture](../reverse/monster-pathfinding-evidence.json) additionally confirms `0x43E320–0x43E46C`, the parser, defaults and complete path routines against the original PE.
