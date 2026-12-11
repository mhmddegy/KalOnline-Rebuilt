# Item 653 event exchange

Main Original `MainServer - 3.exe` has SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4` and base `0x400000`. Read-only IDA and the matching PE section mappings agree for the ranges below.

The entered C2S68 dispatch at `0x4545F4` checks `player+0x14 & 9 == 8` and scans a mode byte. Mode7 at `0x464F34–0x4650D8` has no other fields. It runs only when Country1 and Event bit7 are active. A first matching owned index653 in signed IID order with signed quantity at least 1 admits the exchange. Otherwise the owner sends S2C68 `bwd {104,653,1}` privately and draws nothing. There is no level gate for mode7.

`0x464F96` tests extended-state low DWORD `0x100` at the start, reading the same state used by paid type17. Original RNG `0x406E10` draws `1 + rand % 2` with protection or `1 + rand % 3` without it. `0x464FD3` asks the ordinary occupied-slot owner `0x456720`, which subtracts the separate live quest counter. Results1/2 require fewer than 60 occupied slots regardless of whether the reward could merge. A full inventory receives S2C67 `b {17}` and retains the token. Result3 can proceed at 60.

| Draw | Effect before token debit |
| --- | --- |
| 1 | A second draw chooses DWORD index 654, 655 or 656 from `0x4D6A7C` using `rand % 3`. Factory `0x426110` receives prefix0, quantity1 and version-1. |
| 2 | Factory receives Money31, prefix0, quantity500 and version-1. |
| 3 | Factory call at `0x4650A0` constructs relative type17 with a duration of 3600 seconds. Its factory case ignores the trailing flag. Fresh admission and original relative Data25 storage are shared with the paid route. |

The ordinary item insertion owner `0x45DDC0` receives reason24. Generated Money has marker zero. An absent, country-ineligible or failed factory produces no insertion and does not reroll. Following the reward/effect attempt, `0x4650C3` spends one index653 with reason24 by the original item callback. Rejected buff admission still reaches token consumption. `0x4650D8` logs the item removal error if the token cannot be found at that later point. There is no additional client success result. Reload and retirement of type17 are handled by the shared relative effect owner.

The supplied InitItem file has country2-only standard definitions for 654–656. No definition text is copied into the project. The original restricts factory creation by its configured country mask. Initial generated Country1 tests author simple synthetic General definitions, and a separate missing-definition profile covers the no-reward token debit. A configured standard-family factory under Country1 is outside the current item model. Other C2S68 modes, malformed frames, SQL, and concurrency remain pending. Runtime comparisons preserve the distinct natural RNG outcomes and compare only the common consequences across images.

The first guarded attempt advertised Event mask zero in its retained Data greeting while starting Main with Event bit7. Original `0x40CE8D` compares those DWORDs and closes Data on mismatch at `0x40CEBC` before signalling startup. The timeout waiting for Auth in `obj/event-exchange-main-v1.log` records that fixture failure. The fixture now advertises `0x80` for enabled profiles and zero for the disabled control.

| Address | Bytes | SHA-256 |
| --- | ---: | --- |
| `0x40CE80` | 90 | `5B492474F44444E9EE57FA46B19591D78DF2D81E43CEB86EF8510E4296201B20` |
| `0x4545F4` | 85 | `AEF08624F8A8B874D4E6D3A9374139BBC5B46E4C53CFC7EC92D21BFA890BF5C8` |
| `0x464F34` | 446 | `09EE65A257659FEB676FA6CC8745653A9A42C95CF44B4FBA07189F7A82300A8D` |
| `0x4D6A7C` | 12 | `B6ABE3D088CCA71982335407FFFCF85A3B48FAEF1211062B824706A0B23004A0` |
| `0x456720` | 40 | `02499329F5D2E96752D7E11F7D790296ADD833EC2CB9F17068D240A78E80CD58` |
| `0x45D190` | 63 | `791288F5FF417D5DE02DAC877BF84E0BFA126CBF73E65DC5B555608AF9310B39` |
| `0x45D1E0` | 126 | `8A0CC57FBC2FF39FAA27198BD8FAE455D1BEF0D695EEA364CBAC3941F41C4F0E` |
| `0x45DA90` | 165 | `CB7736547AF95E487E251591054FF1054B83AF346A2B92825AED5E265704C5C8` |
| `0x406E10` | 40 | `75FA5E8504C2EB52B8320CD4D09E9B94F636CC99A0470FB3B3FD7D324BBBB15F` |
| `0x426110` | 94 | `4EFF45AA0350631E473B05C0E2AF3B3EFFBC6673499C0A9895465F129FED8DFB` |
| `0x425D00` | 672 | `8FD1AFC827BAE2BA5B7AC47D1BEE3D41813313388CF27AE503FED993178B1F7C` |
| `0x45DE10` | 384 | `FACFA5C9983A5118BDC677A13F21D79E197F48AA0A28A9904DEE3C2F429ABD92` |
| `0x404CC8` | 86 | `12803E1A1A4FCFDF525EF53C6F4FC4CF446C872B5F7CC24F00E7B1559987BE1C` |
| `0x46B390` | 141 | `96398A019CD9C3931C2FA90D2D995382790394423F298EF687D8FF748C13CDDC` |
| `0x409780` | 88 | `EDA0929B59A1F62A9222BF80F8866D7BB5D191E2F1AC6073069D325935D9C3E7` |


Five bounded Original/Debug/Release process profiles pass with validated and normalized natural reward branches; [proof](../reverse/event-exchange-runtime/README.md). Other modes and wider reward cases remain open.

Four rebuilt Main/Data Win32 disposable SQL pairings pass bounded reward, debit and cold reload checks; [proof](../reverse/event-exchange-composed-sql/README.md).
