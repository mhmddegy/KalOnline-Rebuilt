# Guild experience contribution

The matching Main PE has SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Read-only IDA ranges independently match the bytes mapped from the reference at image base `0x400000`.

| Range start | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x454C59` | 124 | `649b1fb4f67941f728c8c9566d568b194f554e03d14ddf6f9e1412c6477a3c1a` | C2S46 mode 12 dispatcher |
| `0x415600` | 679 | `00ef5c560c433e439f48f1cf01ae8f456eb3d93b7db34a69d8ed39f018c1fb4c` | Guild contribution and sends |
| `0x4167E0` | 396 | `bc97742c0b3a0356c5fbb8cc61be66748dfe954ce9a34fdcd09c01eca6e13378` | Live guild tier projection |
| `0x416B20` | 200 | `4c8da8f5445bea5217569f82947fc049975e08f1f003cfb3f6dd9ced1dffa885` | Ordinary guild tier calculation |
| `0x416BF0` | 191 | `328bb05e988e07e18a5996b43b049a1bda8548d8aec34b122e92b7fc7544acd0` | Novice guild tier calculation |
| `0x4D5678`, `0x4D66F0` | 800 each | `05fcf3d70987c50b59e04fb9168a0c74c81d93a64f6cd278b1fd6c948322de7b` | Identical 100 QWORD thresholds, also compared with the existing table in `CharacterExperience.cpp` |
| `0x45931E` | 197 | `3423d789f99bf3fd4185e9aeba671abeba135e624653ce5e153b594032f1c693` | Property 25 signed subtraction and notice |

The entered request is C2S46 `bb {12,selector}`. `0x454C86` requires a retained guild and otherwise returns S2C94 `bb {0,1}`. The owner at `0x415600` uses that association without a rank permission check. A zero EXP QWORD returns result `51` before reading the selector or checking the guild cap.

Selector `10` uses the smaller of the signed player balance and one tenth of the signed full level threshold. `0x415674` and `0x4156BD` call signed 64-bit division and `0x415691–0x4156A1` compare the signed upper and unsigned lower halves. A zero threshold selects zero. Any other selector takes the full balance. At `0x4156FB–0x415713` the selected amount narrows to a signed DWORD and must be positive. Invalid amounts return result `1` and log `CGuild::SetExpADD() exp cal error`, with the format consuming the selector and the low/high threshold DWORDs. The rebuild uses the bounded existing 0–99 threshold table. The original's out-of-domain table access remains outside the implemented scope.

The ordinary cap is `16,000,000`. System `0x100` enables the novice cap of `3`. The next test returns `53` when the cached guild EXP is already at cap. Otherwise the owner adds the requested amount using DWORD arithmetic and reduces it to the available room when the signed result exceeds cap. Both ordinary `0x416B20` and novice `0x416BF0` combine the EXP and contribution tiers and keep the recovered previous-level branch. `0x4167E0` updates linked players' guild levels and sends the existing `94/9 bdssbd` projection for ordinary ranks below 6 when the two low guild tier flags change. The level-two standard is zero, and levels three and four can expose the standard. Level updates precede the Data write.

`0x415859` emits Data50 `ddd {GID,PID,amount}`. The sibling Data codec applies it to `Guild.Exp` and writes the ordinary `LOG_DB(0,32,PID,GID,0,amount,0,0,0)` audit. Original Data evidence is `0x411D34` to `0x417EC0`, whose local SQL statement owner is a separate backend ownership question. At `0x41587E`, Main subtracts the applied amount via property 25 mode 0, flooring at zero using signed balance comparison and sending S2C69 `bII {25,balance,delta}`. There is no positive-award doubling on this path. `0x415897` then sends private S2C94 `bbd {0,52,amount}`. The ordinary retirement Data2 persists the player's EXP. No Data50 reply is expected.

Focused tests exercise signed conversion, partial and full amounts, cap precedence, novice and ordinary level changes, rank independence and literal packets. Two bounded normal-entry Original/Debug/Release process cases and direct Data50 Original/Debug/Release disposable SQL checks pass; see [process proof](../reverse/guild-experience-runtime/README.md) and [Data proof](../../../DataSvrT/docs/reverse/guild-exp-sql/README.md). Composed Main/Data SQL reload, novice runtime, failures and concurrency remain open.

The first guarded Original trace reached the tier-two donor presentation, a two-point player EXP debit, the private acknowledgment and the matching Data50. The collector then failed while treating Data50's guild ID as a client scene ID. The revised collector normalizes actor IDs only in the appropriate packet direction and retains the original Data50 unchanged.

Four rebuilt Main/Data Win32 pairings pass composed disposable SQL contribution, retirement and cold reload; [proof](../reverse/guild-experience-sql/README.md).
