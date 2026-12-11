# Client listener startup

After the object file sequence, `StartThread` calls the calendar at `0x435308` and the client server at `0x43530D`. `CServer::Start` records a start time, initializes its connection list, and passes the configured port to `CIOServer::Start` at `0x47E615`.

The listener at `0x424A40` creates an IPv4 stream socket, binds the configured port to the wildcard address, and calls `listen` with backlog 5. The socket, bind, and listen branches log their respective Winsock errors. On success, `0x424B19` selects the FD_ACCEPT event. The original registers the event with the runtime wait loop. At `0x424B92` its wait callback posts a completion that eventually performs the application-level accept.

Later in the same startup sequence, `CCastle::Start` at `0x419A60` creates a manual-reset startup event. At `0x419A7B` and `0x419A7D`, it submits DB opcode 57 with an empty payload. `0x419A8D` waits for the reply. The original does not reach the main I/O wait loop until farther down the startup path.

The original and both rebuilt configurations loaded eleven empty synthetic object files, negotiated the loopback DB and Auth versions, and emitted `03 00 39` to the DB peer. A client could complete the TCP connection to the configured listener while this reply was pending. It received no data during the fixture's 200 ms observation window. In a second fixture, an exclusive wildcard socket held the requested port. The three processes logged `bind error 10048` and still sent the DB request. Both cases closed normally after WM_CLOSE.

The rebuild implements socket startup and waits for empty DB replies using cancellable IOCP reads. Empty state can transition to the accept loop. See [running lifecycle](RUNNING_LIFECYCLE.md).

The original routes DB opcode 17 through `0x40D56E` and opcode 18 through `0x40D5A2`. Both extract a count byte and delegate to the corresponding state loader. `CCastle::Load` takes the write lock, signals the startup event on a zero count at `0x419B4C`, and releases the lock. The War request at `0x41C45B` uses opcode 58. It follows the released Castle wait and creates a separate wait for the War reply.

The supplied original and both rebuilds received the synthetic Castle response `04 00 11 00` and advanced to `03 00 3A`. That fixture held the War response and closed the window while the server waited. The later populated fixtures verify the supported rows in [Castle startup](CASTLE_STARTUP.md) and [War startup](WAR_STARTUP.md).

The confirmed Clean Repack executable matches the active IDB in the FD_ACCEPT event registration at `0x424B06–0x424B4E`, wait-array registration at `0x423AC0–0x423B37`, accept callback at `0x424B70–0x424B9E`, listener launch at `0x43530D–0x43532A`, and readiness dispatch sequence at `0x4354CB–0x4354E9`.

The pre-readiness fixture sends a complete ordinary greeting on a connected socket while Castle is still pending. The isolated original keeps that socket open and silent for 250 milliseconds during each of the Castle and War waits. After the War terminator it returns a valid 27-byte greeting on the same socket, including initial challenge draws. The fixture then verifies ordered Auth and DB shutdown. The rebuilt executable comparison is pending. [Parity procedure](../../tests/parity/README.md#client-startup-gate)
