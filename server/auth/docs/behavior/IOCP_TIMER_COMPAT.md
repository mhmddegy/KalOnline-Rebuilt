# IOCP Timer and Object Ownership

The application uses the reconstructed `CIOObject`, wait table, timer queue and completion workers. `CLogin::Start` schedules through that runtime. Startup and shutdown ordering differences remain in the [lifecycle ledger](../reverse/STARTUP_SHUTDOWN.md).

| Original code | Recovered behavior |
| --- | --- |
| `0x4057B0`, `0x40E180`, `0x40E1C0` | 16-byte Win32 object with a vtable pointer and total, timer and general counts at offsets 4, 8 and 12. The counters start at 1, 0 and 1. The last balanced release calls `OnFree`. |
| `0x40DF30`, `0x40E2C0`, `0x40E440` | Create an auto-reset event and IOCP, seed the one-day timer instance and register the event in the first of 64 wait slots. Wait registrations store a borrowed object pointer. |
| `0x40E330`, `0x40F570`, `0x4103D0` | Retain a timer reference, enqueue deadline/object/ID and signal the event when the new deadline is earlier. Compare signed 32-bit tick differences. Equal deadlines have no explicit tie breaker. |
| `0x40E4D0`, `0x40E3C0`, `0x40E6C0`, `0x40E400` | Pop due entries and post their IDs through IOCP with the object as the completion key. The worker calls `OnTimer` and then releases the timer reference. |
| `0x40E0F0`, `0x40E4D0`, `0x40E490` | Signal the wait thread to stop, release queued timer references without firing them, and fetch a chain of worker retirement completions. |
| `0x40E040` | Return 0 without an IOCP. Otherwise grow the handle and ID arrays, create a worker with its zero-based slot as the thread argument, record the returned ID, and increase the slot count. The GUI caller leaves 1 in ECX, which is copied to the ID slot before the CRT call. |
| `0x415E30`, `0x415D60`, `0x415D10` | Start timer ID 0 at 60,000 ms when System bit 8 is clear. Each callback runs one cache expiry tick and schedules the next. The Login object destructor calls `CLogin::Stop`. |

The Debug and Release [Login expiry fixture](LOGIN_STATE_COMPAT.md#scheduled-expiry-and-sql-reload) advances scheduling ticks through the live wait and completion path and observes the SQL reload on the tenth tick.

## Initial Account Timers

`StartThread` calls `CLogin::Start` at `0x40382C` and `CBillingLogin::Start` at `0x403831` after both peer startup calls succeed. Login tests System bit `0x08` at `0x415E38`. Billing tests `0x08` and `0x80` at `0x403AA8` and `0x403AB3`, then schedules at `0x403AC7`. Billing socket startup itself requires both bits at `0x403C33–0x403C44`.

The Debug and Release Win32 `-VerifyLoginTimerStartup` fixture verifies the initial account-timer call, ID, delay and insertion wake through backend readiness. It checks the handshake records for enabled peers and observes idle loopback listeners for disabled peers. Each mode runs in its own process and completes shutdown.

| System flags | Connected peers | Initial account timer |
| --- | --- | --- |
| `0x00` | None | Login, ID 0, 60,000 ms |
| `0x08` | Netmarble | None |
| `0x80` | None | Login, ID 0, 60,000 ms |
| `0x88` | Billing and Netmarble | Billing expiry, ID 0, 5,000 ms |

Matching original-runtime comparison remains open.

The combined case also uses the wall clock to verify the [first two Billing sweeps](../reverse/BILLING_EXPIRY_EVIDENCE.md#first-two-sweeps-after-backend-startup) and the pending entries retained after each callback.

A second combined-mode run verifies that Billing expires pending entries [during the reconnect delays before and after a refused retry](../reverse/BILLING_EXPIRY_EVIDENCE.md#sweep-while-reconnect-is-pending). The mock listener checks both Billing startup frames on the replacement connection.

## Initial Worker Pool

After registering the timer, `CreateIOThread` sets the slot count to the configured count at `0x40DFE1`. The loop at `0x40E01C` tries each slot and stores the handle at `0x40E02D` even if the CRT returns zero. It continues through later slots and returns success. `StartThread` calls Billing immediately after worker creation at `0x403804` and does not test the return value. See the [startup and allocation instructions](../reverse/iocp-add-thread.json).

The rebuilt application preserves failed slots and continues worker creation. If the CRT leaves the initial slot's ID unwritten, the rebuild reports zero. The native initial array comes from `CMemory::_malloc`, which provides no guaranteed initial value. This differs from Add Thread, where the original caller seeds the ID with 1.

The Debug and Release Win32 [pool failure fixture](../../tests/parity/verify-log-flush.ps1) fails the middle of three slots. A live worker receives a queued completion, Stack Dump shows two distinct worker IDs and the empty middle slot, and the retirement wait stays pending after both live workers suspend. The termination chain uses the configured slot count, so the two workers cannot reach the completion that signals the timer event. The fixture exits its own process after observing the pending wait. Native runtime fault injection remains open.

At `0x40DF55` and `0x40DF68`, the original stores the result of event and completion-port creation and proceeds to seed and register the timer. `RegisterWait` at `0x40E2C0` counts a null handle if a slot is available. If registration reports failure, `CreateIOThread` writes `RegisterWait error for timer` and returns before creating workers. The application starts Billing even after that return. See the [wait registration instructions](../reverse/function-40e2c0-disasm.json).

The rebuilt application follows this order. The Debug and Release [setup failure fixture](../../tests/parity/verify-log-flush.ps1) injects each failure in the backend after the database gate and observes the subsequent Billing diagnostic without a network connection. Only wait registration failure produces the timer error row. Event failure leaves completion service available, and port failure leaves Add Thread without a port.

### Successful peer connect with a missing shared port

`CIOSocket::Initialize` at `0x40F4DD` passes the socket and the shared port to `CreateIoCompletionPort` even when the shared value is null. Windows can create a new port for that socket. The original tests the return at `0x40F4E3`, leaves the returned port out of shared state, and calls the create callback on success. The rebuild now makes the same call and leaves the private handles to process teardown. See the [native socket and worker instructions](../reverse/peer-startup-missing-iocp.json) and [Windows completion port semantics](https://learn.microsoft.com/en-us/windows/win32/fileio/createiocompletionport).

The Debug and Release Win32 `-VerifyPoolSetup` fixture also forces shared-port creation to fail with successful loopback connections. It receives the first Billing startup record, opcode 12, and the Netmarble opcode 1001 handshake. Billing opcode 4 remains queued behind the first write, and Netmarble still reports 256 pending bytes because the completions are on private ports. The backend logs both connects in startup order and reaches readiness. Add Thread returns zero. See [the fixture](../../tests/parity/verify-log-flush.ps1).

### First timer and Shutdown without a shared port

`CBillingLogin::Start` schedules the first sweep after 5,000 ms at `0x403AC7`. The timer callback posts to the shared port at `0x40E3D8`. A failed post calls `EBREAK` and releases the general reference. No completion reaches the Billing sweep, so the sweep cannot expire entries or rearm itself. The retirement path at `0x40E659` separately posts the worker chain to the same port and enters the timer-event wait at `0x40E666` without checking the post result. See the [native timer and retirement instructions](../reverse/peer-startup-missing-iocp.json).

The Debug and Release continued-startup fixture observes one archived `EASSERT` report and an x86 minidump with exception code zero. A pending entry with an expired deadline remains present after that timer fires. Shutdown with the close argument set closes both peers and returns from backend database and configuration cleanup. The startup thread stays pending during the bounded observation, the window stays open, and the log contains `Shutdown started` with no completion row. The fixture exits its own process after observing those outcomes. Native worker failure can affect whether the original reaches this sequence.

### Worker dequeue without a shared port

At `0x40E6C3` the original worker reserves stack space and passes the address of its uninitialized completion key to `GetQueuedCompletionStatus` at `0x40E6E9`. It increments the worker counter at `0x40E6F7`, then dereferences that key at `0x40E70C` and proceeds toward virtual dispatch without checking the result. For a failed wait that dequeues no packet, Windows leaves the byte count and completion key outputs without a defined result. The native failure outcome and its timing relative to the first peer sends require a matching runtime trace. See the [IDA worker instructions](../reverse/peer-startup-missing-iocp.json) and the [Windows API contract](https://learn.microsoft.com/en-us/windows/win32/api/ioapiset/nf-ioapiset-getqueuedcompletionstatus#remarks).

The Debug and Release Win32 `-VerifyPoolSetup` fixture measures a null-port call on the test host. It returns `FALSE` with `ERROR_INVALID_HANDLE`, clears the overlapped output and leaves the seeded byte count and key intact. The rebuild initializes the key to zero and returns before counting or dispatching a callback. The fixture waits on the actual initial worker handle, observes exit code zero and checks that the running-worker count is zero. See [the fixture](../../tests/parity/verify-log-flush.ps1).

## Application Worker Retirement

At `0x40E64A` the wait loop posts the worker slot count minus one to the timer-instance completion key. Each worker posts the next lower value and suspends itself. The worker that receives zero signals the timer event before suspending. Since `0x40E6F7` increments the Status counter before dispatch and `0x40E719` decrements it after dispatch, the counter includes the suspended callbacks. The wait loop closes the timer event at `0x40E673` and leaves the port and worker handles open for process exit. Cross-references to the port at `0x445770` show one assignment during setup. The initializer destructor at `0x40DF10` frees the worker arrays. See the [IDA retirement evidence](../reverse/iocp-worker-retirement.json).

`CloseIOThread` sets the termination flag with `InterlockedExchange` and signals the timer event without acquiring the timer queue lock. `WaitThread` processes due timers, calls `WaitForMultipleObjects` at `0x40E5E2`, and checks the termination flag at `0x40E5EB` even if the wait failed. After posting retirement it calls `WaitForSingleObject` on the same event at `0x40E666` without an intervening reset. An unconsumed stop signal can release the retirement wait early. See the [stop entry](../reverse/function-40e0f0-disasm.json) and the [wait loop](../reverse/function-40e4d0-disasm.json).

The Debug and Release Win32 `-VerifyTimerRetirement` fixture holds a due timer callback under the queue lock and holds the only IOCP worker in another callback. The first stop request succeeds and the repeat returns false before the fixture releases the timer callback. In both scenarios the drain frees a future timer without dispatching it. With a valid wait table, the shutdown wait returns after the worker is released. Adding a null wait handle causes the multiple-object wait to fail and leaves the stop event signaled. The retirement wait returns while the worker is still held, and the previously queued due timer completes after the worker is released. A matching original runtime comparison remains open. See [the fixture](../../tests/parity/verify-log-flush.ps1).

In both executables, Add Thread increases the count during the drain and after shutdown completion. The three added workers that were present before retirement appear as Suspended in the OS. The new post-shutdown worker waits on the retained IOCP. The rebuilt Status row counts four suspended callbacks, including the worker configured at startup. Original Status pixels remain unverified. The reusable test runtime selects its join path so multiple test cases can recreate the IOCP in one process. See the [comparison](../../tests/parity/iocp-retirement-reference.json).

## Internal Timer Sentinel

`CIOTimerInstance::OnTimerCallback` samples `GetTickCount` at `0x40E44D`, adds 86,400,000 ms at `0x40E453`, and inserts a timer with the same object and ID at `0x40E46B`. It updates the cached deadline from the heap top at `0x40E47C`. This override rearms directly without going through the base completion post or taking another timer reference. [IDA instructions](../reverse/function-40e440-disasm.json)

The Debug and Release Win32 `-VerifyTimerSentinel` fixture controls the clock samples and observes the timeouts passed to the real wait loop. Two daily rearms cross the 32-bit tick wrap. An ordinary timer due 2,000 ms after each sentinel fires on the sole IOCP worker, confirming that no sentinel completion retired it early. Shutdown joins the worker and drains a third ordinary timer that is still pending. The fixture uses the reusable join path. Native runtime comparison remains open. [Runner](../../tests/parity/verify-billing-pending.ps1)

## Equal Timer Deadlines

The native comparator at `0x4103D0` returns true for a positive signed difference between deadlines. During insertion `0x4101CC–0x4101D6` stops moving the new timer upward when its parent has the same deadline. During removal `0x41043A–0x410467` compares the right child to the left and selects the right child on a tie. It then reinserts the previous last entry into the resulting hole. The installed MSVC v145 heap helpers implement the same selection and reinsertion. See the [IDA heap instructions and expected order](../reverse/timer-heap-order.json).

The Debug and Release Win32 `-VerifyEqualDeadlineTimers` fixture fixes the enqueue clock, starts the real IOCP wait loop with a single worker, and observes all due callbacks. The seven equal deadlines fire in order `1, 2, 6, 5, 3, 7, 4`. The mixed batch fires in order `2, 6, 4, 9, 5, 7, 1, 3, 8`. Both sequences follow the IDA heap with the initial housekeeping timer present. Direct native runtime traces and timer completion scheduling with multiple workers remain open. See [the fixture](../../tests/parity/verify-billing-pending.ps1).

## Deadline During Queue Lock Contention

Native `AddTimer` reads the clock at `0x40E348` and calculates the absolute deadline before entering the timer lock at `0x40E359`. The rebuild now samples the clock before acquiring its runtime lock, so waiting for the lock consumes part of the timer delay. It still takes the timer reference after confirming the runtime accepts the timer. The original takes that reference before sampling the clock. See the [enqueue instructions](../reverse/timer-heap-order.json).

The fixture holds a timer callback with the queue lock acquired and starts a second enqueue on a separate thread. It observes the clock read while enqueue is still blocked, then changes the fixture clock value to a future tick before unlocking. Both callbacks run in order using the second timer's original due deadline. Debug and Release Win32 pass. Original runtime contention timing remains open.

## Timer Wake and Shutdown

When a timer becomes the earliest, native `AddTimer` stores the deadline at `0x40E38D`, leaves the queue lock at `0x40E398` and calls `SetEvent` at `0x40E3A3`. Equal and later deadlines skip the signal. Native `RegisterWait` signals at `0x40E313` while still holding the queue lock. The retirement path closes the event at `0x40E673`. See the [enqueue](../reverse/function-40e330-disasm.json), [registration](../reverse/function-40e2c0-disasm.json) and [shutdown](../reverse/function-40e4d0-disasm.json) instructions.

The rebuild releases its queue lock before signaling an earlier deadline. It holds the separate event mutex across the signal so that shutdown cannot close or replace the handle. The fixture pauses the first enqueue just before `SetEvent`; an equal-deadline enqueue completes while the wake is held. The stop request waits for the event mutex. After the fixture releases the signal, one real `SetEvent` succeeds, the stop completes and the waiter closes that handle. Neither future timer fires. Debug and Release Win32 pass. The original's unguarded signal and close interleaving remains open for native runtime comparison.

## Runtime parity still open

- The rebuild serializes worker publication and the retirement count snapshot under the runtime lock. The native entry appends without that guard. Debug and Release Win32 verify Add Thread with a simulated CRT allocation failure. A native failure capture and the race at the retirement snapshot remain open.
- Stack Dump uses the ID captured at worker creation, including IDs retained in empty slots. The reusable Join runtime retires only live worker handles. The application retains the native slot count for suspension.
- The full-table return at `0x40E2DA` skips releasing the native timer lock. The rebuilt rejection releases its lock. Startup allocation failures and native runtime comparisons remain open.
- The rebuild snapshots the wait handles under its lock and skips timer registrations after shutdown starts. Original concurrency and the two reconstructed same-deadline sequences need differential traces.

## Object And Dispatch Diagnostics

`CIOObject::AddRef` at `0x40E199` calls `EBREAK` before resetting a zero-origin total to 100 and incrementing the subcount. A timer post failure at `0x40E3E2` calls `EBREAK` and releases the general reference. The base completion callback at `0x40E40D` calls `EBREAK` for a non-null overlapped pointer, then passes the transferred value to the timer handler and releases the timer reference. These three paths emit no separate ELOG row. See the [IDA flow](../reverse/iocp-object-diagnostic-flow.json).

When the native wait loop pops a due timer, it checks the object's vtable for 4-byte alignment and the address range `[0x400000, 0x600000)`. At `0x40E556`, a rejected entry logs `illegal object %p %p`, calls `EBREAK`, and skips dispatch. The rebuilt check uses the loaded executable's base and PE image size so a relocated image can still dispatch its own timers. Native rejection and corrupted-object lifetime remain unverified.

The [isolated Win32 fixture](../../tests/parity/verify-iocp-diagnostics.ps1) verifies normal due-timer dispatch without an assertion and the three object assertion paths. It checks timer ID delivery where expected, reference-release effects, and one zero-code x86 minidump per diagnostic process. All cases ran in Debug. The Release component compiled, and the host denied access to its executable before the runner could copy it.

## Wait Results

The [native wait loop](../reverse/function-40e4d0-disasm.json) calls `WaitForMultipleObjects` at `0x40E5E2` and checks the terminating flag before dispatch. The range check at `0x40E67D` accepts only results below the wait-table count. Timeouts, abandoned mutexes and `WAIT_FAILED` return to timer processing. A permanently invalid handle can cause repeated immediate waits until shutdown. The rebuild uses the same result filtering with its existing handle snapshot and shutdown state checks.

The Debug fixture verifies a signaled event callback, acquisition of an abandoned mutex followed by a recursive acquisition on the next wait, and timer dispatch after a failed wait caused by a null handle. The timer provides a bounded stop for the invalid-handle case. Original runtime verification remains open.

## Verification

Run the Win32 local test executable. It starts two IOCP workers, releases the general references on an immediate timer and a long timer, waits for the immediate timer to fire, rearm and release its last reference, then checks that shutdown frees the queued timer without firing it.

For a Login expiry trace, run the original and rebuild with the same disposable ODBC fixture and System bit 8 clear. Record timer registration, due dispatch, the callback ID and reference transitions from startup through at least two 60,000 ms ticks. Repeat with bit 8 set, and stop during a pending expiry and while a callback is in flight. Compare wait wakeups, releases and the point at which the DB closes.
