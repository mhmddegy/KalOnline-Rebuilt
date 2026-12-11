# Shared Run skill

## Original evidence

Clean Repack `MainServer - 3.exe` SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`, x86 at `0x400000`. The following active IDA ranges match the freshly hashed, section-mapped PE. The supplied skill definitions label index0 Run for each of knight, mage and archer, configured with initial MP6.

| Start | Bytes | SHA-256 | Role |
| --- | ---: | --- | --- |
| `0x4AE94F` | 64 | `92e40d337872aa7e2a8897faf819cec4cdbdb43314ce926dd2a027e81dbc94b3` | Knight Run registration |
| `0x4AF817` | 64 | `68f84b1c1f4bafd38b8d28c5d4fa2b1d4deb523ede93dd3c0d11547f812cd3fa` | Mage Run registration |
| `0x4B10B3` | 64 | `3cb0acced4dbc730de1ff9e8b277ac56aa571d7054e90e8e454f92ed74823762` | Archer Run registration |
| `0x48DCD0` | 31 | `98cb4032f6ec5e99769d9878da69e0c9bd53a78cb3fcc5d2d95976e85d64507e` | Shared Run prototype |
| `0x4BC440` | 92 | `9de5e871b77a0e7327fc7de67017f80c326e514452cafe0fdf9d88a5143babd5` | Run vtable |
| `0x481210` | 283 | `ab3036a8d933bd3266d24335aea129f119bbae7a7e40727e6a0e21bf0b65c6cd` | Run toggle, cleanup and initial payment |
| `0x46BD80` | 58 | `4b5264ac2bab12a32ebe701cec8620d162e42c5eb3388c46d8b857226ece8585` | Original equipment-slot 13 gate |
| `0x43CE00` | 150 | `8e332128d1cb85aec68b1bcef74bd010908585b8c0b5db0fece3f06f763b3cec` | Sight magic state apply and clear |
| `0x4642B0` | 235 | `ab1a93a73c7522a3a901a2dc81c13481fd634e363440768a8c92e4f6fba584e5` | Neutral rest stop and cleanup |
| `0x452889` | 77 | `52efb5c8e7e8d49cc24f741870785295a89a283f564976de9baa5f8fb0df00e4` | Periodic Run charge and exhaustion |
| `0x47FBB0` | 65 | `1df1e9062380c4c89dad1abfaaa0fb7484674b64f826d8511dc52f4df6009387` | Learned-slot entry |
| `0x406970` | 15 | `a9268d69d88a20b33b348e65ae54c795c6e8e81cdeab5cc89b0b2cd3404c455b` | True preparation callback |
| `0x48EFB0` | 19 | `1b3970d8fb9f8abc89279ab874a806c79b18174d7234b04aacfb8b21fdcf5497` | Configured MP getter |

## Cast and visit

C2S16 dispatches the learned slot through `0x47FBB0`. Index0 reads one additional mode byte at `0x48122A`. A nonzero value begins running only if the actor's ordinary magic mask1 is clear, signed current MP meets configured cost, and the slot13/riding predicate is false. A zero value clears mask1 only if already running. Repeated toggles are quiet. C2S43 index0 uses the ordinary preparation callback.

On begin, `0x481299/0x4812C0` remove type2/mask8 and type12/mask0x2000 if present. `0x4812D1` then sets mask1 and broadcasts S2C71 `dQ {actor,magicState}` around the actor. The next call to `0x4642B0` stops ordinary rest, preserving its shop guard and any rest buff cleanup. The final initial payment is the configured cost via private S2C69 `bw {8,MP}`, including a zero-cost configured case. There is no skill-result frame, skill cooldown advance, random draw or immediate Data write. Manual stop only publishes the changed S2C71.

The ordinary player visitor branch at `0x452889–0x4528D4` runs after standing and resting recovery. While mask1 is set, signed MP at least6 is decremented by exactly6 through the ordinary property8 route on each visit. Below6 it clears mask1 through the sight writer and leaves MP unchanged. At exactly6 the actor spends the six and remains running until a later visit has insufficient MP. The configured initial cost does not alter this hard-coded periodic rate. Entered appearance carries the current ordinary magic state. The neutral movement owner uses the existing coordinate and visibility path without a new server speed multiplier. Retirement saves remaining MP through the existing property row.

The rebuild uses the existing type12 removal and rest cleanup owners. The type2 cancellation and slot13 condition are outside the supported neutral lane because those player effect and equipment producers remain unrecovered. Original, Debug Win32 and Release Win32 matched the two guarded class0 profiles across 56 normalized records. The cases cover unlearned refusal, preparation, manual stop, duplicate silence, rest cancellation order, nearby audience, timed drain through MP0 before exhaustion, and exact retirement saves. The drain fixture authors an initial cost of151 to isolate the fixed periodic cost. Both Win32 builds were warning-free and both native suites passed 45 groups. Type12 replacement, movement while running, class1/2 runtime cases, actual SQL and failure paths remain open. [Comparison traces and timing](../reverse/run-skill-runtime/README.md).
