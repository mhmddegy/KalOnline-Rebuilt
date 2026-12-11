# Running peer disconnects

`CIOSocket::OnIOCallback` at `0x424340` calls the socket close path on a failed receive. `ReadCallback` at `0x4243F0` also closes on a zero-byte receive. Both outgoing server connections remain associated with the completion port after their startup exchanges.

`CDBSocket::OnClose` at `0x40CCA0` clears the started flag at `0x40CCB0`, logs `Connection closed from DB Server` at `0x40CCBF`, and posts command 32777 with parameter zero at `0x40CCEE`. When the stop thread reaches `CDBSocket::Stop` at `0x40CC40`, the clear flag suppresses the ordinary DB close frame and wait. The stop command leaves the window open.

`CAuthSocket::OnClose` at `0x401490` logs `Connection closed from Auth Server` and schedules 10,000 ms at `0x4014C0` when startup succeeded and Auth is active. `CAuthSocket::OnTimer` at `0x401460` attempts another connection and schedules another 10,000 ms delay if the attempt fails. `Start` at `0x401190` skips the initial version wait when its started flag is already set. `Initialize` at `0x401380` resets the receive and send state. The version packet still passes through `CAuthSocket::Process` at `0x4015C0`, which validates it, sends registration, and invokes relogin for active sessions.

The supplied original was observed in both cases with synthetic loopback peers and empty object tables. Closing DB reset an idle client, produced the Auth close request, and completed server shutdown while retaining the window. Closing Auth led to a new TCP connection at approximately 10 seconds. A version-1 nine-byte greeting on the new connection produced the same registration bytes. Client acceptance and ordinary ordered peer shutdown then succeeded.

Both Win32 builds matched the two cases. Following a DB disconnect, Auth received `03 00 04` and the server completed its stop before the fixture closed the admin window. With one I/O worker the measured Auth retry took 10,011 ms for the original, 10,009 ms for Debug, and 10,005 ms for Release. All three produced the same registration on both connections, accepted a client after reconnect, and shut down with code 0.

The refusal trace closes the Auth listener before dropping the peer. At `0x401470` the timer handler checks the stop flag and attempts to connect. Failure follows the rearm at `0x401483`. The original, Debug, and Release logged the refusal at 12,142 ms, 12,129 ms, and 12,167 ms from peer loss, respectively. After the fixture reopened the listener, re-registration arrived 9,927 ms, 9,950 ms, and 9,877 ms after that log was observed. The wire greeting and registration matched the successful first-retry case.

At `0x401323` the stop path sets the Auth stop flag. It skips the close write and peer wait when the socket guard at `0x401340` finds no live socket. The cancellation trace waits for the loss log, stops with the retry pending, and verifies `03 00 20` on DB after the shutdown delay. All three completed shutdown and retained the admin window through at least 11,500 ms of Auth retry observation. The listener saw no new Auth connection. Closing the retained window exited with code 0.

The sibling fixture drops both halves of the Auth relay and leaves the rebuilt DataSvrT connection active. The rebuilt AuthSvrT listener retires the first connection and accepts the proxy again when Main retries. The original, Debug, and Release reconnected at 10,003 ms, 10,002 ms, and 10,015 ms. Both exchanges used the same nine-byte greeting and registration `06 00 08 01 00 12`. The subsequent Auth and DB close frames were `03 00 04` and `03 00 20`. The disposable Castle and War rows stayed unchanged, and the expected Mail cleanup passed.

The rebuild retains the associated peer read across startup and running operation. Auth retry uses the wait timer to post a connection attempt and processes the new greeting on a later receive completion. Each original Auth retry fixture used one worker. Both Win32 component harnesses verify active-account replay with a synthetic peer and with the rebuilt one-worker Auth game listener. Full application and matching-original active-session failover remain open. [DB loss before readiness](STARTUP_DB_LOSS.md) · [Active-account replay](AUTH_RELOGIN.md)

## Unassigned peer opcodes

The DB switch at `0x40CDC8` takes its default for opcodes 5 through 7 and above 30. The Auth switch at `0x4015F8` takes its default above 15. The handlers at `0x40DBD6` and `0x401D8C` log the decimal opcode at error level and return to the existing connection.

The matching original fixture sent complete frames using those unassigned opcodes before the version handshakes, during the Castle wait, and after readiness. The diagnostic sequence was DB 5, DB 31, Auth 16, DB 6, DB 7, and Auth 17. The original still registered with Auth, reached readiness, and sent the ordinary close frames. The rebuild applies the same diagnostic in its version reads, state reads, and running peer observers. Debug and Release sources compiled. Rebuilt wire and log comparison remains pending.

Run `Compare-Bootstrap.ps1` with `-CasePattern peer-unassigned-opcodes` to reproduce the fixture.

## Peer timestamps

The active IDB has one direct reference to each peer timestamp slot. The DB greeting passes its slot to packet decoding at `0x40CDE0`, and the Auth greeting does the same at `0x401603`. Neither slot has a direct read reference in the IDB.

The confirmed original reached readiness and completed ordinary shutdown when the fixture supplied different DB and Auth timestamps. Registration bytes and startup logs still matched the baseline, including the ready timestamp derived from Main's own PE. The rebuild accepts these fields in their established frame positions and has no runtime consumer for them. Run `Compare-Bootstrap.ps1 -CasePattern startup-peer-timestamps` to reproduce the test. Rebuilt comparison remains open.
