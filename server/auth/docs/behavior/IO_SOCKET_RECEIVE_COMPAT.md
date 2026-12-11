# CIOSocket Receive Evidence

The rebuild uses this Win32 IOCP receive path for adopted sockets and connections created by the game and command listeners and peer connectors.

| Address | Contract |
| --- | --- |
| `0x40E8F0`, `0x40E9C0` | The Win32 object is `0x6C` bytes. The socket is at `0x10`, the critical section at `0x14`, read/write `OVERLAPPED` records at `0x34` and `0x48`, read buffer at `0x5C`, write head and tail at `0x60` and `0x64`, and pending write count at `0x68`. The destructor releases the read buffer and frees queued write buffers. |
| `0x40DD40`, `0x40DDB0`, `0x40DDE0`, `0x40DED0` | The embedded lock is a Win32 critical section followed by two diagnostic return addresses. Enter tries before waiting, then records the addresses. Leave clears both slots, then leaves the critical section. |
| `0x40F4C0`, `0x40EBF0` | Associate the socket with the existing IOCP using the socket object as key. Set `SO_RCVBUF` and then `SO_SNDBUF` to zero before calling `OnCreate`. Base `OnCreate` posts `Read(0)`. Vtable slot `0x42EFC4` points to `__purecall` for `OnRead`. |
| `0x40EC60` | Keep the unread suffix. Move it in place for an exclusively owned buffer, or allocate a fresh buffer and copy the suffix when another owner retains the original. Acquire the IO reference before `WSARecv`. A pending or synchronous successful post defers release to completion. A synchronous failure closes and releases. |
| `0x40ED7F`–`0x40EDC1` | Report synchronous receive failures through `LOG_ERR("CIOSocket::Read %x(%x) err = %d", socket, this, error)`. Errors 10038, 10054 and 10053 skip the log. Both paths close the socket and release the receive reference. |
| `0x40EB60`, `0x40EC10` | Dispatch by the read and write overlap addresses. Failed reads close, successful zero-byte reads close, and successful nonempty reads update the size before invoking `OnRead`. A failed write has a separate release path. |
| `0x40EA70` | Atomically exchange the socket with `INVALID_SOCKET`. The winning caller invokes `OnClose`, sets abortive linger, closes the handle, and releases the owner reference. |

The local loopback test adopts a connected handle, feeds three fragments, and verifies both shared-buffer rollover and in-place compaction. It then sends peer EOF and checks that `OnClose` runs once and that the last completion releases the socket. Debug and Release Win32 pass.

## Carryover While a Game Job Holds the Buffer

Original `Read` checks the buffer reference count at `0x40EC8A`. With one owner it moves the unread suffix in place at `0x40ECF2`. With another owner it copies only the suffix into a fresh buffer at `0x40ECB6`, releases the socket's reference to the old buffer and installs the replacement. It then stores the carried byte count and sets the next receive address immediately after the carried bytes. See the [IDA read instructions](../reverse/function-40ec60-disasm.json).

The Debug and Release Win32 `-VerifyParallelGamePackets` fixture prequeues a five-byte frame and the first four bytes of a second frame before the socket posts its first receive. The fixture checks that one receive delivered all nine bytes and holds the first game job on an IOCP worker. Sending one final byte completes the second frame. The second job runs on the other worker, uses storage outside the first job's buffer and sees the full carried frame. Both jobs check their headers and payloads after abortive close. The socket is destroyed only after the final job releases it and the shared pending count drains to zero. The matching original runtime comparison remains open. See the [loopback fixture](../../tests/parity/verify-billing-pending.ps1).

## Receive Diagnostics

The [Win32 diagnostics fixture](../../tests/parity/verify-lock-diagnostics.ps1) uses an unconnected TCP socket to verify the exact error row for 10057, one close callback, and destruction on release of the caller's last reference. Calling `Read` with an invalid socket exercises error 10038 and produces no extra log row or close callback.

The same fixture injects `WSAECONNRESET` (10054) and `WSAECONNABORTED` (10053) at the synchronous `WSARecv` boundary on real TCP handles. The rebuild closes each handle, calls `OnClose` once, releases the posting reference and leaves the caller's reference intact. No read callback or extra error row appears. Debug and Release Win32 pass. The injected errors verify the application branch. Winsock delivery of these errors and the native runtime comparison remain open. See the [IDA receive instructions](../reverse/function-40ec60-disasm.json).

See [CIOSocket Send Queue and Graceful Close](IO_SOCKET_WRITE_COMPAT.md) for the write-side implementation and verification.
