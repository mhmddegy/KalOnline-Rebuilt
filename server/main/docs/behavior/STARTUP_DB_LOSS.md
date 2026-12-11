# DB disconnect before readiness

`CCastle::Start` at `0x419A60` and `CWar::Start` at `0x41C440` send their DB initialization requests and wait indefinitely for the corresponding state event. The ordinary response handlers signal that event at `0x419B4C` and `0x41C4AC`.

After version negotiation, `CDBSocket::OnClose` at `0x40CCA0` clears the started flag, logs `Connection closed from DB Server`, and posts command 32777 with parameter zero. The window gates that command on the return value of `CIOException::Disable` at `0x434A19`. A zero return skips shutdown. Startup enables that gate at `0x4354DB` after flushing the ready log and before entering the wait loop.

The supplied original passed two loopback traces. The fixture closed DB while opcode 57 was pending, and in a separate launch after opcode 58 was emitted. In both, Auth remained connected and sent no close frame during the observation interval. The client listener still accepted TCP connections, the admin window stayed open, and a log flush exposed the DB close diagnostic. There was no readiness or automatic shutdown log. WM_CLOSE then exited with code 0.

Debug and Release matched both traces. All six Auth reads timed out after 1,250 to 1,262 ms, recorded in `auth-quiet-ms.txt`. The rebuild observes disconnects immediately after DB version acceptance. The startup thread still owns state packet consumption until readiness. A lost connection releases the rebuild's state reader, so the startup thread returns while Auth, the TCP listener, and the admin window remain open. The original DB close path leaves the state event unsignaled.

## Version exchange during the waits

Castle creates and waits on its state event at `0x419A71` and `0x419A8D`. War does the same at `0x41C451` and `0x41C46D`. The version dispatch at `0x40CED6` signals the DB-version event instead.

In the matching original, a second valid version frame during Castle and another during War each logged the new item ID and wrote opcode 56 with System bit zero enabled. Castle and War still needed their terminators. Unsupported version 7 at each wait logged the version and DB-close diagnostics and reset DB. Auth remained quiet, the listener and window stayed available, and WM_CLOSE exited normally without a ready or shutdown log. Run `Compare-Bootstrap.ps1 -CasePattern 'startup-db-version-repeat-*'` for these traces.

The rebuild now dispatches version frames while waiting for either state terminator. It resets a rejected connection while retaining the disconnect observer. Both Win32 unit suites passed accepted repeats at Castle and War, as well as rejection resets and stop notifications at both gates. The application compilation passed. Whole-process comparison remains open.
