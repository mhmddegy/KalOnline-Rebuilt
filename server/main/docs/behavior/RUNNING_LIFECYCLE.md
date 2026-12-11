# Empty-state readiness and shutdown

DB reply opcode 18 reaches `CDBSocket::Process` at `0x40D5A2`. A zero row count reaches `CWar::Load` at `0x41C490`, which signals the startup event at `0x41C4AC`. For the edition's optional security startup flags, see `StartThread` at `0x435337` and `0x435385`.

With those flags unset, a configured nonzero seed emits a normal log before the ready line at `0x435441`. The ready line at `0x4354CB` uses the configured port and the executable's PE timestamp advanced nine hours. Startup flushes the logs at `0x4354D6` and enters the wait loop at `0x4354E2`.

`CIOObject::RegisterWait` at `0x423AC0` uses a table of 64 entries, including the timer wake event. `CIOObject::AddTimer` at `0x423B40` owns a reference per scheduled callback and wakes the loop for an earlier deadline. The loop at `0x423D10` processes elapsed timers before waiting on the registered handles. Shutdown drains timer references before retiring I/O workers.

The client listener resets its FD_ACCEPT event and posts an IOCP job at `0x424B92`. At `0x424BFD` that job accepts one client. It associates the client with the completion port and starts receiving. `CSocket::OnCreate` at `0x494450` records the remote endpoint and adds the connection to the server. Receive EOF at `0x424400` closes the connection with zero linger through `CIOSocket::Close`.

The window's command 32777 starts shutdown at `0x434A42`. At `0x435533`, the shutdown thread closes the listener and resets client connections through `CServer::Stop`. It waits for the connection list to clear and sleeps 1,000 ms at `0x435550`. It sends the Auth close frame `03 00 04` at `0x401349` and waits for that peer to close. It then sends the DB close frame `03 00 20` at `0x40CC70` and waits for DB close. The shutdown thread stops I/O dispatch and emits the completion log. A nonzero command parameter closes the admin window.

The supplied original and both Win32 rebuilds completed this sequence using eleven empty object configs and synthetic DB and Auth peers. The fixture verified the PE-derived timestamp, seed log, client reset after a send-half close, idle client reset during shutdown, the shutdown delay, and the two close frames. It held the Auth connection open after the Auth close frame to check that no DB close arrived early.

The rebuild uses a monotonic timer heap, releases pending callback references at wait-loop exit, and joins workers after socket completions drain. Unit tests exercise registration, wakeup for an earlier timer, and cancellation ownership. The [running peer traces](RUNNING_PEERS.md) cover DB loss and Auth retries. Other application timer callbacks and equal-deadline ordering remain open. Client traces cover the [initial greeting](CLIENT_GREETING.md) and [admission limit](CLIENT_CAPACITY.md). Later client dispatch, general peer dispatch, and the optional security startup paths remain open.

## Rebuilt peers and disposable SQL

The interoperability fixture also runs the same empty-state lifecycle with both sibling peers active. Loopback relays forward the version exchange, Auth registration, Castle and War round trips, and the two close requests. The fixture waits for the rebuilt peers to close their connections before propagating closure to Main. The original, Debug, and Release all reach readiness, reset accepted clients, shut down with code 0, and emit the same six state and close frames.

The fixture uses Release `DBSvrT.exe` with SHA-256 `7E865BA12AA494D276A8181E5017F8F38C153F35DC9F86DA70354F3B597ACD50` and the game listener inside Release `AuthSvrT.ConfigTests.exe` with SHA-256 `9D4297916D3ED2F886C55A8799DFBD8F4E2E0AF4ED4FC128AE29E9C79775E3B2`. DataSvrT reads the fixture's item ID `0x1234` and its empty `GuildCastle` and `GuildWar` tables. Both guild tables stay empty and the mail check confirms only the expected type-1 row remains. The fixture removes its DSN and catalog after the run.
