# Game and Command Receive Framing

| Auth IDA anchor | Recovered behavior |
| --- | --- |
| `0x4165E0`, `0x417010` | The packed game header is a little-endian total length of two bytes and an opcode of one byte. Payload starts at offset 3. Partial input remains in the read buffer. Complete packets advance by their declared total length. |
| `0x4165B5`, `0x417010`, `0x41DC10` | The active IDA game connection startup write uses opcode 0, format `bd`, byte value 1, and the 32-bit configuration timestamp. The frame begins `08 00 00 01`, followed by the timestamp in little-endian order. The [workspace PE](../reverse/PACKED_STARTUP_EVIDENCE.md) emits a different greeting. |
| `0x406690` | Skip leading LF, find the first CR, replace it in place with NUL, and proceed to the next line. Preserve an unterminated suffix. Close when the suffix fills the 8,000-byte buffer without CR. |
| `0x41664F`–`0x416655` | The original bytes `0F B6 48 02 85 C9 7D 7C` zero-extend the opcode, test the resulting register and branch to the normal packet queue. The adjacent sync-queue branch is unreachable from this condition. |
| `0x406560`, `0x416350` | The command and game completion callbacks dispatch the original buffer pointer, release socket then buffer, free the job, and decrement the shared pending-packet counter. |

The framing helpers have local Debug and Release tests for header splits, coalesced frames, command delimiter handling, full command input and startup bytes. Game lengths below the header or above the receive capacity return an invalid result in the rebuild. The original game reader has no explicit check for those values. Exact malformed-input behavior and byte-for-byte original runtime traces are open.

The game and command socket bases now invoke the framers and post complete frames to IOCP. The posted completion holds the original buffer and socket through dispatch. The game base sends the startup bytes after the shared connection setup. Loopback tests verify startup bytes, both callbacks, the pending count while a handler runs, and socket retention through close until the handler returns.

An explicit `Country` in `AuthConfig.txt` selects the packed repack greeting. The frame begins `09 00 00 02`, followed by the little-endian timestamp and the low byte of `Country`. Configurations without `Country` keep the IDA version-1 greeting. [Packed greeting evidence](../reverse/PACKED_STARTUP_EVIDENCE.md)

The [game and command pool evidence](../reverse/game-command-packet-pools.json) shows distinct spin-locked free lists. Each job is 24 bytes. Its socket pointer slot becomes the free-list link when the job is recycled. Both readers increment the shared pending count before allocating and retaining the buffer and socket. Completion dispatches through the original payload address and releases the socket, then the buffer, then returns the job to its pool and decrements the count. The rebuild shares the pool implementation with Billing and Netmarble and keeps a separate free list per job type.

The rebuilt fixture posts two jobs in succession for each socket type, holds the second handler while closing the socket, and checks its borrowed payload, socket lifetime and pending count through release. Allocation and posting failures close the rebuilt socket and roll back the count and any references acquired. The native readers leave these results unchecked. Original runtime comparisons for pooling, failure paths and shutdown remain open.

## Packet job pool lifecycle

The command allocator at `0x408190` and the game allocator at `0x41B8D0` pop the head under their respective spin locks. Both release the lock before allocating a new `0x18`-byte job when the list is empty. The recyclers at `0x408240` and `0x41B980` store the old head in offset `0x10` of the returned job, then publish that job as the new head. The rebuilt `PacketJobPool::Alloc` and `Free` use the same lock scope and last-in, first-out order for separate template specializations. [Allocation and recycle instructions](../reverse/game-command-packet-pools.json)

The native initializer slots `0x43C054`, `0x43C06C`, `0x43C090`, and `0x43C0C8` register cleanup for Billing, command, Netmarble, and game, respectively. The CRT calls those callbacks in reverse order at ordinary exit. Each pool drains its free list under its spin lock and deletes the cached jobs. The rebuild defines the four pools in `ProtocolSocket.cpp` in native registration order. The Debug and Release application MAP files show the four initializers in that sequence. [CRT and pool instructions](../reverse/game-command-pool-lifecycle.json)

The Debug and Release `-VerifyPacketPoolLifecycle` fixture prequeues two three-record batches per pool and dispatches through the real socket readers on one IOCP worker. It checks the wire replies for game and command and checks that Billing and Netmarble recycle all three jobs per batch. Each pool reuses its three distinct jobs in reverse order on the second batch. After the worker joins with zero pending jobs, normal CRT exit deletes all twelve jobs in per-pool free-list order. The fixture verifies game, Netmarble, command, then Billing deletion. [Runner](../../tests/parity/verify-billing-pending.ps1)

The fixture uses worker join before process exit. The application initializer audit identifies remaining ordering differences involving peer sockets, Billing expiry, and IOCP buffer cleanup. Overlap with live callbacks still requires matching-original runtime evidence. [CRT teardown audit](../reverse/STARTUP_SHUTDOWN.md#peer-packet-pool-and-iocp-crt-teardown)

## Failed IOCP Post

Native `CIOObject::PostObject` at `0x404A48` returns the Win32 result. The command caller at `0x406774` advances past the line without checking it. The ordinary game caller at `0x41670A` jumps back into its framing loop without checking it. Both have already incremented the shared pending count and retained the socket and buffer. A failed post supplies no worker completion, so these call paths leave the job and its ownership outstanding. The rebuild rolls back that ownership and abortively closes the connection. See the [post routine](../reverse/function-404a30-disasm.json) and the [game and command pool instructions](../reverse/game-command-packet-pools.json).

The Debug and Release Win32 `-VerifyPacketPostFailure` fixture uses a live worker for socket receives and directs just the packet-job post to a null port. Both loopback readers reach the real `PostQueuedCompletionStatus` failure with `ERROR_INVALID_HANDLE` and one pending job. Each connection resets, the handler receives no callback, the pending count returns to zero, and releasing the caller's last reference permits destruction. After the worker retires, the fixture reacquires the original receive buffer from the pool. A repeat failure reuses the same job for each socket type and verifies distinct game and command pools. The native failure outcome and allocation-failure runtime coverage remain open. See [the loopback fixture](../../tests/parity/verify-billing-pending.ps1).

## Sync Queue Reachability

The only dispatcher reference to `g_syncPacket` is at `0x416661`. The preceding zero-extension and sign test send all 256 opcode values to the ordinary `CPacket` path. The other references are the CRT routines that construct and destroy the 256 entries of size `0x4C`. The rebuilt dispatcher uses the ordinary packet pool for all opcodes. It omits the dormant sync queue allocation. See the [IDA instructions and cross-references](../reverse/game-sync-packet.json).

The dormant branch retains the buffer and socket, pushes the packet under the queue's diagnostic critical section, unlocks, increments the queue count and posts only on the transition to one. The callback at `0x4163A0` locks for the front and pop operations, releases the lock before dispatch, then releases the socket and buffer. It decrements the shared pending count before decrementing the per-queue count and repeats if that count remains nonzero. The ordinary callback at `0x416350` follows the same socket and buffer release order, recycles its job and then decrements the shared count.

The Debug and Release Win32 `-VerifyParallelGamePackets` fixture holds the first game callback on one IOCP worker and observes the second callback enter on another. The complete frames use opcode `0x80` and share the first payload byte that the dormant branch would use as its queue key. The shared pending count reaches two, and both jobs retain the closed socket. Releasing the second handler drops the count to one and leaves the socket alive. Releasing the first handler permits destruction and drains the count to zero. Both handlers check their receive-buffer payload after close. The matching original runtime comparison remains open. See [the loopback fixture](../../tests/parity/verify-billing-pending.ps1).

The same fixture delivers the second frame in two pieces and verifies [carryover into a replacement receive buffer](IO_SOCKET_RECEIVE_COMPAT.md#carryover-while-a-game-job-holds-the-buffer) while the first callback retains its original storage.

## Unsupported Opcodes

For complete frames with unsupported opcodes, the [dispatcher default at `0x416F96`](../reverse/function-416a50-disasm.json) writes the peer address and packet metadata to `Auth_Exec.txt` through `ELOG`. The rebuild formats up to 64 payload bytes using two hex digits per byte in groups of four, with at most 32 bytes per row. The dump is bounded to the validated frame. The loopback fixture verifies the address and metadata rows, the dump for a four-byte payload, the empty-payload case, silence with exception logging disabled, and a successful user-count query after those frames. Original runtime formatting remains open.
