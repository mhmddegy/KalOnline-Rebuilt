# CIOObject / IOCP Compatibility Notes

## Evidence

- `CIOObject::RegisterWait(int)` at `0x40ad00`
- `CIOObject::~CIOObject` at `0x40af30`
- `CIOObject::AddRef(volatile long*)` at `0x40af50`
- `CIOObject::Release(volatile long*)` at `0x40af90`
- `CIOObject::RegisterWait(HANDLE)` at `0x40b090`
- Timer wait loop at `0x40b310`
- `CIOSocket::IOThread` at `0x40b460`
- `CIOObject::OnIOCallback` at `0x40b1e0`
- `CIOObject::OnFree` at `0x40c360`
- `CIOObject::OnTimer` at `0x40c3a0`
- `CIOSocket::CIOTimer` constructor at `0x40c3f0`
- `std::less<CIOSocket::CIOTimer>::operator()` at `0x40d4b0`
- `CIOSocket::CIOTimer::operator<` at `0x40d4d0`
- `CIOObject::PostObject` at `0x40c440`
- `CIOObject::CIOObject` at `0x40c4a0`
- `CIOObject::AddRef()` at `0x40c4e0`
- `CIOObject::Release()` at `0x40c420`

## Recovered Behavior

- Constructor initializes:
  - total refcount `m_nRef = 1`
  - timer refcount `m_nTimerRef = 0`
  - general refcount `m_nGeneralRef = 1`
- `AddRef()` delegates to `AddRef(&m_nGeneralRef)`.
- `Release()` delegates to `Release(&m_nGeneralRef)`.
- Ref-specific `AddRef` increments the total refcount first, then the supplied sub-ref.
- Ref-specific `Release` decrements the supplied sub-ref first, then the total refcount, and calls virtual `OnFree` when the total reaches zero cleanly.
- The original diagnostic branches poison counts to `100` after impossible ref states; the rebuild preserves that state mutation as a visible error marker.
- `PostObject(id)` posts `id` as the transferred-byte value and `this` as the completion key to the global IO completion port.
- `BindCompletionHandle(handle, object)` preserves the `CreateIoCompletionPort(handle, CompletionPort, object, 0)` binding used by socket initialization.
- Static `RegisterWait(threadCount)` creates the global completion port and starts IO worker threads.
- Instance `RegisterWait(handle)` appends a wait handle/object pair to a 64-entry table and signals the wait-changed event.
- `RegisterTimer(milliseconds, id)` pushes a `CIOTimer`-equivalent entry with `GetTickCount() + milliseconds`, records the current top timer time, and owns one timer ref until the queued entry is fired or drained.
- Timer queue ordering matches the original `CIOTimer::operator<`: `this.time - other.time > 0`, making the earliest due tick the top element in the STL priority queue.
- The IO worker blocks on `GetQueuedCompletionStatus` and dispatches virtual `OnIOCallback(success, transferred, overlapped)` on the completion key object.
- A shared wait worker dispatches all due timers before each wait, uses the next top timer as the `WaitForMultipleObjects` timeout, snapshots the registered wait table, and calls virtual `OnWaitCallback` when a registered handle is signaled.
- Base `OnIOCallback` forwards `transferred` to `OnTimer` and releases the timer ref.
- Base `OnFree` deletes the object.
- Base `OnTimer` is empty.
- The recovered `CIOTimerInstance` behavior keeps a one-day (`86400000` ms) timer entry queued, requeues itself from `OnTimer`, and routes completion trampoline posts as `transferred - 1` when `transferred != 0` or signals the wait-change event for zero.
- Shutdown wakes the wait thread, waits for it to exit, drains queued timers by releasing each timer ref, then joins IO worker threads and closes the global completion/wait handles.

## Current Rebuild Boundary

The rebuild now has a concrete `CIOObject` foundation with original refcount fields, completion-port posting, worker dispatch, wait registration limits, native-handle completion binding, timer priority queue dispatch, and shared wait-handle callback dispatch. Application startup now calls `CIOObject::RegisterWait(CDBConfig::s_nNumberOfThreads)` before the server listens and `ShutdownWait()` during stop. Current `CIOSocket` instances inherit from `CIOObject`, bind accepted sockets to the completion port during `Initialize`, and issue overlapped socket reads/writes. Remaining lifecycle parity work is concentrated in exact socket/timer caller coverage and golden runtime traces for thread shutdown timing.
