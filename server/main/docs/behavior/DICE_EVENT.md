# Dice event

The matching Main Original is `MainServer - 3.exe`, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`, image base `0x400000`. Read-only IDA and independent PE section mappings agree on all ranges below.

## Normal wager

The entered C2S68 switch at `0x4545F4` scans a byte. Mode1 at `0x464C94` tests Event bit1 before any player data. It has no country predicate. Level less than 10 receives private S2C68 `bb {43,24}` before the remaining scan. `0x464CDD` then reads `bb {choice,stake}`. Choices0–3 and positive stakes1–10 are in the supported lane. Choice or stake above its maximum is quiet. A funded request selects the first matching owned item649 whose signed quantity covers the entire stake. It does not add quantities from different stacks. `0x464D0B` spends the stake with reason9 before any draw. Missing stock sends S2C68 `bb {43,25}` and logs `ProcessEvent() RemoveItem Error (%d)` with 649. It draws nothing.

`0x464D46` and `0x464D55` call the shared RNG in order through `0x406E10`. Each returns `1 + next % 6`. The result uses the sum and the literal signed DWORD table at `0x4D6A88`.

| Choice | Winning sum | Money per token |
| --- | --- | ---: |
| 0 | 2 through 6 inclusive | 500 |
| 1 | 7 through 12 inclusive | 500 |
| 2 | 7 | 3000 |
| 3 | 2 or 12 | 10000 |

A win constructs index31, prefix0, expected quantity `stake × multiplier`, version-1. Insertion `0x45DDC0` uses reason24, which is one of its capacity exemptions. Generated Money has no mentoring marker. The source and reward follow ordinary inventory/persistence callbacks. A loss has no reward. After those callbacks `0x464DC4` or `0x464E27` writes private S2C68 `bbbbb {43,26,won,firstDie,secondDie}`. No event timer, additional Data packet, or refill is owned by this route.

The rebuild rejects zero stakes and incomplete wager fields. The original selector checks only an upper stake bound, and its win path passes a null factory result without a validation branch. No matching runtime test is claimed for invalid stakes or missing Money definitions. The rebuild handles an unavailable reward safely and does not reverse the source debit. The guarded normal fixture uses generated tokens and Money definitions, preserves exact raw packets, and normalizes different natural dice only after checking each observed result and payout.

The first guarded attempt stopped during activation before any wager. Its expected level-ten S2C66 snapshot omitted the maximum physical attack contribution `18 × DEX / 77`. At DEX5 and STR60 the complete value is `1 + 30 + 10 = 41`, which agrees with the Original snapshot and the existing model. The retained `obj/dice-event-main-v1.log` records the rejected expectation. The fixture now asserts the complete snapshot with word41 at offset38.

## Matched PE ranges

| Address | Bytes | SHA-256 |
| --- | ---: | --- |
| `0x4545F4` | 85 | `AEF08624F8A8B874D4E6D3A9374139BBC5B46E4C53CFC7EC92D21BFA890BF5C8` |
| `0x464C94` | 417 | `0147BF57F78FF34618167B29EEC2588BD36C846497F4AAFC1CE395FAA83ECA54` |
| `0x4D6A88` | 16 | `C934E776AC33F4050F37ADF7A9E3AF2212BEADC21F514F39F6BED4A1DF8405FA` |
| `0x406E10` | 40 | `75FA5E8504C2EB52B8320CD4D09E9B94F636CC99A0470FB3B3FD7D324BBBB15F` |
| `0x45D1E0` | 126 | `8A0CC57FBC2FF39FAA27198BD8FAE455D1BEF0D695EEA364CBAC3941F41C4F0E` |
| `0x45DA90` | 165 | `CB7736547AF95E487E251591054FF1054B83AF346A2B92825AED5E265704C5C8` |
| `0x426110` | 94 | `4EFF45AA0350631E473B05C0E2AF3B3EFFBC6673499C0A9895465F129FED8DFB` |
| `0x45DE10` | 384 | `FACFA5C9983A5118BDC677A13F21D79E197F48AA0A28A9904DEE3C2F429ABD92` |


Five bounded Original/Debug/Release process profiles pass; [proof](../reverse/dice-event-runtime/README.md). Natural RNG is validated and normalized; zero/incomplete wagers remain guarded.

Four rebuilt Main/Data Win32 disposable SQL pairings pass bounded payouts and cold reload; [proof](../reverse/dice-event-composed-sql/README.md).
