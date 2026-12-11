# Guild chat

The matching Main `MainServer - 3.exe` SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Read-only IDA and the independently mapped PE agree for these ranges at image base `0x400000`.

| Range start | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x4535F1` | 72 | `7b5ffa06dd1fd35afbbf3158e5333352f1cfac498b0e8fe8e48108f28e881298` | Entered C2S17 dispatch and bounded string |
| `0x460A50` | 1451 | `ecc8c5608bd31b9032da84b0dfe97e8fb8bdbc0f83fb07f8ce858e8b2f1945d1` | Shared chat deadline and route |
| `0x460D30` | 88 | `7c409172c9b466ba796e26a4f552056eb3fe4ecd56be279b016f32c71d655790` | `$` retained-guild chat packet |
| `0x46AAD0` | 65 | `dc0c3e09385255ad1d90068c5a4ef4d39c16c89ef6b6c60b13236662acb5de8f` | Retain the character's guild |
| `0x416CB0` | 49 | `6ab122f6a84f8ffb1d4381fe885eda114a5c2f9420a3f4202faa3ff2c415fd40` | Guild send under read lock |
| `0x416CF0` | 128 | `dcf58105f3bcf651e1dd20e8479cdfd2162191ef7f01a0df854837de48329f3b` | Linked member iteration |
| `0x412210` | 725 | `2ed454c01afcac903e4f874f2a6bca397f934dc8a591252e9e99e683fdfc6f9c` | Member links established during load |

Entered C2S17 reads a terminated string within a capacity of 129 bytes at `0x453607`. `0x460A50` uses the existing shared 1,000 ms deadline before selecting on the leading byte. A leading `$` retains the caller's guild at `0x460D33`. Missing association is quiet. With a retained guild, `0x460D53` builds S2C60 `ss {senderName, completeText}` with both NUL terminators and the `$` still in the text. There is no guild permission check or separate chat acknowledgment.

The null exclusion argument at `0x460D5E` admits the sender. `0x416CF0` walks the signed PID member tree and writes to each nonnull linked player. It has no rank, login-notification, map, proximity or recipient entered-state check. `0x457D4F` establishes membership during character load through `0x412210`, so loaded guild members can receive chat before entering. Logout removes the live member link. Foreign guilds and offline records do not receive anything. The route sends no Auth or Data request.

The rebuild keeps the shared chat deadline and codec, takes a snapshot of linked guild sessions under the listener lock, and checks the live sender and receiver ownership before queuing. It preserves the channel prefix and allows linked recipients still in the loaded phase. Bounded Original/Debug/Release runtime comparison passes; see [proof](../reverse/guild-chat-runtime/README.md). Actual client use, queue failures and concurrency remain open.
