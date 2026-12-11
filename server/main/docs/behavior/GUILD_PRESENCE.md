# Guild presence controls and daily read

The active IDB is the x86 Clean Repack `MainServer - 3.exe` at image base `0x400000`. The target file was independently hashed as `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The following IDA byte ranges match the same addresses in the section-mapped executable.

| Range start | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x461080` | 154 | `29cf4b60a4f75819694cbc593fdd314cee2aeff13a15a7901f17d2c0d325844c` | Slash token scan |
| `0x46146E` | 335 | `4849e24258130e1b9785f8b0e46e413acfc5a839cfea125e26722adf749288af` | Language908, 909 and 910 |
| `0x415A20` | 307 | `68fd679e650a749c789123994604bccbf4b0c380090b83879d1dd941c8e04536` | Member ConnectTell setter |
| `0x414EF0` | 65 | `876cfec8e43106d246676716b6916fe1b4d19d831e28f53d7765412e97fe101d` | Private daily read |
| `0x416CF0` | 128 | `dcf58105f3bcf651e1dd20e8479cdfd2162191ef7f01a0df854837de48329f3b` | Guild audience |
| `0x412520` | 497 | `424c3474378bee94ace0f83e9cf1c03a29403422562a3ce8b2b942890ebd779a` | Guild logout |
| `0x412210` | 725 | `2ed454c01afcac903e4f874f2a6bca397f934dc8a591252e9e99e683fdfc6f9c` | Guild login |

## Static contract

Entered C2S17 uses the existing chat throttle and splits its slash token at the first ASCII space at `0x4610F0`. It compares only that token with the LanguageMap strings via `strcmp`. Language908 (`push 38Ch` at `0x46146E`) calls `0x415A20` with 1 at `0x4614AC`. Language909 (`push 38Dh` at `0x4614EB`) calls it with 0 at `0x461529`. Language910 (`push 38Eh` at `0x461568`) invokes `0x414EF0` at `0x4615A4`. All three ignore the trailing argument string and stay quiet without an associated guild.

The setter resolves the existing member by persistent PID at `0x415A49`. It does not require officer rank. Missing member logs `CGuild::SetConnectTell() member find error (gid:%d,pid:%d)` and returns result1. A repeated value returns 49 at `0x415AC1` without broadcasting. A change writes the member's cached DWORD at `0x415AD9` and sends one of two existing notices.

| Change | S2C94 payload | Audience |
| --- | --- | --- |
| Enable | `bbsb {0,2,characterName,level}` | Other linked members of this guild |
| Disable | `bbs {0,3,characterName}` | Other linked members of this guild |

`0x415B30` calls the guild audience writer with the actor as its exclusion pointer. The recipients' own ConnectTell settings do not gate these notices. The command handler sends the actor private S2C94 `bb {0,50}` after a change or `{0,49}` after repetition. The owner emits no Data or Auth packet. It changes the cached member field used for the online-level byte by guild info94/6 and for natural login/logout notices. `0x41264B` detaches a retiring live member without clearing this field, so cached character re-entry uses the changed setting. A cold load uses the stored member row that Data supplies.

The private read sends S2C94 `bbs {0,5,currentText}` directly at `0x414F19`. It uses the current guild buffer at `this+0xAE` and still emits a string terminator when the text is empty. That differs from the automatic login path, which suppresses an empty message. No other member is notified by the read. The daily-message setter remains the separate C2S46/11 path. [Daily-message setting](GUILD_DAILY_MESSAGE.md).

## Fixture scope

The rebuild uses the cache-owned ConnectTell field and existing natural login/logout serializers. The focused native tests cover command recognition, repeated result, audience, warm re-entry, and empty daily reads. The guarded `-VerifyGuildPresence` profiles exercise a rank-six member, a linked observer, and a guildless outsider. Their fences distinguish a changed setting from a repeat and check sender/result, linked audience, and Data silence. They cover enable and disable, ordinary retirement and warm re-entry, and the private read after a valid daily-message edit. An empty-message profile verifies the explicit NUL reply independently.

Both Win32 builds passed with zero warnings or errors, and both native suites passed 45 groups. Original, Debug, and Release matched the 74-record current-message and 72-record empty-message contracts. Natural guild-cache expiry, noncanonical cold-loaded settings, the actual client UI, and queue/failure concurrency remain separate. [Runtime proof](../reverse/guild-presence-runtime/README.md).
