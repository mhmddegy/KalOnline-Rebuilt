# Random NPC travel

The static reference is the matching 32-bit MainServer - 3.exe, image base `0x400000`, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The read-only IDA bytes agree with independent PE section mapping.

| Range start | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x4539A4` | 65 | `4098acc60d7486846ff8124b25783a66b857861b7216fd7f23f0a11ede33565b` | C2S97 dispatcher |
| `0x46CE20` | 116 | `72feae28e6232ed276c3622fd923b94dc0f4277f73091ffe5b6da3864fe8c1d3` | NPC action and retained lookup |
| `0x448C80` | 80 | `e5a643f557338d61b029996d596f5779e9ae46a628e2540c9118f668df951c70` | Kind 5 constructor |
| `0x4B99AC` | 28 | `64d2a69a52ea963f9892f2c74009a8fdaad3e177c0afae69c3956fbd6a2f052d` | Kind 5 proximity and action slots |
| `0x4482FC` | 133 | `d636671c6f69d57d017e756f8197c58b157c0e550cdc2037579bf483f2aa89aa` | Six authored teleport rows |
| `0x449AE0` | 260 | `65e368fb0f1dadd43a1a66998cb9f0e8ddaa4ef67afb337971113514dccb1dec` | Random travel selection |
| `0x448820` | 73 | `ff3c81f609f0916c35f076287bd86f3c0ba8fec5b91c01d2aa3dc4e14a0c372f` | Standard NPC proximity |
| `0x406E10` | 41 | `a1deec01793ea19149d66e9da785fb43d2f58b9169dcf2c272c9400ae6d590b5` | Inclusive RNG |
| `0x45CC90` | 232 | `663b15feaa9a5197830da85e8cbda95095be70bdb2957182f89b6f64d8724a2c` | Offer and map response |
| `0x45CD80` | 101 | `83fbc326b9dd9365c0b44c17acb4b7e3ad38dc8adfcf2c5d254e389146960a4b` | Pixel and cell validation |
| `0x45CDF0` | 82 | `f61bd7eff355c84a6da103357abbf224f272284e630d8e5ba2f61aae8e96574c` | Allocated cell without extra attribute requirement |
| `0x449260` | 52 | `1e4871824d2735de17241f2c074c48003c6475705bc38608aa4a635bda9ebed5` | Standard NPC page |
| `0x447EF2` | 109 | `f52584901333e1d4708f3878bc8e61714dbaf3591984989f81dcfec141a7cc9c` | Zero default array and count |

The kind-5 placement owner at `0x448C80` keeps the generated record's destination count, six map integers and six X/Y pairs. `0x4482FC` takes the first six `(teleport map x y)` rows in file order and stores raw signed integers. `0x447EF2` initializes the backing slots and count to zero. The supplied configuration contains kind-5 placements with one, multiple and zero destination rows. The guarded fixture supplies independent synthetic placements and maps.

C2S97 at `0x4539A4` decodes `db {NPC runtime ID, mode}`. `0x46CE20` looks up that active actor and calls its proximity virtual at offset `0xBC`. Kind 5 resolves to `0x448820`, which requires positive HTML and a distance of at most 64 pixels on each axis. Mode zero invokes virtual `0xD4`, which is `0x449AE0` for kind 5. The target is released after the call. The same actor's normal C2S22 page virtual at `0x449260` sends S2C74 containing its HTML ID. Other concrete kind-4 and kind-6 action owners are separate.

At `0x449B01` the kind-5 owner reads an additional byte and stays quiet if it is zero. It selects the destination by `Random(0,count-1)` in file order. `0x406E10` uses one unshifted server draw modulo the inclusive width when the low endpoint is below the high endpoint. Zero or one authored row selects slot zero without an index draw. With no row, its zero-initialized fallback is map 0 and center (0,0). A negative base X or Y stops without the coordinate draws. Otherwise the owner makes two more inclusive draws for X, then Y, within 32 pixels of each center. There is no redraw if the result is outside an allocated surface cell.

`0x45CC90` takes a destination map and a pointer to the selected coordinate pair, with the remaining two arguments zero. Map -1 logs the standard PID/UID diagnostic. Other coordinates must lie inside the selected map's cell grid and resolve to an allocated cell. No tile mask is required for this call. After the internal travel-state clear it records map/X/Y and sends S2C70 `bdddb {map,x,y,0,0}`, then the S2C22 map-state pair. Ordinary C2S18 confirmation applies the client's Z and updates the scene. The route takes no fee and sends no immediate Data write. Normal retirement saves the final location through Data2.

The first implementation covers entered, stationary kind-5 actors, static page/proximity, scripted random offers and ordinary travel acknowledgment. The original C2S97 dispatcher has no local entered-state condition. Loaded-only calls, other NPC virtuals, active travel interaction flags and non-neutral map-state variants require separate coverage. Independent process runs can choose different random points. The comparison keeps the raw frames and verifies every selected coordinate against the supplied destination ranges before normalizing them.

Run `Compare-Bootstrap.ps1 -VerifyNpcRandomTravel -CasePattern running-client-npc-random-travel` with the matching reference and rebuilt images. The entered player discovers a stationary kind-5 NPC and requests its page at the inclusive diagonal boundary. The fixture checks that an unsupported mode, a zero action, a non-NPC target and a player 65 pixels away stay quiet. After the player returns to the boundary, it checks the offer and ordered map state. Both authored destination ranges lead to the same visible guide. The fixture declines the first acknowledgment, then accepts using Z123, checks the guide and compares the complete Data2 save and Auth retirement. It keeps decoded client frames, client wire frames and raw peer bytes. The normalized contract binds runtime actor IDs and clears only the independently validated random X/Y fields. Original and rebuilt process results are pending.


Bounded Original/Debug/Release process comparison passes; [proof](../reverse/npc-random-travel-runtime/README.md). Wider routes/failures remain open.
