# Guild rename

The active Main IDB is the Clean Repack `MainServer - 3.exe`, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4` at image base `0x400000`. IDA and independent executable sections agree over all ranges below.

## Request and effect

The entered C2S95 branch at `0x455AD1` compares `[player+0x14] & 9` with 8. It calls the lowercase string scanner `0x4975F0` with a 15-byte window and passes its output to `0x46D100`. The scanner puts an empty token in the output if a NUL is absent from that window. The localized name validator is `0x4979C0`. The accepted name is 1–14 bytes and must differ byte-for-byte from the player's cached guild name at `player+0x1EC`.

`0x46D109–0x46D135` rejects a live extended state low DWORD `0x01000000` with S2C68 `bb {100,9}` before other checks. `0x46AB90` loads the saved GID from `player+0x1E0`. `0x46D14D–0x46D170` requires nonzero GID equal to persistent player ID `player+0x1C4` and emits S2C68 `bb {100,4}` otherwise. This is an ID comparison independent of the member's present rank or permissions. Invalid, empty, or equal names produce S2C68 `bbs {100,5,token}`. `0x46D1D2–0x46D1F4` checks but does not spend index640, quantity1, using the first matching signed-IID inventory entry with signed quantity at least one. Missing stock emits S2C68 `bb {100,11}`.

`0x46D1FE` requests type98, 1814400 seconds with the factory's new-effect flag. `0x4048E0–0x404960` uses the shared group32 epoch vtable `0x4B4954`, low DWORD state `0x01000000`, and a DWORD expiry. Fresh attachment sends S2C68 `bId {74,mask,remaining}` and Data25 `dbdb {PID,98,absoluteExpiry,0}`. Allocation/admission refusal does not suppress the Data73 request. At `0x46D244`, Data73 is `ddss {actorRuntimeId,PID,currentGuildName,newGuildName}`. Only the prior equality check makes the second DWORD equal to GID. Loaded cooldowns use the shared epoch comparison and client update. Stale loaded rows emit only Data25 mode1. Normal retirement does not save group32 rows again.

## Reply and cache

D2M27 `dbs {actorRuntimeId,result,name}` reads a runtime ID and finds a retained player through `0x450810`. `0x40DA1D` calls `0x46D260`, then releases the temporary owner. There is no pending operation token check. Result zero removes the first linked type98, if present, and the effect callback emits S2C68 `bI {75,mask}` and Data25 `dbdb {PID,98,absoluteExpiry,1}`; private S2C68 `bbs {100,6,name}` follows. A nonzero result assigns the player's cached guild name and attempts to spend one index640 with item reason9. It logs `OnChangeGuildName() RemoveItem Error (%d)` if missing and continues.

`0x4182E0` takes the live reply owner's saved GID and PID, again requiring nonzero equality for guild cache mutation. With a cached guild it replaces the name, iterates linked members in registry order, privately emits S2C68 `bbs {100,8,name}` to each linked member, and updates each player's cached guild name. The requester receives subtype8 before the private success subtype7. The writer then calls the alliance update `0x4198A0` and castle/war cache update `0x41BBD0`. Those two separate registries are outside the supported ordinary no-alliance/non-siege slice.

The sibling DataSvrT already parses Data73 and sends D2M27. Its initial raw text SQL is a recovery lead; SQL binding and statement ownership require independent Data acceptance. Initial guarded Main comparison uses a disposable scripted Data peer and an ordinary guild with no alliance or siege state. Cover owner and nonowner, invalid/missing scroll, the retry gate, result0 and result1, linked member delivery order, exact Data25 and Data73, deferred charge, and cached reentry. Actual SQL and guarded process acceptance remain pending.

## Matched PE ranges

| Address | Bytes | SHA-256 |
| --- | ---: | --- |
| `0x455AD1` | 75 | `6B925C016FF9DBACC789482F6E8734CFFD18CC7A55139782458A559B41C7B142` |
| `0x46D100` | 336 | `F4CDD48F24BEF6CC1144C4F603CA887D625536D1F4F16A4C874EF140A8578B51` |
| `0x46AB90` | 44 | `CD7814BD91CFB4CC06624AB9529633504B8F47EF09F67435A409BD74F9510AEE` |
| `0x46D260` | 208 | `8D22CB5CC88C654980B9B4ABADF1392182C57DCB0928FCC4B3C61139BEC19B2C` |
| `0x40D9BF` | 128 | `805339420D985C47074A855FDC04313CE7230585295E4B70815F7F929ADFD761` |
| `0x4182E0` | 352 | `763B70E291166D8B41F274744E06DBF0EAEAD45F11D52973E9FB243B33609A33` |
| `0x46AC20` | 48 | `DED33C475A5E425605058ED9A668B726B20A3A907B14C6E1A273438035D97252` |
| `0x4198A0` | 152 | `2C09C3C8A6E0E3ABBA001E2BDF62AD4E94F83A01A8FA8AFD9004E8FCF06A32C8` |
| `0x41BBD0` | 168 | `9D80255C3FFE301B9CA2C6D7AA01C8DDFA7BD98D3F1E8089289D7C219903FA21` |
| `0x4048E0` | 129 | `37ECDA01D8ACB288F85580E6D65BF6034961A5A2A2D52D73AAECC8DE7BC9F4B6` |
| `0x4B4954` | 28 | `088069BFA3348CD7A019DE1E143134FB8FBE5A796E8979FAF923EE5783A04798` |
| `0x4094F0` | 127 | `432B610DD8EF78D4C488892E59596796FA996FAE802747C541DBD0AC84CB26D5` |
| `0x409570` | 96 | `3089156557C3CBA4A501874EC3055DDB985E89978922B6CFCE9AF716F32BF828` |
| `0x4095D0` | 63 | `F93D9C85AE54134AE4149DC77FCB2EC2E7FA7B546B0454D4F72ADF4873F2FAA2` |
| `0x45D1E0` | 126 | `8A0CC57FBC2FF39FAA27198BD8FAE455D1BEF0D695EEA364CBAC3941F41C4F0E` |
| `0x45DA90` | 165 | `CB7736547AF95E487E251591054FF1054B83AF346A2B92825AED5E265704C5C8` |
| `0x497250` | 737 | `CC0AB5967B6ACF8A4FF36D64DED52F7490762001417025BF2A80108324B708D0` |
| `0x4979C0` | 440 | `CAB9390C079D4C9917B1E5BECA38765F2ADD8777D3CB565A6D2962846C0D813E` |


Bounded Original/Debug/Release ordinary no-alliance comparison passes; [proof](../reverse/guild-rename-runtime/README.md). Composed SQL and alliance/castle paths remain open.

Four rebuilt Main/Data Win32 pairings pass ordinary guild rename, scroll/cooldown and cold SQL reload; [proof](../reverse/guild-rename-composed-sql/README.md). Original composed and alliance/castle remain open.
