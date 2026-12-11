# Guild appointment

The static reference is MainServer - 3.exe, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Read-only IDA bytes agree with an independent section mapping of the matching PE at image base `0x400000`.

| Range start | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x46121E` | 204 | `4ba9fed8e0e34fd4ded5b6aa26b040affc5f7f4d0192d3211c938101aab777e3` | Localized chat command |
| `0x4142D0` | 1467 | `0decf2b85e03495bfbfab54260a2564657c1fe37084f3831239f4a7295d280f1` | Appointment owner |
| `0x413790` | 160 | `bb8e990f5f9cccff55d7b758a57fb32dcd551f5be1fbcc17b873274333a61ea9` | Permission bit |
| `0x415BC0` | 521 | `a5ce1049cc55b691e427dcd99d0434969060836124f858019843d7540ff428f4` | Rank selector |
| `0x415F20` | 197 | `2415062085a0843de23dcd57781070af9b310b77e9bda6759fe687fa462a828b` | Regular member cap |
| `0x416000` | 244 | `e3be027144c9006ff7900f417b22523592db1c150df11d8d87d871e40158d4ea` | Officer quotas |
| `0x416100` | 141 | `d675f7b90e705e66f31c989a73f9245f264415ef22eb37416de82e869c21ff80` | Existing deputy date |
| `0x416430` | 123 | `7b4ae5faf50f0ff6f4dcc68987ab1419a95a6f580ef8dfc56758aced59faf4cd` | Member name lookup |
| `0x4167E0` | 394 | `48842db46918e91a8f463f20f8768b16441f938c63c6b34fce01fecf4e0f991b` | Actor level projection |
| `0x416970` | 66 | `86e3f5d3f2dbb0a334d53dfb87e9712ee49a9cad85d942dbefe21bada1984498` | Level flags |
| `0x416B20` | 199 | `fbde315ae9a0808d5ba1c83a3fc13bbb246311fc1803158d5bd3dfc1647efc36` | Ordinary level calculation |
| `0x416BF0` | 190 | `bd05927dbb0b36c846046dd4b0947822f635c57ba06d4a2a4c8c0ff4dc3962ab` | Novice level calculation |
| `0x46AC90` | 60 | `29de9c52f29aee1b81e054a092444d688e8e0508b28cd561c54e0ce2c06364e2` | Actor rank projection |
| `0x416CF0` | 128 | `dcf58105f3bcf651e1dd20e8479cdfd2162191ef7f01a0df854837de48329f3b` | Guild broadcast |

C2S17 chat resolves LanguageMap key 905 after the earlier configured keys at `0x46121E`. The command splits on single ASCII spaces and takes a member name and the remaining rank selector. An unassociated actor gets no guild reply. `0x4142D0` finds the actor's persistent PID in the guild member table, logs the missing-member diagnostic and returns error 1 when missing, and checks permission bit index 3 at `0x414369`. Rank 1 has implicit permission. Other ranks need mask `0x08`. Private errors below are S2C94 `bb {0,error}` unless a date is included.

| Order | Check | Result |
| ---: | --- | --- |
| 1 | Missing permission | 22 |
| 2 | No exact target name in the ordered guild member table | 4 |
| 3 | Target already rank 1 | 37 |
| 4 | Target rank 2 and signed date later than the current epoch | `bbd {0,39,date}` |
| 5 | Unknown selector | 55 |
| 6 | New rank 1 or same rank | 37 or 41 |
| 7 | New rank below 6 with at least 12, 26, 40, or 54 regular members at levels 1–4 | 40 |
| 8 | Role quota | 38 |

The rank selector uses case-sensitive rank digits, LanguageMap keys 912–917 and current custom guild titles in the same per-rank order as [guild title changes](GUILD_TITLE_CHANGE.md). The cap counts every saved rank other than 6, including the target before a regular-to-regular change. The rank 2 quota allows one incumbent, rank 3 allows the integer quotient of total members by 100, rank 4 uses the quotient by 10, and ranks 5 and 6 have unlimited slots. `0x41450E` also asks for an existing rank 2 date after the quota check. A successful rank 2 quota requires zero incumbents, so the date lookup yields zero in a consistent member table.

At `0x414557`, rank 6 removes the member contribution from the guild aggregate with a floor of zero. Leaving rank 6 adds it with the signed DWORD cap path at `0x41464F`. The scaled amount is the member contribution times 10,000. `0x4146E0` updates guild level using the old member rank and the ordinary or novice level calculation. This can send level sight updates before changing rank.

If the target is linked and the resulting guild level has its visibility bit, `0x414742` changes the actor's live rank and title. `0x4147A2` builds S2C94 `bdssbd {9,runtimeID,title,guildName,1,standard}` and calls the sight owner. The projection hides both strings at rank 6. The ordinary level 3–4 standard applies only below rank 6. Level 1 and offline targets update the saved rank without a rank sight packet. A linked level-1 target retains its earlier actor rank and title until another owner updates that presentation or it associates again.

`0x4147ED` sets the new rank 2 date to the current epoch plus 604,800 seconds. Other ranks write zero. `0x414835` sends Data46 `dbd {targetPID,rank,date}`, then `0x414859` builds S2C94 `bbsb {0,42,targetName,rank}` and `0x41486D` sends it to each linked guild member. This uses member ordering and includes members with login notifications disabled. The sender receives the same broadcast. There is no extra private success or Data reply.

The sibling Data parser at Original `0x411C22` sends these fields to `0x417C20`. The rebuilt `GuildService::GuildAppointment` updates `GuildMember.Class` and `Date` by persistent PID. Composed persistence and Original/Debug/Release comparison are pending.

The guarded `running-client-guild-appointment` probe enters three members and one outsider through ordinary login, load, and world entry using scripted loopback peers. It checks permission and refusal ordering, both officer quotas, a delegate demoting themselves, a localized deputy appointment, target sight before each guild broadcast, exact Data46, and the private reservation date. The trace retains original frames and normalizes validated dates and actor IDs in the comparison. Focused model coverage also includes level change before rank projection, signed reservation equality, and the level-one regular cap. SQL reload, guild levels 3–4, offline changes, and broader runtime cases remain open.

The first process comparison passed the complete Original flow. Debug matched its entry and nine refusals, then found pending Data at the first post-denial fence at local 06:59:59. That fence recorded socket readiness only. The failure falls within the known [hourly census](HOURLY_CENSUS.md) window, and the pending frame remains unidentified. The revised fixture starts each image outside the last 45 seconds of the local hour and records any unexpected fence frame before failing.


Bounded Original/Debug/Release process comparison passes; [proof](../reverse/guild-appointment-runtime/README.md). DataSvrT cc4b4a3 separately verifies direct SQL. Composed reload and failures remain open.

Four rebuilt Main/Data Win32 disposable SQL pairings pass offline appointment and cold reload; [proof](../reverse/guild-appointment-composed-sql/README.md).
