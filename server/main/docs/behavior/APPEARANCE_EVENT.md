# Appearance event

The matching Main Original is Clean Repack `MainServer - 3.exe`, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4` at image base `0x400000`. Read-only IDA and independent PE section mappings agree on all ranges below.

Entered C2S68 at `0x4545F4` reads a mode byte. Mode4 at `0x464E35` returns quietly in Country1 or when Event bit4 is clear. It reads two more bytes, `bb {face,hair}`, at `0x464E9A`. There is no item debit or level limit. The cooldown check precedes reading the appearance bytes. A set extended-state low DWORD `0x10000000` replies privately with S2C67 `b {102}` and makes no change. Successful requests zero-extend the two bytes into live fields `player+0x22C` and `player+0x230`, the same destinations used by the saved character loader near `0x456F69` and `0x456F85`. The rebuild requires both bytes for the first mutation.

At `0x464EC5`, the factory receives type102, 1814400 seconds and the fresh flag. Instructions at `0x404C02` add current epoch time for a fresh effect and pass group128 and low DWORD mask `0x10000000` to the epoch-state vtable `0x4B4954`. Fresh attachment sends private S2C68 `bId {74,mask,remaining}` and writes Data25 `dbdb {persistentPID,102,expiry,0}`. The shared group4 restriction does not apply to this group128 object. Original continues even when fresh attachment fails. Saved type102 uses the shared strict unsigned epoch comparison and has no retirement update. Expiry clears the extended state and sends the ordinary epoch remove/delete callbacks. These properties are separate from paid relative timers and from buffered event records.

The live appearance assignment precedes the timer, then `0x464F02` emits S2C23 `dbb {actorRuntimeId,face,hair}` through the ordinary sight broadcaster centered on the actor at `0x40B9E0`. The same scene fields carry the new appearance for a later observer. `0x464F2F` writes Data75 `dbb {persistentPID,face,hair}` after the broadcast with no reply required. The existing sibling Data75 route updates Player Face and Hair by PID and emits audit52. Its exact Original SQL and disposable interoperability are separate acceptance gates.

The guarded fixture authors neutral actors and uses scripted loopback peers. Its initial controls cover Country1 refusal and disabled Event flag. The opted-in Country2 flow checks private cooldown, exact sight frames, near versus distant recipients, Data25/Data75, repeat denial and retained appearance. SQL, malformed input, nonneutral scenes and concurrency remain open.

## Matched PE ranges

| Address | Bytes | SHA-256 |
| --- | ---: | --- |
| `0x4545F4` | 85 | `AEF08624F8A8B874D4E6D3A9374139BBC5B46E4C53CFC7EC92D21BFA890BF5C8` |
| `0x464E35` | 255 | `B5A3EC488283B899274188EC9AB24EBCD8262375169F3E6BC24E6E7975B9C77E` |
| `0x404C02` | 115 | `52F87E24573F6D430F142965A0FF35257484DEECA06F716122A86D6F2800C4F8` |
| `0x4B4954` | 28 | `088069BFA3348CD7A019DE1E143134FB8FBE5A796E8979FAF923EE5783A04798` |
| `0x4094F0` | 127 | `432B610DD8EF78D4C488892E59596796FA996FAE802747C541DBD0AC84CB26D5` |
| `0x409570` | 96 | `3089156557C3CBA4A501874EC3055DDB985E89978922B6CFCE9AF716F32BF828` |
| `0x4095D0` | 63 | `F93D9C85AE54134AE4149DC77FCB2EC2E7FA7B546B0454D4F72ADF4873F2FAA2` |
| `0x40B9E0` | 132 | `65175C27D3762841B11AB69CE8966AE0C55C8446B173C41F6FA1248BEC7270A6` |
| `0x46B390` | 141 | `96398A019CD9C3931C2FA90D2D995382790394423F298EF687D8FF748C13CDDC` |
| `0x456F60` | 60 | `213F2755D9CA0726621E2295354943BBB5E4F2954063AF519FAF7E87DCBD3010` |


Three bounded Original/Debug/Release process profiles pass; [proof](../reverse/appearance-event-runtime/README.md). Composed SQL, other countries and failures remain open.

Four rebuilt Main/Data Win32 disposable SQL pairings pass Data75/cooldown102 and cold reload; [proof](../reverse/appearance-event-composed-sql/README.md).
