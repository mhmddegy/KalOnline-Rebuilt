# AuthSvrT Packet Codec

The original format switches are saved at `WritePacketV` (`0x41DC10`), `ReadPacketV` (`0x41DE60`) and `ScanPacketV` (`0x41E170`). The rebuilt handlers can use typed, bounded field operations in `PacketCodec.h`.

| Format | Wire bytes | Read behavior |
| --- | --- | --- |
| `b`, `B` | 1 byte | `b` copies a byte. `B` sign-extends it to a 32-bit integer. |
| `w`, `W` | 2 bytes, little endian | `w` copies a word. `W` zero-extends it to 32 bits. |
| `d` | 4 bytes, little endian | Preserves all 32 bits. |
| `I` | 8 bytes, little endian | Preserves all 64 bits. |
| `s`, `S` | NUL-terminated bytes | `s` borrows the input address. `S` copies to the destination. A null write pointer emits a single zero byte. |
| `m`, `M` | Exact caller-supplied byte count | `m` copies. Unbounded native `ReadPacketV` supports `M` as a borrowed block. Native `ScanPacketV` has no `M` case. |

The scanner checks whether each scalar fits before writing or advancing. An unbounded native read has no such checks. For scanner strings, `s` consumes up to the smaller of the caller limit and available bytes. If that range contains no NUL, it yields the static empty string at `0x438100`. `S` copies up to its capacity or input end, and if no NUL was copied it overwrites the last copied byte with NUL. Empty scanner input writes an empty string for `S`.

The rebuild uses typed calls. Short strict reads report failure and leave the cursor and output intact. Native `ScanPacketV` also skips consuming the variadic output argument on a scalar miss and continues interpreting the format. That multi-field malformed behavior and the native diagnostic path for unknown formats are still open.

Local Debug and Release tests compare the written bytes, widening, borrowed and copied fields, and bounded truncation. The startup frame now uses the writer and retains its existing loopback byte check. Per-handler bounds, original runtime traces and malformed format behavior still need verification.
