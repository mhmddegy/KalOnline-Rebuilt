# Startup completion port and database connection

The startup worker calls `CIOSocket::CreateIOThread` at `0x4352D0` before `CDBSocket::Start` at `0x4352D8`. At `0x42373D` it disables dynamic process priority boosts. At `0x42376E` it creates an unassociated completion port with default concurrency. At `0x42382D` it spawns the configured count with `_beginthreadex`.

The worker sets its ideal processor value to `0x20` at `0x423ECF`. It dequeues indefinitely at `0x423EEF`, increments the active callback count, and uses the completion key as the callback object at `0x423F11`. Its callback receives the dequeue result, byte count, and overlapped pointer. `CIOObject::PostObject` at `0x4015AE` posts the object pointer as key, an integer ID as the byte count, and a null overlapped pointer. Socket association passes the object pointer as key at `0x424C9D`.

The original registers a timer event and a 24-hour timer entry during completion-port startup. During a running shutdown it posts a special timer completion and suspends each worker in turn. The rebuilt port uses reserved null-key completions to join and release its workers on close. Timer registration, normal shutdown scheduling, and the historical suspended thread state remain open.

`CDBSocket::Start` at `0x40CB00` creates an IPv4 stream socket and binds a wildcard ephemeral local address. It calls `inet_addr` and falls back to the first address from `gethostbyname` when needed. It converts the configured port to a network-order word at `0x40CBAA`. An unresolvable name closes the socket without a startup log. A refused connect reaches `LOG_ERR` at `0x40CBC8` and then closes the socket.

The supplied original reached this refusal path with two workers, a one-entry language file, and a loopback port reserved by a bound socket with no listener. It logged `Can't connect to DB Server`, left the admin window open, and exited with code 0 after WM_CLOSE. Debug and Release matched those observations.

The rebuild uses a Winsock connect event so a closing window can interrupt a pending connect and still release resources in order. A successful connection enters [database negotiation](DB_NEGOTIATION.md). The startup read requires at least one I/O worker.

## Add worker and flush commands

The main window dispatches command 32781 to `CIOSocket::AddIOThread` at `0x434B65`. `0x42384B` returns zero before a completion port exists. An open port creates another instance of the same worker at `0x4238C0`. The window increases its configured thread counter when the returned thread ID is nonzero. It writes `Add thread count(%d) thread id(%x)` through the error log at `0x434BA3`.

Command 32780 flushes the opened log files at `0x434B49` and then adds `Log Flushed` to the screen-only info route. The supplied original and both rebuilt configurations accepted both commands with two initial workers and a pending read. The flushed error log named a live third worker by its hexadecimal thread ID before the window closed.
