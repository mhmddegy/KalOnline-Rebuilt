# CIOSocket Send Queue and Graceful Close

| Auth IDA anchor | Recovered behavior |
| --- | --- |
| `0x40F110` | Split raw writes into blocks of at most 8,000 bytes. An empty raw write allocates nothing. |
| `0x40EF40` | Take ownership of the supplied block, return an empty block to its pool, and add its size to the pending count under the socket critical section. Submit the first block immediately. Later writes can merge into the tail if the tail differs from the in-flight head and the combined size fits. |
| `0x40EDD0`, `0x40EB60` | A full completion debits pending bytes, unlinks the head, posts the next block if present, and frees the completed block. Each post holds a general reference until completion or synchronous submission failure. |
| `0x40EDD0`, `0x40EF40`, `0x40EB60` | A successful short completion leaves the queue and count intact. A synchronous send error or failed completion releases the posting reference and leaves the queue intact. These paths do not close the socket. |
| `0x414150`, `0x40EAE0` | `PendingWrite` reads the stored byte count. Graceful close claims the handle once, calls `OnClose`, performs `shutdown(SD_BOTH)`, sets linger to five seconds, closes the handle, and releases its owner reference. |

The local Win32 loopback test queues a split payload and a small write while a single worker is still inside the read callback. It checks the full pending count before completions can run, verifies the byte stream and count after drain, and verifies peer EOF and socket destruction after graceful close. Debug and Release pass.

At `0x40EE16`, short writes go to `LOG_ERR` with the socket, object address, transferred count and queued size. At `0x40F045` and `0x40EF04`, synchronous send errors identify the first write or callback submission. Both skip the pending result and the same three Winsock errors. The write critical section records the acquiring and saved parent return addresses. Recursive entry writes the existing owner addresses to `ELOG` and calls `EBREAK`. A missing owner on leave and a held lock at destruction call `EBREAK`. See the [IDA instructions](../reverse/lock-and-write-diagnostic-flow.json).

The [Win32 component fixture](../../tests/parity/verify-lock-diagnostics.ps1) confirms the unconnected socket emits the regular error row and retains its pending count. The invalid socket emits no additional row. The rebuild calls `EBREAK` for an oversized block and returns it to the pool. It retains this capacity guard because the native branch can proceed with a size beyond the block storage. The raw write overload splits at capacity.

## Write Completion Errors

At `0x40EB9C` the original invokes the write callback for a successful completion, then drops that submission's reference at `0x40EBA4`. The short-count path unlocks and returns at `0x40EE24–0x40EE29` without retiring the head. For a full completion, it advances the head and unlocks before acquiring a reference for the next submission. If that submission fails synchronously, it releases the new reference at `0x40EF0F` and frees the completed head at `0x40EF2E`. The queued successor remains pending. See the [native send instructions](../reverse/lock-and-write-diagnostic-flow.json).

Debug and Release Win32 `-VerifySocketWriteEdges` hold the first write callback on a loopback socket until a second buffer is queued. The short case changes the count from five to four at the fixture callback boundary and verifies the `different write count … 4 != 5` row, all nine bytes still pending, and no next send. The full case calls `shutdown(SD_SEND)` before resuming the callback. The real next `WSASend` fails with `WSAESHUTDOWN` (10058), leaving four bytes pending and producing `CIOSocket::WriteCallback … err=10058`. In both cases an additional write stays queued, the callback leaves the socket open, and explicit close plus release destroys it. See the [loopback fixture](../../tests/parity/verify-billing-pending.ps1).

## Close Before Write Completion

Native abortive `Close` exchanges the socket handle for `INVALID_SOCKET` at `0x40EA82`, runs the close callback once, closes the old handle and drops the owner's reference at `0x40EACF`. The successful write callback still debits the completed head and passes the current handle to `WSASend` at `0x40EEB5`. The error filter at `0x40EED5` suppresses `WSAENOTSOCK` before releasing the attempted submission's reference. See the [abortive close instructions](../reverse/function-40ea70-disasm.json) and the [write instructions](../reverse/lock-and-write-diagnostic-flow.json).

Debug and Release Win32 add a case that closes twice and releases the caller's reference while the first successful completion is held. The peer receives the first five bytes, then observes an abortive reset. The socket stays alive until the held completion resumes. A fixture-only observer confirms one real next-buffer send failure with the invalid handle, the queued four bytes and `WSAENOTSOCK` (10038). The two earlier error rows remain the complete error log, and the object is destroyed with those four bytes still pending by the time the callback returns. Native runtime comparison and instruction-level close races during the actual send call remain open.
