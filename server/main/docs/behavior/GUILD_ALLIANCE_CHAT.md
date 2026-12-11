# Persisted guild alliance and alliance chat

## Static ownership

Matching Main reference is `MainServer - 3.exe`, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`, i386 image base `0x400000`. The active IDA bytes matched section-mapped PE ranges. Matching Data reference is `DBServer - 2.exe`, SHA-256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`, i386 image base `0x400000`. Data instructions were recovered offline with dumpbin. Both input hashes were read before analysing the ranges.

| Image | Range | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| Main | `0x412178` | 77 | `4dac280e29846e0deae4226db6e65ccb0742639b7e92b5a36c8f9f0fd4088a37` |
| Main | `0x418960` | 21 | `54511fc1fd28dbe278f27c38fc6412be28776b3764a1f7d739eaf5ffb215906f` |
| Main | `0x418DA0` | 195 | `44179d6bebeac83925bee591abed62f201a828d7bc9206483f06981fd7bccb20` |
| Main | `0x418EC0` | 282 | `dab164721e24ac2c2924b17b01f477a135460fdba76aed579a02ee73620d30a0` |
| Main | `0x419570` | 276 | `8defe8a8d47ce80cb7fc1216ddb81f08deb69aea856ad5c01ead4d710d935796` |
| Main | `0x419690` | 31 | `63ec1b56c8052b336068115709093467f1370f2360c3361876929796d477dd4a` |
| Main | `0x419750` | 81 | `c44341e0ed1474704e802817ccae02dc726cfa75eb0861abf9b6a45f3576aade` |
| Main | `0x460D90` | 72 | `11f8881fcead0f18235c98d90d2582a9a1f2715530cf5b2a609d8dc248766395` |
| Main | `0x495DEC` | 75 | `f9008cd0031924c956074de34eb2d75dc388e5973d359bb538fe3f030087bd27` |
| Main | `0x419470` | 246 | `668a8126da4b5cee261eb6567f0ed23ca5063d3eb42b52ec12ba3f56487da1bb` |
| Data | `0x418F79` | 512 | `259a3f126f13a4894f23b920398426cb82735ac262936b42eb63ec766b629e0e` |

## Character load and projection

- Main `0x495DF0` looks up the guild. A known guild suppresses both the Data1 load GID and detail flag. A cold guild sends its GID and detail1 only when `0x495E08` cannot find that GID in any cached alliance descriptor chain.
- Data's guild append owner `0x418BA0` emits one U8 zero at `0x418F88` when the request suppresses detail or the saved AID is zero. `0x418F9E` emits literal U8 one in the detailed branch and reserves a separate row count at `0x418FAF..0x418FC7`. SQL GID1 through GID8 bind at `0x418FD2..0x419045`, followed by Date at `0x41904A`. A fetched alliance writes the date then at most eight `dss` rows, stopping at the first zero GID. Missing alliance SQL rows emit detail1/count0 with no date. For a populated slot, descriptor Fetch at `0x41912C` falls through to GID and string writes, and count increments at `0x4190B2`. The F5 disposable-SQL v1 trace retained missing GID9999 as `0F270000 00 00` in a count4 trailer. The rebuilt writer retains that slot with both strings empty.
- Main `0x412187` consumes the detail byte and `0x418DBF` consumes the inner count. Both call `0x418960`, whose instructions read one byte and advance the cursor by one. `0x418DE7` and `0x418DFA` then read the date and first guild ID. The first ID keys the process-wide map. Existing keys retain their snapshot. A new cold date at or before current signed epoch time emits Data26 `d {allianceId}` and leaves the alliance absent.
- The first descriptor remains the head. At `0x418FD0`, each subsequent record is inserted immediately after it by `0x419690`. The result for Data order A,B,C,D is A,D,C,B. `0x418FF0` binds a loaded guild only if its saved AID identifies a known head and a descriptor matches the guild's own GID. Earlier unassociated loads stay unassociated until their guild is reloaded. Unloading a guild detaches its live members but retains its alliance descriptor.
- `0x412410` projects guild info and status, and `0x41243E` calls `0x419570` for linked guilds before join notices and daily text. It writes S2C94 `bdbm {17, expiration U32, rowCount U8, rows dss}` in linked descriptor order, including descriptors for guilds without online players.
- The earlier Data rebuild writer used one count and read columns2 through8. The two Originals use an independent detail flag, row count and GID1 through GID8. The Main parser and sibling Data writer now use this layout. The sibling Data trailer comparison and the four rebuilt Main/Data composed SQL pairings are separately verified; see the [composed receipt](../reverse/guild-alliance-composed-sql/README.md).

## Ordinary chat and cache boundaries

- Main C2S chat `~` at `0x460D90` requires an associated guild and uses S2C60 `ss` with unchanged sender identity and full message prefix. `0x4173B0` acquires the alliance and `0x419750` walks its descriptors, dispatching through the normal guild audience writer `0x416CF0`. The audience includes the sender and every linked loaded member, even after character load but before start. It is independent of visibility or map position. Guild-only `$` remains a separate route.
- `0x411A86` calls `0x419470` at the guild calendar sweep in ordinary mode. Its strict unsigned expiration comparison `0x4194D4` retains equality. Expired alliances send Data26 first, send S2C94 event67 to linked members, remove affiliation, then log `CAlliance::Expire() Alliance's expired. (AID:%d)`. The separate Original war branch at `0x411A90` remains open. Founder and guild rename cache updates use `0x419800` and `0x4198A0`. Original dissolution's restriction `0x41A670` includes alliance ownership of a castle and participating war guilds. Ordinary owned-castle relation is available from the rebuilt Data startup cache.
- The Original/Debug/Release scripted-peer comparison passed the cold alliance detail and suppression cases, cached guild reload, literal roster and chat bytes, loaded-only delivery and nonmember exclusion. A separate four-pair rebuilt Main/Data SQL test verifies the cold trailer, cached reload, exact alliance projection and chat audiences, unchanged persisted rows and an unrelated alliance sentinel. [Runtime proof](../reverse/guild-alliance-chat-runtime/README.md), [composed SQL proof](../reverse/guild-alliance-composed-sql/README.md). Matching-original composed SQL, natural expiry, actual game-client use, secession, war and castle-owned alliance preload remain open.
