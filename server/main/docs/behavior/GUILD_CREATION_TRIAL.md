# Guild creation trial

The static reference is the x86 MainServer - 3.exe at base `0x400000`, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. An independent PE mapping matches these active IDB ranges. The ordinary trial has a source implementation. Original process and composed SQL comparisons are pending.

| Range start | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x412A50` | 1077 | `1f7259d4532a24f0538fbe232aff80c5b25edf23d2bea41563154f91a1329c66` | Admission, temporary association and Data39 |
| `0x412EF0` | 289 | `3ec886d5d78d388ad1bb82adddddf81a9b55354a51204dd6c8a714b65a3c9f5e` | Data9 result and cooldown cancellation |
| `0x413020` | 636 | `fe4469b27f1edba92c6c3aaa3dc7732802ed38fde4219cf37ab8bf75bc9a9d80` | Consent decisions and leader prompt |
| `0x4132A0` | 109 | `defb65aab235b9edbc7f4ad8cf9f6a2e1db1e3a2179f9bb2e18484342b051086` | Pending-consent scan |
| `0x413310` | 110 | `31d1cd25201a8a9c42d1af99c655e2ed8b9e6165146fc9d7be7d9c02229b77f9` | Name eligibility and Data41 |
| `0x413380` | 1041 | `51d78a4e55723cec46adaaa3c3f91f5e3363eafb7c8aaf5c689b13b293d9189a` | Name reply, fee, final association and writes |
| `0x412520` | 504 | `7510a4b89c5cd83c1ba9b6f33d45c5a358ac78fe28a1bd18cd6bf290cb656f4e` | Temporary guild retirement cancellation |
| `0x44F390` | 49 | `3cace0841c7fcd4788739459af4c297fd8c36ac8dccd29e331c4f4db24b54332` | Party copy lock and forwarder |
| `0x44F3D0` | 109 | `2ac3cd6aaf8fa6d4849a8cd9573c0564d6147e7034bac45ae3d4f356092d3656` | Party retained-list construction |
| `0x4023F0` | 51 | `1a155ed4153f6b2dd7750295152c263930505bab83f5cb34952ee4f12a38a787` | Retained player prepend |
| `0x402430` | 47 | `eae5b712eca29faa3ce3eb0b0e5e2dadd582ab4e3858715fc092f3ca5ad42929` | Retained-node release and next |

## Admission and cooldown

The entered C2S46 dispatcher takes mode 1 without additional fields. `0x412A50` checks existing GID (13), level below 30 (7), absent party or fewer than six members (12), and party ownership (11). The ownership check comes before size and fee. The leader must have at least 100,000 in its held Money stack, or 100 when System0x100 applies (8). Any party member with nonzero GID blocks the trial (13). The signed sum of members' contribution fields must be at least 60, or 1 with System0x100 (9). It uses persisted contribution, distinct from combat level.

`0x412C7E` reserves a temporary guild under the creator's persistent PID. For each current party member, `0x412D78` creates and retains an associated guild entry, rank 1 for the creator and rank 8 for the other members. Data39 at `0x412E6E` sends `dbm {leaderRuntimeID,count,count × persistentPID}` in reverse party roster order. `0x44F3D0` iterates the roster and `0x4023F0` prepends each retained player. `0x412D14` then follows the temporary nodes through `0x402430`, writing one PID at `0x412DB6` before advancing. No initial fee debit or S2C success occurs before the Data reply. The v1 Original capture reached Data39 and showed PIDs 8425 through 8420, in reverse of the fixture's original expectation. The revised fixture and writer use the recovered order.

D2M9 `ddd {leaderRuntimeID,offendingPID,deadline}` resolves the retained leader. Offending PID zero causes private 94 `b {2}` to each other trial member, then private 94 `bb {0,14}` to the leader. A nonzero valid member PID instead gives the leader 94 `bbsd {0,6,memberName,deadline}` and cancels the trial. An unknown offending PID cancels it and returns private result 1.

## Consent and cancellation

C2S46 mode 3 reads one consent byte. `0x413049` resolves the member by PID (missing 15). It permits rank 1 and rank 8 (others 16). The nonleader changes from rank 8 to rank 7 before the broadcast. Every linked member receives 94 `bbsb {0,17,memberName,rawConsent}`. A zero consent cancels immediately after that notice. A positive consent repeats the rank scan, and the moment no rank 8 remains, the retained leader receives private 94 `b {4}`. The mode's no-guild fallback is private 94 `bb {0,1}`.

At `0x41254B`, normal retirement checks the temporary registry before ordinary guild logout. A retiring trial member causes a 94 `bbs {0,3,departingName}` broadcast to the other linked members, removes the temporary registry key, and invalidates the trial. `0x411780` is idempotent and releases all remaining member associations. This is an essential ownership path for disconnects and should be exercised before promoting a trial to persistent membership.

## Naming and promotion

C2S46 mode 5 decodes a NUL-terminated name from the request. `0x413322` requires the actor PID to match the active temporary GID (22). The localized name predicate returns 18 for invalid text. A cached duplicate returns 19, otherwise Data41 receives `ds {leaderRuntimeID,name}`. D2M11 returns `dbs {leaderRuntimeID,result,name}`. Result 2 becomes private result 1; any other nonzero becomes 19. A successful result with a pending rank-8 member returns 20, retaining the trial.

The successful reply rechecks the leader's signed fee availability. `0x41346E` debits through the Money item virtual with mutation reason 31. Zero remaining quantity triggers the inventory detach at `0x41347C`. Next it applies the approved name, changes each saved nonleader rank to 6, and replaces the temporary registry entry with the persistent guild. At `0x4135DA` the guild total derives only from the leader's contribution times 10,000, clipped to the accepted signed range. Every linked member receives 94 `bbs {0,21,name}` then guild member and totals views 94/6 and 94/8. `0x4136F7` writes Data42 `ds {GID,name}`. Data43 `dd {GID,memberPID}` follows in signed PID order for each nonleader. The command has no extra private success. A failed persistent-registry insertion after the fee logs the insert error, invalidates the trial, and returns 1.

The implementation reuses the current party order, Money operation, guild member/totals codecs, and Data43 writer. Temporary guild IDs reserve the six participant sessions until cancellation or promotion. The leader owns outstanding cooldown and name replies, including delayed replies to a canceled trial. An exact name echo is required before the reply can change the cache. The stage checks the full participant set and prepares permanent associations before debiting or publishing. A failed candidate leaves the permanent registry and wallet intact. Unsolicited and concurrent name requests, temporary-guild management routes beyond consent/naming, and active ride or war effects remain outside this comparison.

The guarded cancel and finish cases use six normal entered party members. They cover admission, Data39, a blocked member, decline and retirement cancellation, the last-consent prompt, early and duplicate name responses, the reason31 debit, Data42 and all five Data43 rows, live status/member views, and ordinary retirement. Direct sibling Data41/42 binding and SQL checks are separate. Composed persistence, restarts, novice fee, and remaining timing/failure cases require further verification. [Prior membership evidence](../reverse/guild-membership-prerequisites/CONTRACT.md).

The v2 Original cancel run reached all six Auth retirements and logged normal shutdown. The bootstrap comparison still expected the base fixture's maximum item ID `0xc`. The guild creation peer advertises 8501 for its founder wallet, so both revised profiles derive the expected `0x2135` banner from that same configured value. The accepted packet checks and failed v2 comparison are retained.

Six-member cancel and success now pass bounded Original/Debug/Release process comparison; [proof](../reverse/guild-creation-trial-runtime/README.md). Composed SQL and wider boundaries remain open.

Four rebuilt Main/Data Win32 six-client disposable SQL pairings pass full rows and cold reload; [proof](../reverse/guild-creation-composed-sql/README.md).
