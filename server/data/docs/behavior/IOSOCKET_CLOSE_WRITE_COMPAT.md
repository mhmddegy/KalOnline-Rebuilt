# IOSocket Close / Write Compatibility

Source evidence:

- `CIOSocket::WriteCallback` at `0x40b810`
- `CIOSocket::Write(CIOBuffer*)` at `0x40bd10`
- `CIOSocket::Write(char*, size_t)` at `0x40bf00`
- `CSocket::OnClose` at `0x410e60`

## Recovered Behavior

- The close callback atomically exchanges the socket handle with `INVALID_SOCKET`.
- If a socket was present, virtual `OnClose()` runs before the OS socket is closed.
- Close sets `SO_LINGER` with `{ l_onoff = 1, l_linger = 0 }`, then calls `closesocket`.
- `CSocket::OnClose` logs `close connection %s` using `inet_ntoa(m_addr)`.
- Raw `CIOSocket::Write(char*, size_t)` splits outgoing data into chunks no larger than `8000` bytes before queuing/writing each chunk.
- Direct `CIOSocket::Write(CIOBuffer*)` accepts original pooled buffers, queues them, coalesces tail buffers when possible, posts overlapped `WSASend`, and returns completed buffers through `CIOBuffer::Free`.

## Rebuild Notes

The rebuild now preserves the observable close ordering, abortive `SO_LINGER` close option, connection-close log string, 8000-byte raw write chunking, `CIOBuffer` ownership transfer, queued-buffer append, tail-buffer merge, pending-byte accounting, overlapped `WSASend` continuation, and per-operation completion refs.

Remaining parity work is runtime golden tracing for close/write races and exact failure/fatal behavior around unusual overlapped socket errors.
