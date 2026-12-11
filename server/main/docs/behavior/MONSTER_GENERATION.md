# Monster definitions, generation, and scene packets

The Clean Repack Main PE has SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The definition and placement loaders, generator clock, factory, both creature initialization paths, scene writers, and shutdown ranges below match the active IDB. The findings are static observations.

## Startup records

`Config\\InitMonster.txt` registers `monster` objects by definition index. `CInitMonster::Set` at `0x437310` reads the index, race, AI, level, base and flat properties, country mask, and behavior fields. Its `name` field reads a language-table key. The lookup at `0x437374` requires a nonempty name of at most 24 bytes. An invalid lookup logs `CMonster::Set() Invalid Name. (Name:%s)` at `0x4373A7`. The `country` clause sets one mask bit for each supplied value at `0x4379C2`. `CInitMonster::OnLoad` inserts by index at `0x437BFC` and rejects a duplicate with `CInitMonster::Onload() Duplicate Monster Data. (Index:%d)` at `0x437C15`.

The supplied definition file has 549 indexed definitions. Its flat numeric fields cover attack, defense, vitals, resistances, speeds and AI. Repeated `itemgroup` clauses are accepted. The `quest` and `skill` clauses can contain lists of subrecords, and `skillinfo` carries four values. These fields can be registered for startup while their AI, skill, quest and drop effects are recovered separately.

`Config\\GenMonster.txt` registers `genmonster` objects through `CGenMonster::Set` at `0x4384F0` and `CGenMonster::OnLoad` at `0x438710`.

| Field | Meaning |
| --- | --- |
| `index` | Monster definition key. The generator resolves it at spawn time. |
| `map` | Surface ID. The parser resolves it immediately at `0x43856C` and rejects a missing map at `0x438584`. |
| `area` | Signed generator key. A duplicate rejects startup with the original `CGenMosnter::Onload() Duplicate GenArea. (area:%d)` at `0x438755`. |
| `max` | Target live count for this area. The constructor starts both maximum and live count at zero. |
| `cycle` | Seconds multiplied by 1,000 at `0x4385F0`. The constructor defaults to 1,000 ms. |
| `rect` | Left, top, right and bottom tile coordinates. Each is multiplied by 32 to form pixel coordinates at `0x438611–0x438665`. |

The supplied generator file has 1,725 records, including 11 whose definition keys are absent from the supplied definition file. Startup does not fail for those references. The spawn call looks them up later and fails the attempt when no definition is found. Missing-map rejection remains a startup validation.

## Timed generation and ownership

The startup thread opens the object files at `0x4352F8` and calls `CMonster::Start` at `0x435317`, after starting the server and player service and before starting NPC, Castle and War. `CMonster::Start` schedules the generator callback with a 1,000 ms delay at `0x4390D9`. The AI and object timers are separate calls.

`CGenMonster::OnTimer` at `0x438770` reads areas in ascending signed key order and obtains a tick count for each area. A 1,000 ms cycle is due on every callback. For other cycles the callback skips an area while the signed 32-bit difference `nextTick - now` is positive at `0x4387F7–0x4387FF`. The constructor seeds `nextTick` from the clock at `0x43834A`, so an eligible area can fill on the first callback.

While live count is below maximum, the callback calls `CMonster::Create` at `0x43882D` and increments the count for each success at `0x438853`. The third failed attempt skips the rest of that area without updating the deadline. Reaching maximum, or already being full, sets the next deadline to `now + cycle` at `0x438822`. The callback re-arms itself for 1,000 ms at `0x438874`. `CGenMonster::Stop` sets the stop flag and clears area records at `0x438959–0x4389EC`. `CMonster::Stop` stops the generator before draining active creature objects and finally releases the definition map at `0x43913B–0x4391E7`.

`CGenMonster::GetGenTile` calls `Random(min, max)` once per axis at `0x438912` and `0x438923`. `Random` at `0x406E10` returns the minimum when `min >= max`. Otherwise it chooses an inclusive pixel range. A fixed rectangle therefore gives an exact position without drawing from the random stream.

`CMonster::Create` at `0x439FB0` first tests the position with mask `0x20000` at `0x439FD5`. The tile test at `0x438130–0x438218` uses `32` pixels per tile and also gates on the selected 8-pixel subtile bit. After a valid tile and a matching definition, it checks the country mask at `0x43A057`. A country mismatch returns success at `0x43A063` without creating a creature, so the generator consumes a population slot without adding a resident. A matching country constructs the appropriate subtype, initializes its position and properties, inserts it on the surface at `0x43A0EA`, and broadcasts creation. Placement uses the same head-first tile list as players and service actors. Multiple residents can occupy the same tile. [Surface attributes](WORLD_TILE_ATTRIBUTES.md)

Runtime IDs come from the shared `CBase` counter at `0x402137–0x402140`. The existing rebuild uses its own scene ID sequence. An incremental implementation can allocate monster IDs in that same world allocator so player, service actor and monster IDs remain distinct. Keep generated area state and live monsters separate from loaded definitions. Represent monsters as their own scene resident kind and retain the existing player-only population count. A moving viewer only changes its sight of the creature. It does not alter the area's live count.

## First creature subtypes

The race-6 factory branch at `0x4395CB` constructs `CMonsterInactive`. Its initialization at `0x4411A0` copies the configured base properties and sets current HP equal to max HP. With no modifiers or other effects both equal the configured HP. `CChar` supplies direction 1 and zero general and magic state at `0x40AAD4–0x40AB91`. The ordinary monster constructor initializes guild and operator IDs to zero at `0x439099` and `0x4390A6`. The race-6 vtable at `0x4B82A0` routes both AI timer slots to `0x43A620`, which checks removal state without taking movement or attack actions. This permits an inert generated fixture through the normal timer, tile and visibility paths. The subtype has a separate damage override at `0x441030`. Combat is outside this fixture.

Race 1 with AI 1 or 2 selects `CMonsterReal` at `0x4393BA`. The supplied generator file has 661 areas referencing these definitions. `CMonsterReal::SetProperty` copies base and flat properties at `0x43CEC6` and `0x43CEE0`, revises totals at `0x43CF19`, and initializes pathfinding and skills at `0x43CF47` and `0x43CF59`. Its initial max and current HP with neutral flat and percent modifiers are `configuredHP + 52*level/3 + 2*HTH*HTH/10 + 115`, using signed integer division. The level contribution is at `0x40AE44`, the remaining terms at `0x43AF41`, and the initial current value at `0x43AF6F`. Its removal decrements the owning area's live count at `0x43D04A`. The property and packet models can be recovered separately from pathfinding, skill execution, combat and death. Real race-1 areas require those services for sustained runtime parity.

## Create and remove packets

Generation broadcasts S2C 51 at `0x43A1DE`. For existing creatures, world entry calls `CSMap::SendCreateInSight` at `0x458437`. The tile scan uses the normal 25-tile sight rectangle and calls the resident's virtual create writer at `0x49097A`. `CMonster::SendCreate` at `0x43A4D0` and `CMonsterReal::SendCreate` at `0x43AAC0` both use `wdddwdddIsbds`. The real subtype can follow the create with a movement-speed modifier notice when its modifier is nonzero.

| Frame offset with empty strings | Wire field |
| ---: | --- |
| 3 | Monster definition index, word |
| 5 | Runtime ID, dword |
| 9 | X, dword |
| 13 | Y, dword |
| 17 | Direction, word |
| 19 | Current HP, dword |
| 23 | Maximum HP, dword |
| 27 | General state, dword |
| 31 | Magic state, 64 bits |
| 39 | Guild name, NUL-terminated |
| 40 | Race, byte |
| 41 | Guild ID, dword |
| 45 | Operator name, NUL-terminated |

The empty-name form is 46 bytes including the frame header. A null string argument writes one NUL at `0x496DE6`. A viewer leaving sight invokes `CMonster::SendDelete` at `0x43A4A0`. Its exact frame is `07 00 38` followed by the four-byte runtime ID. Scene retirement for actual creature death and operator shutdown requires separate traces. [Scene traversal](SERVICE_ACTORS.md#actor-announcements)

## Proposed fixture

Use a generated surface with clear attributes, a configured language key 1, and a race-6 definition. Place it on the horizontal sight boundary of a character entering at pixel coordinates `(96, 128)`.

```text
(monster (name 1) (index 60001) (race 6) (level 1) (hp 25) (country 1))
(genmonster (index 60001) (map 0) (area 1) (max 1) (cycle 1) (rect 28 4 28 4))
```

Start the generator after object load, advance the timer, and verify one creature at `(896, 128)`. The decoded create header is `2E 00 33`. The definition word is `61 EA`, X and Y are `80 03 00 00` and `80 00 00 00`, direction is `01 00`, and both HP dwords are `19 00 00 00`. The frame also carries race `06`, zero states and guild ID, and two single-NUL names. Capture the assigned ID. Moving the viewer one tile west should produce opcode 56 for that ID. Moving back should resend the same 46-byte create. A second timer callback must not duplicate a full area.

Exercise an already entered viewer when the timer creates a new resident, and a later entry when the resident already exists. Use generated cases for duplicate definitions and areas, a missing surface, missing definition, country mismatch, blocked tile, and the three-attempt retry. Verify the generator releases its timer and owned state on stop. These actions can run through the normal session without a monster combat command or a database write from the generator. Exact original IDs, seeded nonfixed placement, cross-boundary combat and matching-original runtime traces remain open.

## Rebuilt generation and sight

The application registers the definition and area files as startup data. The listener owns the live world and starts generation on its normal wait loop. Each callback samples the clock per area. The area deadline starts with the listener's opening tick. The original seeds it when constructing each config record. Nonfixed coordinates use the same seeded random stream as greetings, and fixed coordinates leave it unchanged. Shutdown invalidates pending generation callbacks and clears area state and monster residents.

Both Win32 component suites checked signed area ordering, clock wrap, inclusive coordinates, the cumulative three-failure limit, and successful area occupancy without a resident. The scripted session checked a timer broadcast to an entered player, a later player's scene, exact remove and recreate packets with the same runtime ID, and a later timer callback without duplicates. It verified the inactive monster's 25 HP, the ordinary fixture's 169 initial HP, and silence from the blocked, ineligible-country and missing-definition areas. The reward-free ordinary death fixture verifies release of the owning slot and one replacement at the unchanged deadline. Ordinary AI, movement, attacks and broader original generation runtime coverage remain open. [Ordinary death](ORDINARY_MONSTER_DEATH.md#rebuilt-verification-and-limits)

Both Win32 component suites also loaded disposable copies of the supplied definition and area files using the supplied Korean language table. The loader accepted 1,725 areas, retained the sampled ordinary and inactive definitions, and left only the 11 references to missing definition 298 unresolved. The smoke fixture loaded configuration without starting the generator. The original hashes matched before and after.

| Supplied input | SHA-256 |
| --- | --- |
| `Config\InitMonster.txt` | `6087E406C1C546D5AD29A51B29E7C7D12B6EBB4416ACD4CA36EC6CFB8502315D` |
| `Config\GenMonster.txt` | `3B59D237A2F246F0E3AE647FE994319EA85775A1C63F3764F446145744A7289A` |
| `LanguageM_kr.txt` | `0140AFCD48E128FBD4819CA37FC08BA2199F1BAC149D92CCDE5D801D73FB2451` |

The ordinary and generic skill, stat, and wider rebuilt-peer regression lanes passed after the RNG ownership and world scene changes. The monster fixture uses a scripted DB peer and sends no persistence operations for generation or sight.
