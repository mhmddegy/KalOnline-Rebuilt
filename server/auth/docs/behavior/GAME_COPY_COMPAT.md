# Game Character Copy Forwarding

The jump table in `CSocket::Process` at `0x416A50` routes wire opcodes 12 and 13 to `0x416E66` and `0x416F29`.

| Direction | Opcode | Payload |
| --- | ---: | --- |
| Game to Auth request | 12 | `dbdss` for client ID, unsigned destination server ID, character ID, source name and new name |
| Auth to destination game | 8 | `dddss` for source socket ID, client ID, character ID, source name and new name |
| Game to Auth answer | 13 | Source socket ID as a dword, followed by opaque bytes |
| Auth to source game | 9 | The opaque bytes from the answer |
| Auth to requester when destination is missing | 9 | `db` for client ID and result 5 |

The request looks up the destination server using `CServer::ScanSocket` at `0x414020`. It uses the first matching socket in registry key order. The forward consumes exactly two NUL-terminated names and omits any bytes after them. The answer looks up a socket by ID using `CServer::FindSocket` and sends every byte after that ID as the payload, including an empty payload. A missing answer socket is silent. Both lookups take a reference and hold it through send submission.

The rebuild bounds both request decoders and drops a forward whose reconstructed frame exceeds the 8,000-byte send buffer. The original `CSocket::Write` path does not perform that capacity check before writing the payload. The rebuild allocates from the IO buffer pool and transfers ownership to the destination's write queue.

Two loopback game peers verify exact requests and answers, trailing request bytes, an empty answer payload, a missing destination, and an answer addressed to a closed socket. Both sockets release after the exchanges.

## Packed Reference Comparison

`tests/parity/game-copy-reference.json` records 17 frames from the SHA-256-verified packed reference and 17 from the Release Win32 game socket fixture on Windows build 26200. The capture compares registration and counts, request and answer routing, an empty answer, missing destination and a closed source. All 15 non-startup frames match after masking the capture-local socket ID. The two startup frames differ after masking the module timestamps.

| Executable | Startup bytes with timestamp masked |
| --- | --- |
| Packed reference | `09 00 00 02 00 00 00 00 00` |
| IDA-derived socket fixture | `08 00 00 01 00 00 00 00` |

The packed timestamp is `0x42F83E10`, the same as its on-disk COFF timestamp. The final byte is the low byte of `Country` and defaults to zero. The IDA path at `0x4165B5` uses version 1 with the `bd` format. The table records the earlier listener-only capture. The rebuild now retries adapter enumeration on overflow and uses the packed version-2 greeting when `Country` is set. See [workspace PE startup evidence](../reverse/PACKED_STARTUP_EVIDENCE.md).

The full Debug and Release applications match all 17 frames with `Country = 2` using disposable SQL and two loopback peers. Both startup frames normalize to `09 00 00 02 00 00 00 00 02`. Release also matches all 17 frames with `Country = 258`, which encodes the same low byte. The runner masks only the executable timestamp and capture-local socket ID. [Comparison procedure](../../tests/parity/README.md)
