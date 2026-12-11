# Paid area and global chat

The matching x86 Main `MainServer - 3.exe` has SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4` at image base `0x400000`. Independent PE section mapping matched the active IDA in the following ranges before implementation.

| Address | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x4535F1` | 72 | `7b5ffa06dd1fd35afbbf3158e5333352f1cfac498b0e8fe8e48108f28e881298` | Entered C2S17 scanner |
| `0x460A50` | 1451 | `ecc8c5608bd31b9032da84b0dfe97e8fb8bdbc0f83fb07f8ce858e8b2f1945d1` | Shared deadline, chat dispatch |
| `0x460AD0` | 279 | `bf7355d8422541422da823fbb0ebca8031eb83a7c9a865b586b10325c0b26ecd` | Exact slash branches |
| `0x45DA90` | 172 | `2dae000d3f4c83a72fc4037dd5dc8d81b95c42e711e542f3c3afa795c369cc09` | Inventory unit consumption |
| `0x45D1E0` | 127 | `2e71d1ae7c20133445dfd5eda8c12502f45f4c81b7f4ea1a7a29475690c88097` | Signed first qualifying inventory row |
| `0x4934F0` | 174 | `88f4dc02f7859d85c7d4025843a423a1d3e5a7b79b6c16c3ad27e4916d13f764` | Area player collector |
| `0x492440` | 104 | `a5e70d0a99949b61fa753c0b85a648b02be8e2fd05d6d50bfbd25b81b6046149` | Inclusive clipped tile square |
| `0x490A40` | 196 | `9d83361eca7ccc96e9b234b96c45f79482db1b47ff277b7d717300a6782c8df6` | Player-only collection |
| `0x4023F0` | 49 | `e797bbfe86136f15f8dff20dbe0c895075132a494ceaafada6acf15f6ce2389b` | Reverse collection chain |
| `0x450910` | 209 | `e63250ac5c3c8e4df84ea965b8794082c10815306d835eb4b9d7fa2eba257ed8` | All loaded players |
| `0x452360` | 559 | `8d10ebe9b84707b6eb53a5e0156497547e9e2cfaeee6f0f7bd240ae9aea73bc3` | Player list registration before entry |
| `0x438CE0` | 49 | `b0a24ae6a5a12e31cf1c94f62d00af4197dc90bd4ef5f3191736826d9111e243` | Append player registration |

The ordinary entered C2S17 path scans at most 128 message bytes and invokes `0x460A50`. Both shortcuts consume the same one-second deadline as local, private, party, guild and other slash text. The router checks the exact leading ASCII sequences `/y ` and `/s `, including lowercase and required trailing space. It sends the complete supplied text, including the prefix and subsequent spaces. A zero-length suffix is accepted when the third byte is a space. Other slash commands retain their existing dispatch.

At `0x460AD8–0x460B06`, `/y ` attempts one item513, then one item514 only if the first prototype has no qualifying row. At `0x460B8E–0x460BB8`, `/s ` prefers item515 then item516 by the same rule. The lookup at `0x45D1E0` tests signed quantity at least one while traversing the owned inventory tree. `0x45DA90` invokes the found item's quantity virtual with reason9 and delta−1. Ordinary General stacks emit S2C9 and Data8 for a remaining stack or Data3 for final deletion before announcing. Missing stock stays quiet and still consumes the shared chat interval. Neither shortcut tests country, level or System flags.

The area shortcut uses `0x4934F0` with radius50 rather than the ordinary local radius25. `0x492440` clips an inclusive square to the surface, and `0x490A40` collects player residents from shared tiles. The result list reverses tile traversal. The sender receives an echo and eligible entered players at exactly 50 tiles on both axes also receive S2C60 `ss {senderName, entireText}`. Loaded characters outside the scene do not receive the area announcement.

The global shortcut uses `0x450910`, walking the loaded player list in registration order including the sender and players who have loaded before entering. `0x452577` appends to the pending list when character registration succeeds. The global owner splices that list into the active tail before broadcasting. It sends the same S2C60 layout without map/range filtering. There is no Auth request or Data command beyond the owned item consumption.

The first rebuilt slice covers normally managed inventory classes and unique loaded names. Unsupported item virtuals and ambiguous duplicate name ownership remain separate. The guarded fixture will establish delivery, reason9 debit, and normal character retirement; actual backend durability and cross-socket delivery timing remain pending.

Run `Compare-Bootstrap.ps1 -VerifyPaidChat -CasePattern running-client-paid-chat` with the matching original and both rebuilt installations. The fixture authors four General prototypes, a sender inventory with both primary and fallback tokens, entered peers at 50 and 51 tiles and a loaded-only observer. It checks exact S2C60, reason-9 Data8 and Data3, the shared deadline, primary then fallback selection, the required space with an empty suffix, underfunded silence and Auth/Data retirement. Client wire, decoded bytes and peer frames are retained. The supplied Country2 config contains paid General definitions for 513 and 515. Their original paid-version audit and actual SQL behavior require a separate fixture.

Bounded Original/Debug/Release four-client comparison passes for authored Country1 tokens; [proof](../reverse/paid-chat-runtime/README.md). A separate Country2 composed test passes with rebuilt Main Debug/Release against rebuilt Data Debug/Release and the Auth fixture. It covers the supplied paid General 513/515 shapes, stack-to-deletion consumption, reason9/version SQL effects, area and global audiences, foreign rows, and cold selection. [Country2 proof](../reverse/paid-chat-country2-sql-runtime/README.md). Matching-original Country2 persistence, other paid item shapes, failures and concurrency remain open.
