# Client player state flag

The matching Main Original SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Read-only IDA data matches the ranges independently mapped from the PE at `0x400000`.

| Range start | Bytes | SHA-256 |
| --- | ---: | --- |
| `0x455665` | 152 | `6eb3b56bb32fe63e2f9e0ecfdcebc61134d739bc5f919ed48d35b0fa28043776` |
| `0x4BA6C4` | 16 | `6b619d6f22f65d0127fcf9caac6fce6a911d60fdb8c7cb18cd6961c490ab552b` |
| `0x449220` | 61 | `500960ef69b8a485bf3bdb2e69a2b20aad258fa98050a610c9761aefb8c443fa` |
| `0x4418E0` | 61 | `4ed3eb87d302d3eeb572aa625b590c55b381b5f749451d2d0e05478f17b16181` |
| `0x40B310` | 25 | `2e4c5286f8a58233f86ae06a8a60e9a46741394004c95606a8a60e9a46741394004c95606b0c8462fb45029e5` |
| `0x409910` | 42 | `e843b2a224287d68c901caeae36831325b63389c66727cc56dc81483f7991f02` |
| `0x40AC20` | 44 | `50c64116196ed036fcfa739a86d936b7a0e5e072cd64a408a401de0bdd558682` |
| `0x40B9E0` | 129 | `dc234ecfb3a186c0b5a8b8784b2aee5b324f6045f5b41d9b9a0b1367e0d47375` |

C2S88 checks the entered condition `(flags & 9) == 8` at `0x45566B` and scans one byte at `0x45568F`. A nonzero byte requests General State mask `0x800`; zero requests clearing it. Each branch tests that bit before invoking either player virtual, so duplicate requests are quiet. The normal dispatcher bounds the first payload byte and ignores any trailing data. The original's incomplete scanner failure remains outside this slice.

The matching player vtable resolves slots `+0x64` and `+0x70` to `0x449220` and `0x4418E0`. They respectively OR the mask or clear it with AND, then broadcast S2C46 `dd {actorId, completeGeneralState}` through `0x40B9E0`. The existing sight owner sends to the actor and visible players. A later scene reads the same live General State. The route has no Auth, Data, item, or character-property write. A client display label for this bit is unresolved.

Acceptance covers a loaded-only sender, values `0`, `1`, and `255`, repeated values, nearby and distant player recipients, and a new viewer's scene showing the active bit. Normal retirement should save the same persistent properties even with the flag set. The bounded Original/Debug/Release runtime comparison passes; see [proof](../reverse/client-player-state-runtime/README.md). Actual client meaning, failures and concurrency remain open.
