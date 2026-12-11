# Guild title change

The static reference is the matching Main `MainServer - 3.exe`, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Read-only IDA bytes and an independent PE section mapping agree at image base `0x400000`.

| Range start | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x461365` | 265 | `3bb71924a6488da5be904e6be38138b310bafbd5cf0a318438b039abd21ef33a` | Configured chat command |
| `0x414B30` | 606 | `93dcb8c76668cb436f18c23612e3601c2d2fe39ee1fbe7294c6d50544567b0d2` | Permission, mutation, and sends |
| `0x413790` | 160 | `bb8e990f5f9cccff55d7b758a57fb32dcd551f5be1fbcc17b873274333a61ea9` | Shift from permission bit index to mask |
| `0x415BC0` | 521 | `a5ce1049cc55b691e427dcd99d0434969060836124f858019843d7540ff428f4` | Rank selector |
| `0x415E50` | 182 | `5aa93c0439165c1aef324a230a2058c9e413a02287ab4aa815432496657af3c8` | Six title fields |
| `0x416970` | 66 | `86e3f5d3f2dbb0a334d53dfb87e9712ee49a9cad85d942dbefe21bada1984498` | Guild level flags |
| `0x416D70` | 103 | `9233d91678c9113ca4ffd98b993c505a96c1fd116982bb4cbaa569fb3f69501b` | Actor sight broadcast |
| `0x4979C0` | 448 | `92b59fc7b23954ef28a8b0114c216ae0af3a27beb26dac55eb28831b9bc23672` | Localized name validation |

`0x461365` pushes language key `0x38B` (907). The entered chat command splits after the command token and the rank selector, consuming one ASCII space at each split. It uses the remaining text as the title, preserving the order of checks. `0x4613D8` admits at most 14 bytes. An empty value, spaces, unsupported locale, or invalid localized bytes return private S2C94 `bb {0,45}` even without a guild. A valid title with a null association is quiet. A missing member logs the `CGuild::TitelChange()` diagnostic and yields `1`. The call at `0x414BE0` passes bit index `4`. The instruction at `0x4137C7` shifts `1` by that index to obtain mask `0x10`. Rank one receives an implicit grant. The daily-message route passes bit index `2` at `0x414E14` and keeps mask `0x04`. Permission is checked before rank name resolution. An unknown rank returns `55` after permission, while denied permission returns `22`.

`0x415BC0` compares exact case-sensitive text in rank order 1 through 6. Within each rank it first checks the digit, then LanguageMap keys 912 through 917 and the current rank title. The order means a lower rank number's configured or custom label can match before a later digit or label. A missing default label logs the ordinary LanguageMap error and supplies an empty string.

`0x414C31` stores the title and `0x414C4A` builds S2C94 `bbbs {0,46,rank,title}` for all linked members, including the sender and members with login notifications disabled. Next it updates the title on each linked character with the matching rank at `0x414CF1`. Guild levels 2 through 4 send an additional S2C94 `bdssbd {9,runtimeID,title,guildName,1,standard}` to the actor's sight at `0x414D4E`. Getter bytes at `0x46AD70` and `0x46ACD0` hide both strings for rank 6. Getter `0x46AD20` supplies the final DWORD only for rank below 6 at guild levels 3 and 4. At level 1 the actor's title changes in memory without a sight packet. `0x414D74` queues Data48 `dbs {GID,rank,title}` after client sends. No private success packet or Data reply follows the broadcast.

Archived Original Data evidence records the Data48 `dbs` parser at `0x411CAB` calling `CSocket::GuildTitleChange` at `0x417D20`. It creates a local `CDB` at `0x417D41`, selects one of the six fixed rank columns at `0x417D69`, interpolates the title, and destroys the statement owner at `0x417E1D`. The rebuilt Data48 binds the title as a value and retains the local statement owner. The guarded Data fixture passes on both rebuilt configurations.

Main's first Original probe used the daily-message mask for its editor and timed out while waiting for another client. The revised probe gives the title editor `0x10`, keeps `0x04` on the denied member, and reads the author first to retain private errors. The second probe completed the Original client and persistence exchanges, including the visible title projection and cached reentry. Its startup comparison flagged missing aliases 903 through 906, which the Original resolves before checking 907 for each submitted command. The synthetic language file now supplies those earlier aliases. The corrected bounded Original, Debug, and Release normal-entry comparison passes with identical 76-line contracts. See [runtime proof](../reverse/guild-title-runtime/README.md). Broader cases and a composed Main/Data SQL round trip remain open.
