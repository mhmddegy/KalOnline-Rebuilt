# IOServer Accept Compatibility

Source evidence:

- server listen/start helper at `0x40c070`
- `CIOServer::OnWaitCallback` at `0x40c1a0`
- accept callback at `0x40c200`
- `CIOServer::Close` at `0x40c020`
- `CIOServer::Stop` at `0x40c1d0`
- `CIOObject::RegisterWait` at `0x40b090`
- `CIOSocket::Initialize` at `0x40c2b0`

## Recovered Behavior

- The listen socket is created with `socket(AF_INET, SOCK_STREAM, 0)`.
- Bind uses `INADDR_ANY` and the configured port.
- Listen backlog is `5`.
- Start failure logs original-style messages:
  - `socket error %d`
  - `bind error %d`
  - `listen error %d`
  - `RegisterWait error on port %d`
- The original creates an accept event, registers `FD_ACCEPT` with `WSAEventSelect`, and uses `CIOObject::RegisterWait` to route readiness into the IO completion callback path.
- `CIOServer::OnWaitCallback` resets the event and posts the server object to `CompletionPort`.
- The accept callback accepts one socket per readiness callback.
- `accept` failure ignores `WSAEWOULDBLOCK` (`10035`) and logs `accept error: %d` for other failures while the listen socket is still valid.
- A created socket is initialized immediately; if virtual `CreateSocket` returns null, the accepted socket is closed.
- `CSocket::OnCreate` then sends the accept-time `D2S_VERSION` response packet after logging and subnet handling; see `docs/behavior/DBSOCKET_ONCREATE_VERSION_COMPAT.md`.

## Rebuild Notes

The rebuild now uses `WSAEventSelect(FD_ACCEPT)`, registers the accept event through the shared `CIOObject` wait table, resets the event in `CIOServer::OnWaitCallback`, and posts the server object to the completion port before accepting. The timer priority queue, IO thread shutdown request, accepted-socket tracking, and server shutdown drain have also been recovered in later slices.

Remaining parity work is runtime golden tracing of accept/close races and exact wait-loop timing under shutdown.
