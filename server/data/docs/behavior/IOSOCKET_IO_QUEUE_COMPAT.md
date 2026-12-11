# IOSocket IO Queue Compatibility Notes

## Evidence

- `CIOSocket::CIOSocket` at `0x40b700`
- `CIOSocket::~CIOSocket` at `0x40b780`
- `CIOSocket::WriteCallback()` close helper at `0x40b810`
- `CIOSocket::OnIOCallback` at `0x40b8f0`
- `CIOSocket::OnCreate` at `0x40b980`
- `CIOSocket::ReadCallback` at `0x40b9a0`
- `CIOSocket::Read` at `0x40b9f0`
- `CIOSocket::WriteCallback(unsigned long)` at `0x40bb90`
- `CIOSocket::Write(CIOBuffer*)` at `0x40bd10`
- `CSocket::OnRead` at `0x410c70`

## Recovered Behavior

- The socket owns one lifetime read buffer allocated by `CIOBuffer::Alloc`.
- `OnCreate` starts the read path by calling `CIOSocket::Read(0)`.
- `ReadCallback` adds the transferred byte count to the read buffer size and invokes virtual `OnRead`; a zero-byte transfer closes the socket through the close callback path.
- `CIOSocket::Read(left)` preserves `left` unread bytes by compacting them to the start of the read buffer before the next receive.
- `CSocket::OnRead` walks complete packets from the read buffer, stops on partial frames, and passes the leftover byte count back to `CIOSocket::Read`.
- Packet opcodes `>= 81` follow the original invalid-packet branch and log `Invalid packet Type at CSocket::OnRead\n`.
- `CIOSocket::Write(CIOBuffer*)` keeps a first/last write queue, tracks pending write bytes, appends buffers when the head is active, and merges into the tail when the head and tail differ and the merged tail would not exceed `8000` bytes.
- `WriteCallback(transferred)` only completes the head buffer when `transferred == head->m_dwSize`; it subtracts pending bytes, advances the queue, and frees the completed buffer.
- If another write buffer is queued after the completed head, `WriteCallback(transferred)` immediately posts `WSASend` for the next head buffer and holds a general ref for that overlapped write.
- The no-argument `WriteCallback()` helper is the original close path: exchange socket with `INVALID_SOCKET`, call virtual `OnClose`, set abortive `SO_LINGER`, close the socket, and release the live-socket ref.
- Destruction releases the read buffer and frees every queued write buffer.
- `CIOSocket` now derives from `CIOObject`, zeroes read/write overlapped blocks, takes a live-socket general ref when a socket is attached, binds the native socket to the completion port in `Initialize`, and releases the live-socket ref during close.
- `OnIOCallback` routes read and write completions by comparing the returned `OVERLAPPED*` with the socket read/write overlapped members.
- `Read(left)` posts `WSARecv` into the unused tail of the read buffer and holds a general ref until the IO completion callback releases it.
- The first queued write posts one active `WSASend` for the head write buffer and holds a general ref until the write completion callback releases it.
- Failed read completions and synchronous `WSARecv` errors route through the close helper matching `0x40b810`; the original suppresses `LOG_ERR` for `10038`, `10054`, `10053`, and `10058`, and logs `CIOSocket::Read %x(%x) err = %d` otherwise.
- The `WSASend` error paths for `Write` and `WriteCallback` use the same suppressed socket-error set and log `CIOSocket::Write %x(%x) err=%d` or `CIOSocket::WriteCallback %x(%x) err=%d`.
- Write completion count mismatches log `different write count %x(%x) %d != %d`.
- Base `CIOSocket::LogErr` is a no-op compatibility sink; `CSocket` overrides it and routes the original base socket error strings through the DBSvrT logger.

## Current Rebuild Boundary

The rebuild now has the original queue, read-buffer ownership model, `CIOObject` inheritance, completion-port binding, overlapped callback routing, timer-priority wait loop, close helper routing, base socket `LOG_ERR` messages, and overlapped `WSARecv`/`WSASend` continuation with per-operation refs. The remaining socket lifecycle work is runtime golden traces for close/write races and the original server shutdown connection-drain lifecycle.
