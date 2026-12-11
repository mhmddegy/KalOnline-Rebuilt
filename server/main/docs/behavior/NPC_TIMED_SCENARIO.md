# Timed NPC activation

Active Main IDA and the Clean Repack `MainServer - 3.exe` contain matching bytes in the ranges below. The x86 PE base is `0x400000` and its SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`.

| Address | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x4539A4` | 65 | `4098acc60d7486846ff8124b25783a66b857861b7216fd7f23f0a11ede33565b` | C2S97 dispatcher |
| `0x46CE20` | 116 | `72feae28e6232ed276c3622fd923b94dc0f4277f73091ffe5b6da3864fe8c1d3` | NPC lookup and proximity |
| `0x448E10` | 80 | `d539608024118214532095cb49e3cb8d36921ebc9915138c9f36b3176ede2cb3` | Kind-6 constructor |
| `0x4B9C70` | 216 | `0870d9fe351ba96f217ba5093a962671ffea5d7971a1ae70faac0b24f1f67dd6` | Kind-6 vtable |
| `0x449C80` | 250 | `abb27662f3469753cdb245db044f4bea415d7c2cec6989fa30693ead2421fbf9` | Activation, item debit and results |
| `0x449BF0` | 144 | `68623dc0a7f027966bfc6369ee07eb20fef8ab277cb42371be7b72983dd34cf7` | Deadline and deactivation |
| `0x448F10` | 109 | `cf8eab4c5faff3b81ac37718753ae51c689d57f89fcd60296cca424546977f24` | Original NPC timer startup |
| `0x4509F0` | 223 | `3344c978fe80be44c5c6124b759492d4c97ec316a815c724b07a5d2f83eaabbc` | Map-wide player notification |
| `0x449220` | 59 | `4030d13df6021bb14e172e61f0a3b272ef6c5039f1ee1974a152c19daf2a9ef9` | Actor General State set and sight |
| `0x4418E0` | 58 | `c0bc2e4334cf6a442fe6161e5cd439709509952c8c584114ce874b04531d8bcc` | Actor General State clear and sight |
| `0x4491B0` | 108 | `88ec21d963c8748d0401ca493df62673bd9b275a6aa638e8912a58f433a58304` | S2C52 actor appearance |
| `0x45DA90` | 172 | `2dae000d3f4c83a72fc4037dd5dc8d81b95c42e711e542f3c3afa795c369cc09` | Owned inventory unit debit |
| `0x45D1E0` | 127 | `2e71d1ae7c20133445dfd5eda8c12502f45f4c81b7f4ea1a7a29475690c88097` | First owned row meeting prototype/count |

The configuration key `scenario` resolves to selector108. Its two integers go to placement offsets `+0x58/+0x5C` at `0x44829D/0x4482B6`. The constructor copies them in the opposite offset order into its object, making the first integer duration in seconds and the second required prototype. The supplied Country2 kind-6 records use `(scenario 30 760)`. The vtable maps the existing C2S22 page and positive-HTML proximity to `0x449260` and `0x448820`. NPC scene publication uses `0x4491B0` and sends the live General State DWORD after direction, with a final zero DWORD.

The C2S97 NPC action routes outer mode0 through the actor's virtual `+0xD4`. Kind6 at `0x449C80` reads the inner action byte and returns quietly when it is zero or the actor's General State bit16 is set. `0x449CE7` consumes one owned unit of the configured prototype with reason9. The scanner of `0x45D1E0` tests signed quantity and chooses the first matching inventory row. Refusal privately sends S2C68 `bw {115, prototype}`. Success applies actor state16 through virtual `+0x64`, publishes S2C46 `dd {actor runtime ID, state}` to nearby players, stores `GetTickCount() + 1000 * scenarioSeconds` as a DWORD, then sends S2C68 `bw {116, low16(runtime ID)}` to players on the NPC map. The latter receiver list uses loaded player objects and tests map at `player+0x13C`. The actor ID used for the notice comes from `actor+0x1C`.

The NPC timer starts at `0x448F79` with 1000 ms and kind1. The kind1 callback at `0x4485C0` calls virtual `+0xCC` and schedules another one-second visit. The kind-6 virtual at `0x449BF0` first handles pending actor removal, then reads the tick and uses an unsigned `now >= deadline`. On expiry it publishes state0 through virtual `+0x70`, zeroes the deadline and follows with map-wide S2C68 `bw {117, low16(runtime ID)}`. No extra Auth or Data message occurs at deactivation.

The first implementation covers ordinary entered stationary actors and configured prototypes that use existing generic inventory consumption. Other item factory callbacks, loaded-only C2S97, actor removal while active, original timer phase and simultaneous expiries remain outside the first runtime comparison. The rebuild visits active deadlines on its existing one-second world recovery callback.

Run `Compare-Bootstrap.ps1 -VerifyNpcTimedScenario -CasePattern running-client-npc-timed-scenario` with the matching reference and both rebuilt images. Two normally entered players validate the HTML page, quiet modes, one final-token debit and exact Data3 reason9, ordered nearby state changes, distant same-map notices, a quiet active repeat, bounded two-second expiry, private missing-token feedback and complete retirement. The fixture records raw wire, decoded bytes and elapsed time. It binds the actor's full ID for S2C46 and its low word for the notices before normalizing either field. Runtime comparison remains pending.

Bounded Original/Debug/Release two-client activation and expiry comparison passes; [proof](../reverse/npc-timed-scenario-runtime/README.md). Original timer phase remains open.
