# Initial client greeting

`CSocket::OnRead` at `0x4944F0` reads a little-endian total size, retains incomplete input at `0x49455E`, and advances by each complete frame. The unsigned size check at `0x494597` caps incomplete frames at 8,000 bytes. The constructor zeros both substitution rows. At `0x494625` each complete frame selects a receive row and advances the receive counter. `Decode` at `0x496B90` decodes the opcode and payload bytes. The original's row-zero maps at `0x4C0E50` and `0x4C7250` are inverses. All 256 bytes of each map match the supplied original at PE file offsets `0xC0E50` and `0xC7250`.

The ordinary client greeting is opcode 8. `CSocket::Process` at `0x494C6C` checks the connection state and reads a four-byte client clock, then chooses a row in the range 1–63 and a challenge in the range 100,000–2,000,000,000. With the optional security flags clear, the write at `0x494DC1` sends opcode 42 under row zero, then changes both substitution rows at `0x494DD5` and `0x494DE7`.

| Offset | Decoded reply field |
| --- | --- |
| 0 | Total size, `u16` little endian |
| 2 | Opcode 42 |
| 3 | Challenge, `u32` little endian |
| 7 | Substitution row, `u8` |
| 8 | Main executable PE timestamp, `u32` little endian |
| 12 | Listener startup epoch, `u32` little endian |
| 16 | System and Event words, two `u32` little endian |
| 24 | Server ID, age limit, and country, three `u8` values |

`InitRandom` at `0x496BE0` seeds a 32-word ring from wall-clock seconds, sets the index to two, and advances the ring 310 times. `Random` at `0x496C80` adds the word three slots behind the destination. The inclusive range operation at `0x406E2B` uses unsigned division. `CServer::Start` at `0x47E5F8` separately records its start epoch before opening the listener.

With synthetic loopback peers and empty object configs, the original received `07 00 A3 25 6F F4 FA` on two new clients. It returned the 27-byte greeting for both a single write and three fragments. The fixture saw an empty receive queue before completing the fragmented frame. The example first wire reply was `1B00161817751AA0788E554EF13E992D292929292929292929FA29`. Decoding yielded row 59 and challenge 790,802,845. The next greeting produced row 59 and challenge 1,978,615,149. Both pairs agree with the first four random draws for the original launch epoch.

Both Win32 builds matched the reply layout, row-zero encoding, first four random draws for their launch epochs, and shutdown. The fixture validates the image's own PE timestamp and the listener's wall-clock start time. It saves the raw and decoded frames for each executable.

The rebuild's IOCP connection retains incomplete input and owns the greeting buffer until its write completes. The accepted endpoint log uses the network-order numeric port loaded by the original constructor at `0x494337`. This field has static corroboration. The [admission trace](CLIENT_CAPACITY.md) covers ordinary loopback capacity handling. Client-clock offset effects, switched-row processing, coalesced legal application frames, and later dispatch are open.
