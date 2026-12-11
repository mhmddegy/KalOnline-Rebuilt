# Application Lifecycle Compatibility

Sources: `WinMain` `0x403050`, `WndProc` `0x4032E0`, `StartThread` `0x403700`, `StopThread` `0x4038F0`.

## Confirmed Behavior

- Windows GUI subsystem with standard message/accelerator loop.
- Log screen opens at 200×50; status screen at 80×20.
- Startup runs on `_beginthreadex` after window creation.
- A global named mutex prevents another Auth server instance.
- Readiness requires config, DB, IO threads, Billing, NM, login trackers, main listener and command listener in the recovered order.
- Shutdown is asynchronous from the GUI and drains pending main-server packets before closing IO threads and DB/config state.
- `WM_CLOSE` asks `Shutdown the server?` while exception handling is enabled.

## Exit And Shutdown Confirmation

File → Exit uses menu ID `0x0069` and posts `WM_CLOSE` at `0x4033F4`. The close handler at `0x4035EB` shows a Yes/No/Cancel message box when enabled. Yes posts Shutdown with `lParam = 1`. Cancel returns to the running server. No or a disabled close destroys the window immediately.

Shutdown exchanges the enable flag with zero at `0x403432`. When the previous value is zero, it returns before touching the view. An accepted request passes `lParam` to the stop thread at `0x403453`, then stops timer 1, selects Log and invalidates the window. Thread creation failure still consumes the one-shot gate and updates the view. The rebuild closes the launch handle only when creation returns a handle. With a nonzero `lParam`, the stop thread posts `WM_CLOSE` after it writes and flushes completion. The flag starts at one, and `StartThread` disables it before initialization and enables it after the readiness log flush. The [exception diagnostics](IO_EXCEPTION_COMPAT.md) share this flag. The brief interval before the startup thread first disables it remains unverified by the GUI fixtures. See the [IDA flow](../reverse/close-dialog-flow.json).

Immediate close returns from the message loop to CRT cleanup even while workers are active. The Debug Win32 fixture checks that the window is destroyed, the startup wait and worker are still active at message-loop return, and both buffered log streams are flushed by process exit. See the [CRT teardown evidence](../reverse/STARTUP_SHUTDOWN.md#immediate-close-and-crt-exit).

The Debug Win32 [Shutdown launch fixture](../../tests/parity/verify-log-flush.ps1) forces a failed launch and verifies that the window switches to Log, timer 1 stops, a repeat command leaves the new view alone, and the worker still serves a completion without shutdown rows. Successful requests flush start and completion rows in order. The fixture checks that a zero argument leaves the window open and a nonzero argument closes it.

Both executables default to Yes. Both exit after a graceful shutdown on Yes, exit without shutdown rows on No, and continue accepting commands on Cancel. After Cancel, a Shutdown without close intent followed by a repeated Shutdown with close intent leaves the window open and writes one start and completion pair. The packed original and current application use `Do you shutdown system?` with caption `AuthSvr`. The historical IDA fixture used `Shutdown the server?` and `Authsvr`. The fixture inspects native controls and dialog results through window messages. See the [Yes](../../tests/parity/close-dialog-yes-reference.json), [No](../../tests/parity/close-dialog-no-reference.json), and [Cancel](../../tests/parity/close-dialog-cancel-reference.json) captures.

## Clear Login

The active IDA `WndProc` takes the low word of the `WM_COMMAND` parameter at `0x403330`–`0x40333C` and compares it with `0x8004` at `0x403377`. The branch calls `CLogin::Stop` at `0x403590`, then writes `[ All Login Data is cleared ]` through `LOG_INFO` at `0x40359A`. The blue info row goes to the Log screen only. The handler preserves the current view and its refresh timer.

`CLogin::Stop` (`0x415E60`) acquires the cache write lock and deletes the local login entries. The next lookup reads SQL Server again. System flag `0x08` greys the menu and makes the cache operation return immediately. A directly delivered command still logs the info row in that mode. The packed reference also compares the low word at `0x4036F9` and executes its clear and log branch at `0x403913`.

The packed reference and rebuilt GUI fixture agreed on enabled and grey menu states, cache behavior after an external SQL password update, and the final SQL row. Both excluded the notice from the log files. Rebuilt GDI captures verified that Status stayed selected and that switching to Log showed one blue notice. The original screen pixels were outside the scope of these captures. See the [enabled capture](../../tests/parity/clear-login-reference.json) and [Netmarble capture](../../tests/parity/clear-login-netmarble-reference.json).

## Add Thread

Command `0x800D` calls `CIOSocket::AddIOThread` at `0x403543`. A nonzero returned ID increments the configured count at `0x40355A`. Either outcome stops timer 1, selects Log, and writes `Add thread count(%d) thread id(%x)` through `LOG_ERR`. See the [IDA instruction export](../reverse/iocp-add-thread.json).

The dispatch enters `AddIOThread` with ECX equal to 1. The prologue uses that value to seed the thread ID. The original CRT can return before writing the ID when its allocation fails. `AddIOThread` still stores the empty handle and saved ID, increments the slot count, and returns the saved ID. With a simulated CRT allocation failure, the rebuilt Debug fixture verified that the menu increments the configured count from 2 to 3, stops the Status timer, switches to Log, and writes `Add thread count(3) thread id(1)` to the red screen row and error file. Stack Dump reports the empty third slot as `Call Stack Information 2 (1):`.

The [packed reference and rebuilt GUI comparison](../../tests/parity/add-thread-reference.json) starts with one configured worker and sends commands with zero and nonzero high words. Both log counts 2 and 3 in the error file, with two distinct new live thread IDs, and give the same reply to a loopback command login. The rebuilt Log view shows both diagnostics in red after one status refresh interval. Original pixels remain open.

With the window kept open, both executables suspend the workers added before and during the shutdown drain. Both still accept Add Thread after completion. The new worker waits on the retained IOCP while the earlier workers remain suspended. See the [worker retirement capture](../../tests/parity/iocp-retirement-reference.json).

## Source Status And Remaining Parity Work

- The current GUI shell sets the statically recovered window styles, dimensions, placement and class attributes; the IDB resource payloads are linked. These have no screenshot or interaction golden yet.
- The startup thread holds the named mutex through GUI lifetime and invokes Winsock 2.2, configuration, [exception-mail setup](IO_EXCEPTION_COMPAT.md#exception-mail), ODBC, IOCP, Billing, Netmarble, the Login cache timer, the [Billing pending-login timer](../reverse/BILLING_EXPIRY_EVIDENCE.md), the game listener and the command listener in that order. The Debug and Release backend fixture verifies readiness, surviving listener traffic and shutdown with [either listener port occupied](../reverse/STARTUP_SHUTDOWN.md#occupied-listener-port).
- Duplicate instance and named-object failures share a screen-only diagnostic. Rebuilt Debug covers both branches, including mutex handle retention. See the [single-instance gate](../reverse/STARTUP_SHUTDOWN.md#single-instance-gate).
- The GUI launches the stop thread directly. The thread closes the command and game listeners, drains both kinds of accepted sockets through the shared registry, then stops Netmarble and Billing. After the one-second polling drain it signals IOCP termination, closes ODBC and configuration, and joins the startup thread. Peer callback overlap is covered in the [shutdown ledger](../reverse/STARTUP_SHUTDOWN.md#pending-netmarble-and-billing-work).
- A Billing or Netmarble startup failure leaves Winsock, ODBC, configuration and the IOCP workers in place. A successful Billing connection also survives initial Netmarble refusal. Exceptions remain disabled and the window stays open. See the [peer startup exit evidence](../reverse/STARTUP_SHUTDOWN.md#peer-startup-exits).
- Exception handlers, native startup and shutdown diagnostics, and remaining server/debug menu actions are open.
- Exact thread handles, close ownership and return values.
- Screenshot and interaction goldens.
