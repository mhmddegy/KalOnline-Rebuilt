# Guild daily message

The active IDB and matching `MainServer - 3.exe` agree in six complete functions and two dispatch spans. The original PE SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. All addresses use image base `0x400000`.

| Range start | Bytes | Matching SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x454BD9` | 128 | `7e7e7f54e5ee4d425d9991ebfc538061938de55a45d347ddf3ac0150e6b70578` | Entered C2S46 mode 11 dispatch |
| `0x455553` | 46 | `254080e1c92ba9f5e1fba8811d1c562729da30fa1cc66a1ebef75fde6b3329a7` | Guild result writer |
| `0x46AAD0` | 65 | `dc0c3e09385255ad1d90068c5a4ef4d39c16c89ef6b6c60b13236662acb5de8f` | Retain the player's associated guild |
| `0x46AB90` | 44 | `cd7814bd91cfb4cc06624ab9529633504b8f47ef09f67435a409bd74f9510aee` | Read the player's persistent guild ID |
| `0x414D90` | 339 | `745fb075d1a4c7fecd4ea203eae4a446550fe175bb4c15fde8ee0f95cbf24ce1` | Validate, change, broadcast, persist |
| `0x413790` | 160 | `bb8e990f5f9cccff55d7b758a57fb32dcd551f5be1fbcc17b873274333a61ea9` | Rank permission selection |
| `0x4977B0` | 523 | `0d337f4d8933216e8aef9757f569b02a5ab5f37f684acc9f6884cd2c2478409d` | Country-dependent message validation |
| `0x416CF0` | 128 | `dcf58105f3bcf651e1dd20e8479cdfd2162191ef7f01a0df854837de48329f3b` | Broadcast to online guild members |

The entered client sends mode byte `11` and a NUL-terminated `s`. The scanner at `0x454BF2` receives capacity `0xB5`, allowing 180 message bytes and one terminator. The original retains the guild association before execution and releases it at `0x454C43`. It looks up the caller by persistent player ID. Missing guild or member gives result `1`. Rank `1` has permission, ranks `2` through `6` require bit `0x04` in the corresponding permission DWORD, and all other ranks give result `22`. This check uses the stored member rank and does not derive permission from PID equality. Denial precedes text validation. Empty or invalid country-specific text gives result `56`. Failures send private S2C94 `bb {0, result}`.

On acceptance, `0x414E71` copies the message into the guild, `0x414E96` builds S2C94 `bbs {0, 5, text}`, and `0x414EA2` broadcasts to linked online guild members, in signed PID order. The author is included and the member's join-notice setting has no bearing on delivery. After the broadcast, `0x414EC9` queues Data49 `ds {GID, text}`. It emits no separate success acknowledgment. The paired Data source dispatches the same fields with no reply. A bound SQL text parameter is required before connecting this client path to the sibling.

The guarded `Compare-Bootstrap.ps1` case `running-client-guild-daily-message` is enabled by `-VerifyGuildTodayMessage`. Four authored viewers enter through the ordinary Auth/Data roster and character-load exchange. The case checks missing guild, rank refusal, empty and invalid text, an owner change, a delegated 180-byte change, each client's broadcast sequence, the outsider's quiet fence, exact Data49 frames, and cached reconnect. It passes against matching Original, Debug and Release; [trace](../reverse/guild-daily-runtime/README.md). The native registry test checks signed recipient order without making a network-arrival claim across independent sockets. The sibling bound update passed separate disposable SQL tests at `ecd0865`. Malformed input probes remain bounded in the rebuild; composed Main-to-Data reload verification remains open.
