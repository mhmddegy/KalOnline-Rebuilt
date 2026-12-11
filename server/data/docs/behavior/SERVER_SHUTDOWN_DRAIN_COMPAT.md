# Server Shutdown Drain Compatibility

## Evidence

- `StopThread` at `0x406e30`
- `CServer::Start` at `0x410560`
- `CServer::Add` at `0x410600`
- `CServer::Size` at `0x410680`
- `CServer::Stop` at `0x410690`
- `CServer::Shutdown` at `0x4106a0`
- `CServer::PendingWrite` at `0x410700`
- `CSocket::OnCreate` at `0x410ad0`

## Recovered Behavior

- Startup initializes the server socket/list state before accepting clients.
- `CSocket::OnCreate` calls `CServer::Add(this)` before invoking the base socket read startup and connection logs.
- `CServer::Add` inserts the socket into the server list and increments the active socket count.
- `CServer::Size` returns that active socket count.
- `CServer::Stop` stops the listening `CIOServer`.
- `CServer::Shutdown` repeatedly takes the first socket from the server list, `AddRef`s it, closes it via the same `CIOSocket::WriteCallback()` close helper used by socket errors, and releases it, until the list is empty.
- `StopThread` logs `Shutdown started`, calls `CServer::Stop`, calls `CServer::Shutdown`, sleeps `1000` ms while the outstanding count is nonzero, then calls `CIOSocket::CloseIOThread`.
- `StopThread` logs `Shutdown completed` after database/config shutdown.
- `WndProc` command `0x8009` starts `StopThread` asynchronously with `_beginthreadex`; when the command originated from confirmed shutdown through `WM_CLOSE`, `lParam` is nonzero and `StopThread` posts `WM_CLOSE` after shutdown completes.
- `CServer::PendingWrite` walks the server socket list and totals pending output state for the status screen.

## Rebuild Notes

The rebuild now tracks accepted sockets through `CIOServer` ownership before `CIOSocket::Initialize`, matching the original add-before-`OnCreate` ordering. Shutdown command `0x8009` now runs `Application::Stop()` on an async GUI worker, waits for startup completion, and posts `WM_CLOSE` only for the nonzero close flag path. The server stop itself stops accepting, closes every owned client socket through the normal close helper, waits once per second for the active socket count to drain, then closes IO threads. `CIOServer::PendingWrite` now walks owned sockets and sums each socket's queued write byte count for the status surface.

Remaining parity gates are the exact intrusive `CLink` layout, original `CIOException::Disable()` gating, original handle-close timing, and runtime traces for close/drain races.
