# Mentoring invitations and refusals

The Main source is `MainServer - 3.exe`, x86 image base `0x400000` and SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Independent PE section mapping matched the active IDA for the following ranges before implementation.

| Address | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x455610` | 85 | `2d27e00c38bd5f8664094e02f6b6fede05a327dbef2fb8df03c5c971f394658d` | Entered C2S85 dispatcher |
| `0x4659F0` | 4252 | `f0963627e12136f2829cb7742d6647ec8dff8f573d2f73556ca8bb88d024131c` | Mentoring switch |
| `0x4666CD` | 329 | `0e2711745df6201ca967c776275284d2f95f51af01e8602da1840cebb6424c04` | Roster and direct prompt |
| `0x450890` | 120 | `5540b11638f82adc7c15af1f893b925fe6528d38ed14d58890d97ecf45e7c996` | Registered character name lookup |
| `0x450810` | 125 | `fc4e243f71eaa25ba39fbb22ecfce7438747c29fdf0f851fa43605387bd3bf19` | Registered runtime ID lookup |
| `0x466F20` | 92 | `271f8c084623f825d08a0ecbb7d1677f0a4ee833c166fbe9b7860f4b332ecfc4` | Relationship type lookup |
| `0x467010` | 99 | `0a772d828c3d4a6ea9f93a7c1d5cb0233a6bf090f99e49f6b39daa80c9bd130b` | Count relationship type 4 |
| `0x401E00` | 117 | `f88231845b043d9f2286c442a01fe3b6f62c0659e08601ba663626b45dcee756` | Auth frame writer |
| `0x465120` | 298 | `75ff5d43849a08f2804a172ba35c4d4a9b05863c605d302e815fb7046c8441f7` | Auth event subtype routing |
| `0x40190F` | 115 | `4ed94203a63a0a49709189488083f85ac0105555ea7d162d5b42e0e64a460511` | Auth opcode 7 lookup |
| `0x407760` | 17 | `55b6e58404a3e0e3a48be30a93afd471c029dbaec0b52893db79c4f37241b821` | Runtime ID accessor shared by outbound frames |

`0x455610` requires `(playerFlags & 9) == 8`, reads a mode byte with the ordinary client scanner, then passes the remaining frame to `0x4659F0`.

- Mode0 scans a NUL-terminated name within 17 bytes. Requester level above 15 returns private S2C68 `bbb {43,10,0}`. A requester who already has relationship type2 gets `{43,13,0}`. Absent name lookup returns private S2C67 `b {25}`. A loaded target below level16 returns `{43,11,0}`. A target with at least 20 type4 rows returns `{43,12,0}`. The ordinary eligible request forwards Main→Auth opcode11 `bddbd {5, requesterRuntimeId, requesterUID, 1, targetRuntimeId}` at `0x465B49`.
- Mode1 reads `db {requesterRuntimeId, answer}`. A retained requester gets private `{43,14,0}` if answer is zero. A nonzero answer forwards Auth opcode11 `bddbd {5, requesterRuntimeId, requesterUID, 0, answererRuntimeId}` at `0x465C07`. A missing target is quiet. The mode0 target accessor at `0x40776D` reads DWORD `+0x1C`, matching the direct mode1 load at `0x465BE8`. The UID at `+0x1C0` belongs only to the first player in each frame.
- Mode2 reads `bd {consent, otherRuntimeId}`. With zero consent and a live target, it first sends the target `{43,15,0}` and then sends the replying player `{43,13,0}` at `0x4662D8/0x4662F4`. Missing target with zero consent is quiet. The affirmative mode has separate relationship creation, Data66, inventory and Auth cleanup ownership.
- Mode4 writes S2C100 with `bb {1, rowCount}` at `0x4667D9`. The empty list is `05 00 64 01 00`. Nonempty rows use type, PID, name, live flag, class and level. This lane receives only the empty relationship section that Main currently admits at load.
- Mode5 scans `bbd {promptSelector, flags, targetRuntimeId}`. With selector1, a live target receives S2C100 `bds {2 if flags&4 else 0, requesterRuntimeId, requesterName}` at `0x46687F`. The requester receives no echo. Missing target produces S2C67 `{25}`. Other selectors belong to the mentoring reward consumer.

Loaded character identity is registered before world entry. Name and runtime ID lookups have no map or proximity filter. Only sending C2S85 requires entry. No Data66 operation occurs in the supported invitation, refusal, direct prompt and empty roster branch set.

Auth boundary. The supplied packed `AuthServer - 1.exe` hashes to `D0DCA566633DA51EA44D97114697B6631B72DE038C6DD620D502C2200617E260`. The matching recovered Auth opcode11 handler `0x4193D0` and the AuthSvrT sibling support event subtypes1 and3. Subtype5 is silent. This Main slice reproduces the outbound frames and the directly client-visible branches. It does not synthesize an Auth reply or relationship. Main's other peer callbacks, active relationship rows, consent creation, rewards, messages and Data66 mutation remain separate.

Run `Compare-Bootstrap.ps1 -VerifyMentoringInvitations -CasePattern running-client-mentoring-invitations` with the matching original and rebuilt executables. Two entered players at levels 2 and 16 cover empty roster pulls, the requester and target level gates, missing names, both outbound peer frames, client-level refusals and direct prompts before ordinary retirement. The fixture binds the actor DWORDs to the discovered IDs before normalizing those fields. Runtime verification remains pending.

Bounded Original/Debug/Release invitation/refusal transport passes; [proof](../reverse/mentoring-invitations-runtime/README.md). Relationship acceptance and rewards remain open.
