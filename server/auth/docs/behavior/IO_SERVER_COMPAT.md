# CIOServer Listener and Subnet Admission

| Auth IDA anchor | Recovered behavior |
| --- | --- |
| `0x40F190`, `0x40F280` | The 24-byte object holds the listener at offset `0x10` and its event at `0x14`. Bind IPv4 any, listen with backlog 5, select `FD_ACCEPT`, and register the event in the shared wait table. Application startup owns Winsock initialization. |
| `0x40F3B0`, `0x40F410` | Reset the event and post a completion. Each completion attempts one accept. A null factory result closes the accepted handle. A successful factory result is initialized and its factory reference is released. |
| `0x40F3E0`, `0x40F230`, `0x40F1D0` | Stop invalidates and closes the listener socket. The accept event remains registered until the IO runtime finishes. Destruction closes that event after the wait loop and worker lifetime have ended. |
| `0x4064D0`, `0x413D80`, `0x4065B0`, `0x4164C0` | The concrete factories pass the peer IPv4 address to their socket constructors. The subnet checks happen in the concrete socket callbacks after registration and posting the initial receive. The command listener uses `CmdSubNet` and the game listener uses `SubNet`. An empty list permits all addresses. Otherwise the address masked in network order must equal a configured network. The game callback attempts its startup write even after a subnet rejection closes the socket. |

The rebuilt generic listener preserves the factory handoff and borrowed wait registration. Both concrete listeners live through the IOCP wait loop and worker join. The rebuild rejects repeated Start while the listener handle is open or its event remains registered. A shared lock serializes accept and initialization against listener stop so the shutdown scan cannot miss a socket accepted just before stop.

[Startup at `0x40F280`](../reverse/function-40f280-disasm.json) uses `LOG_ERR` for `socket error %d`, `bind error %d`, `listen error %d`, and `RegisterWait error on port %d`. The last form takes the requested port. The bind, listen and registration failure branches close the listener. [Accept at `0x40F410`](../reverse/function-40f410-disasm.json) logs `accept error: %d` unless Winsock reports `WSAEWOULDBLOCK` or the stored listener is invalid.

`CServer::Start` at `0x413D60` and `CCmdServer::Start` at `0x4064B0` use the configured game and command ports. The startup thread calls them in that order after the login trackers. Shutdown at `0x403900` stops command then game, then closes accepted sockets in the shared registry. The rebuild constructs the shared list sentinel before either listener can accept. The original initializes it in `CServer::Start` after calling the generic start.

The Win32 tests cover the generic accept handoff and concrete listeners. They use opposite game and command subnet lists, verify the game startup and unknown-command reply on allowed sockets, check the rejected sockets close, and verify listener stop plus accepted-socket shutdown. The [diagnostics fixture](../../tests/parity/verify-lock-diagnostics.ps1) checks startup before Winsock initialization, an occupied port and a missing wait table. It verifies that an accept on a closed test handle logs, that empty and stopped callbacks stay silent, and that a null factory result closes its accepted handle. Original runtime comparisons remain open.

## Synchronous Listen Failure

After a successful bind, native `Start` calls `listen` with backlog 5 at `0x40F31D`. On failure it logs `listen error %d` with `WSAGetLastError` at `0x40F333` and jumps to listener cleanup before creating the accept event at `0x40F33D`. See the [startup instructions](../reverse/function-40f280-disasm.json).

In Debug and Release Win32 the diagnostics fixture hands an invalid handle to the real Winsock `listen` call while preserving the bound candidate for `Start` to close. It checks the actual `listen error 10038` row, invalidated listener, closure of the bound candidate, and zero event creation or selection calls. The same listener can start again. The wait-table capacity check confirms the failed attempt used no slot. A matching original runtime comparison remains open. See the [diagnostics fixture](../../tests/parity/verify-lock-diagnostics.ps1).

## Listener event setup failures

`CIOServer::Start` stores the `WSACreateEvent` result at `0x40F346`, calls `WSAEventSelect` with `FD_ACCEPT` at `0x40F359` and passes the stored handle to `RegisterWait` at `0x40F369`. The registration result alone determines whether startup succeeds. A free slot stores the supplied handle, including null. A rejected registration logs `RegisterWait error on port %d` at `0x40F37B`, then `CIOServer::Close` closes the listener and any valid event. See the [IDA instructions](../reverse/listener-wait-setup.json) and [Winsock event selection](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-wsaeventselect).

The rebuilt Debug and Release Win32 fixtures simulate event creation failure and force the real `WSAEventSelect` call to fail with a valid event retained by the listener. Both starts consume a wait slot and accept a loopback TCP connection at the socket level. The retained event stays unsignaled. Once the wait table is filled, another failed selection reaches registration, produces the error row and closes the socket and event. The rebuilt full-table branch releases the wait-table lock. The native branch at `0x40E2DA` skips that release, and its runtime effect remains open.

## Live FD_ACCEPT backlog

The native wait loop at `0x40E5E2` waits on the registered handles and dispatches the signaled object's wait callback at `0x40E6AA`. `CIOServer` resets its event at `0x40F3BE` and posts one completion at `0x40F3D2`. The completion invokes `accept` once at `0x40F437`. Winsock reenables `FD_ACCEPT` on `accept` and signals again if a connection is still queued. See the [IDA instructions](../reverse/listener-accept-shutdown.json) and [Winsock event selection](https://learn.microsoft.com/en-us/windows/win32/api/winsock2/nf-winsock2-wsaeventselect).

The Debug and Release Win32 `-VerifyListenerBacklog` fixture connects three clients per listener before starting the wait thread. The real wait thread posts all listener completions. Each game client receives the exact eight-byte greeting and each command client receives its expected reply. The fixture verifies three registered socket IDs per listener, then confirms that shutdown removes all six and closes their connections. A matching original runtime is still needed for a differential trace. See [the fixture](../../tests/parity/verify-log-flush.ps1).

### Mixed subnet backlog

The native game and command callbacks enroll each socket and post its first receive before subnet validation. A rejection logs the restriction, closes the socket and removes its registry entry. The game callback still attempts the greeting after close at `0x4165C9`. See the [subnet and registry instructions](../reverse/listener-accept-shutdown.json) and [normal log formats](CLOG_COMPAT.md).

The Debug and Release Win32 `-VerifyListenerSubnetBacklog` fixture puts one rejected client ahead of two permitted clients on each listener, using different exact loopback subnet rules for `SubNet` and `CmdSubNet`. It verifies the connection, restriction and close rows in order for each rejected client, then observes the game greetings and command replies for the permitted clients. Both rejected IDs are absent from the registry while the four permitted IDs remain. See [the fixture](../../tests/parity/verify-log-flush.ps1).
