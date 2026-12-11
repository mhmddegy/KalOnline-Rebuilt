# CIOBuffer Pool

AuthSvrT uses 8,000-byte payloads and four singly linked free lists. The Win32 object is `0x1F4C` bytes. Its payload starts at offset 0, followed by the byte count at `0x1F40`, reference count at `0x1F44`, and link at `0x1F48`. Each eight-byte slot has a head pointer and a `CIOSpinLock`.

| Auth IDA anchor | Behavior |
| --- | --- |
| `0x410670` | Initialize a slot with an empty head and a clear spin lock. |
| `0x40E760` | Increment the allocation cursor and mask with 3. Pop the selected head under its lock. Allocate a block on a miss. Reset size, reference count, and link to 0, 1, and null. The payload bytes are untouched. |
| `0x404A10`, `0x404990` | Increment and decrement the reference count atomically. Only a transition to zero returns the buffer to the pool. |
| `0x40E810` | Decrement the release cursor and mask with 3. Push onto the selected head under its lock. |
| `0x40E870`, `0x40DF10` | At static teardown, free the IO thread arrays before draining the four free lists. A checked-out buffer is outside those lists. |

The rebuilt IOCP runtime owns final buffer cleanup. Its worker-slot vector is destroyed immediately before the cleanup member drains the four lists. Both Win32 fixtures verify this order after GUI Shutdown. [Shutdown trace](../reverse/STARTUP_SHUTDOWN.md#completed-gui-shutdown-with-both-peers)

The live Auth IDB shows `0xFFFFFFFF` at `g_nAllocBuffer` (`0x43D1F0`) and zero at `g_nFreeBuffer` (`0x445774`). The first four allocations select slots 0, 1, 2, 3. The first four final releases select 3, 2, 1, 0. These constants and the four-slot mask differ from the sibling DBSvrT reconstruction.

## Verification

The Win32 test verifies reuse order, ownership across a partial release, size reset, retained payload bytes, and that draining the pool leaves a checked-out buffer live. The source drains the pool during static cleanup. Recheck teardown order once accepted sockets and process shutdown are connected.

For the golden comparison, trace allocation and final release at the addresses above during one loopback connection. Retain a read buffer across a fragmented receive that rolls unread bytes into the next buffer. Compare slot indices, ref-count transitions, unread byte counts, and release order through disconnect and application shutdown. The socket receive path and original-versus-rebuild trace remain open.
