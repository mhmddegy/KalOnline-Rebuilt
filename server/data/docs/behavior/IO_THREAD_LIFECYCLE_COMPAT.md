# IO Thread Lifecycle Compatibility

## Evidence

- `CIOSocket::AddIOThread` at `0x40ae10`
- `CIOSocket::CloseIOThread` at `0x40aec0`
- `CIOSocket::FreeIOThread` at `0x40aef0`
- `CIOSocket::IOThread` at `0x40b460`
- shutdown worker `StopThread` at `0x406e30`
- GUI `WndProc` add-thread command path at `0x4069eb`

## Recovered Behavior

- `AddIOThread` returns `0` when the global completion port has not been created.
- On success, the original grows the global thread handle and thread-id arrays, starts a new `CIOSocket::IOThread` with the current thread index, stores the returned handle and thread id, increments the global thread count, and returns the thread id.
- The GUI add-thread command calls `CIOSocket::AddIOThread`; only a nonzero thread id increments `CDBConfig::s_nNumberOfThreads`.
- The GUI add-thread log text is `Add thread count(%d) thread id(%x)`.
- `CloseIOThread` uses `InterlockedExchange(&g_nTerminating, 1)` and returns `0` if termination was already requested; otherwise it signals the wait event and returns `1`.
- `FreeIOThread` frees the original global thread-handle and thread-id storage and resets both pointers.
- Original shutdown calls `CServer::Stop`, `CServer::Shutdown`, waits for outstanding connection count to drain, then calls `CIOSocket::CloseIOThread`.

## Rebuild Notes

The rebuild now exposes the original `CIOSocket::AddIOThread`, `CloseIOThread`, and `FreeIOThread` names. Internally, they delegate to the shared `CIOObject` completion-port worker storage, because this rebuild owns IOCP state in `CIOObject`. Dynamic GUI thread addition now returns and logs the real created thread id and only increments `CDBConfig::s_nNumberOfThreads` on success. Application shutdown now requests termination through `CIOSocket::CloseIOThread` before joining and closing worker handles through `CIOObject::ShutdownWait`; `CIOSocket::FreeIOThread` clears the rebuilt thread-id storage after handles are joined.

Remaining parity gates are exact original global array allocation/free behavior, runtime traces for the GUI add-thread command, and runtime traces for the recovered shutdown drain loop.
