# Behead and generated race-zero corpses

The active Clean Repack IDB and matching `MainServer - 3.exe` agree across the ranges listed below. The original executable SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`.

## Corpse production and retirement

`CMonster::Create` dispatches configured race zero and AI 1 or 2 at `0x439248–0x439299`. Constructor `0x439830` calls the real-monster initializer and installs vtable `0x4B7F88`. Its movement, AI, timer, scene and removal slots share the real-monster implementation. The race-zero damage slot instead selects `0x43F260`. On lethal damage it invokes death slot `0x43F3D0` at `0x43F384`. The death slot writes HP zero, calls the attacker notice, settles contributions for loot, removes timed effects, sets General bit `0x01` at `0x43F455`, and broadcasts S2C61 `db {monsterId,8}` at `0x43F46E`. It stores `GetTickCount()+10000` at `monster+0x1D4`. The resident retains its runtime ID, position and generator capacity. The subsequent damage tail `0x43EC20` applies the additional experience-owner callback outside the monster lock. [Ordinary race-one death](ORDINARY_MONSTER_DEATH.md)

The AI slot at `0x43D060` tests General bit `0x01` before dispatch. The one-second timer slot at `0x43D140` checks the same bit and the saved deadline. Once due, `0x43D1A3` sends action `9` before `0x43D1B6` starts deletion. `0x411780` marks deletion once and dispatches the virtual deletion path. Removal `0x43CFE0` decrements the owning generator area at `0x43D04A`; the next eligible generator callback can create a distinct live resident. S2C51 already serializes current HP and general state at `0x43AB6F`, so a viewer entering corpse sight can receive zero HP and bit `0x01` for the same ID. Explicit scene removal is a separate sight transition.

## Learned Behead

The command is skill index `1` for classes 0, 1 and 2. Factory calls at `0x4AE99E`, `0x4AF87B` and `0x4B1117` use constructor `0x48DCF0` and the same vtable `0x4BC490`. Prepare uses the true callback at vtable offset `0x40` and retains the normal S2C61 preparation frame. C2S16 reads the skill index, then `0x4813BE` reads `bd`. Instructions `0x4813A9–0x4813CA` show two local outputs and pass the full DWORD to the monster registry. The kind byte is read but selection depends on the DWORD alone.

`0x481330` requires a normal caster, matching map, weapon slot zero, a monster virtual predicate and target General bit `0x01`. It has no additional skill delay, range or corpse-owner condition. Unknown, live and already removed targets are quiet. On success `0x481418` adds `floor(maxHP/10)` through property `7`; `0x48143C` adds `floor(maxMP/10)` through property `8`. The shared property writer emits the two capped S2C69 `bw` notices, with the party HP projection following the HP update. `0x48146B` changes caster direction. `0x48149D` emits compact caster sight S2C63 `bddbb {1,casterId,corpseId,0,learnedRank}`. `0x4814BB` sends S2C61 `db {corpseId,10}` through corpse sight and `0x4814C6` starts deletion. The registry lookup reference releases at `0x4814D8`. These callbacks issue no immediate character write. Normal retirement saves the resulting vitals.

## Rebuilt coverage and comparison

The implementation enables configured race zero AI 1/2 through existing real-monster generation and neutral combat. It retains zero-HP corpses in the world until Behead or the ordinary timer removes them, releases one generator slot, routes the learned skill through the normal client session, and uses existing property, party, sight and persistence owners. The combined application uses the existing shared reward settlement path. Race-zero positive EXP and loot ordering, effects active at death, AI 3–5, other corpse producers, cross-player sharing and late-join corpse scene bytes need independent runtime coverage.

The guarded `Compare-Bootstrap.ps1 -VerifyBehead -CasePattern 'running-client-behead-*'` fixture runs a learned, armed level-two knight against a zero-EXP race-zero AI-one creature. Both profiles match the original in Debug and Release Win32. The ordinary lethal swing sends the private kill, action `8`, then the attack result. The consume profile verifies live-target denial, `HP+14`, `MP+15`, compact skill result, action `10`, retirement, fresh ID and owned saves. The expiry profile measures action `9` after 10,482 ms on Original, 10,518 ms on Debug and 10,496 ms on Release, then verifies retirement and replenishment. Both builds are clean and the native suites pass 45 groups each. Raw transcripts retain hit retries and periodic recovery notices. [Runtime evidence](../reverse/behead-runtime/README.md)

## Matching PE ranges

| Virtual address | Length | Range SHA-256 |
|---|---:|---|
| `0x439248` | 82 | `157d09c10884a7cfec43d0bcaa6488c06000fc1f677a6c51864444958acb6b12` |
| `0x439830` | 37 | `ca750b8009881e60599253d4ba8c8fdb459e5ccd6fa23b213606b5b0c9a6cdca` |
| `0x4B7F88` | 264 | `375346e985ec7d32f89e87df557b133178684a73a86af12eacd7c9c63ea6242c` |
| `0x43F260` | 368 | `478cc9f2b2fa3468be55c289c8b528fe188337601678689657ef0230904ac2b0` |
| `0x43F3D0` | 192 | `30ee92129ce30493c18fada1c947fd2df931c73fce64bc0f344532afca50e0f7` |
| `0x43D140` | 207 | `7c5378137774a0ecce0b2f8a8baeca1f6e10f8d2ea7774ac62d3835fd756611f` |
| `0x43CFE0` | 126 | `5c1e28b6f619083e60f228306be8f19f63134677587009aacadfbbe68033f5d7` |
| `0x481330` | 109 | `078a71211eebae574c8788831436496ecb2383149f4dd58bf09f60cde959c2ef` |
| `0x4813A0` | 326 | `302b7d2207d4c25834006485a289c662eb8936f17f0f7b3df7b494b7f72ecdfd` |
| `0x4BC490` | 80 | `60414ff7b619315fe598741bcc027ba7315539c425e93fa67a022bd6bbfe8ae5` |
| `0x40B280` | 102 | `7d2c6fb9632b16619eb53ee5dc09e8354fa614dafdd4beaf2ba23785a9efd235` |
| `0x40B310` | 25 | `2e4c5286f8a58233f86ae06a8a60e9a46741394004c95606b0c8462fb45029e5` |
| `0x4AE98A` | 64 | `91eea8fbd19d0fcdfd6291269e811400bc278416df0ecab80e0a6188fb20aa87` |
| `0x4AF86A` | 64 | `442a95cc5682a3b0c85130c4257232bb7db1b7951f9de6c66e13d575776209af` |
| `0x4B1106` | 64 | `e058fafa81f0839dd40134b0653c40f8bb3100dbc512ff0c58291f81f4682d6c` |
