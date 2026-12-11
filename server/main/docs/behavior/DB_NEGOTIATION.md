# DataSvrT startup negotiation

`CDBSocket::Start` at `0x40CB00` associates the connected socket with the IOCP, starts receiving, and waits for a manual-reset startup event. Association passes the socket object as the completion key at `0x424C9D`. The original sets both socket buffer options to zero before calling OnCreate. OnCreate submits the first read at `0x4243DC`.

`CDBSocket::OnRead` at `0x40CD00` reads the little-endian 16-bit total length at `0x40CD30`, retains incomplete input and posts a separate callback for each complete frame. The opcode is byte 2. The version handler is dispatch case 1 at `0x40CDCF`. Its 21-byte frame has the following fields.

| Offset | Type | Field |
| --- | --- | --- |
| 0 | u16 LE | Total frame size |
| 2 | u8 | Opcode 1 |
| 3 | u8 | DB protocol version |
| 4 | u32 LE | DB PE timestamp |
| 8 | u32 LE | Item ID state |
| 12 | u32 LE | System flags |
| 16 | u32 LE | Event flags |
| 20 | u8 | Country |

The version must be 6. Next, the country must match Main config, the item ID must be nonzero, and both flag words must match. Each failure logs its specific diagnostic and closes the socket. The close callback signals the startup event if the peer has yet to start. `CIOSocket::Close` sets `SO_LINGER` to enabled and zero timeout at `0x4242C2` before closing.

On acceptance, instructions at `0x40CEC6` and `0x40CED6` mark started and signal the startup event. The packet callback logs the successful version and item ID. If System mask bit 0 is set, it sends the empty opcode 56 request at `0x40CF06`. The startup worker next calls `CAuthSocket::Start` at `0x4352E8`.

Loopback traces of the supplied original, Debug, and Release matched all four rejection diagnostics and TCP resets, with the length header split after its first byte. A matching frame with System bit 0 set produced `03 00 38` and advanced to the Auth connection attempt. The test used a reserved unlistened loopback Auth port and captured the refusal log. All three processes also exited 0 after WM_CLOSE while waiting for an idle DB peer.

The rebuild collects each startup frame over IOCP reads, uses the startup thread to validate it, and cancels and drains a pending read on window close. The original dispatches retained buffers as separate completion jobs and signals startup before writing the callback's log and optional request. DB loss traces cover the [Castle and War waits](STARTUP_DB_LOSS.md) and [the ready state](RUNNING_PEERS.md). Cross-thread ordering, the general packet job queue, DB runtime dispatch and persistence remain open.

The sibling Release `DBSvrT.exe` with SHA-256 `7E865BA12AA494D276A8181E5017F8F38C153F35DC9F86DA70354F3B597ACD50` negotiated version 6 with the original and both MainSvrT rebuilds. It selected item ID `0x1234` from the disposable catalog and cleaned up its expired type-0 Mail row while preserving the type-1 row. All three Main processes logged the accepted version and subsequent Auth refusal and then closed normally. DataSvrT reported its own shutdown complete. The test deleted its uniquely named DSN and catalog.

## Version exchange after readiness

The version case at `0x40CDCF` has no first-greeting check. The accepted path at `0x40CEC6` sets the started flag and invokes the diagnostic at `0x40CEED`. The bit-zero test at `0x40CEFA` controls opcode 56. An unsupported version logs at `0x40CE0F` and closes the DB socket at `0x40CE1C`. The running close callback at `0x40CCA0` then posts the stop command.

The matching original accepted a second greeting on the same connection with item ID `0x1234`. It logged the new ID and sent `03 00 38` when System bit zero was set. With the bit clear, DB received only its later close request. Auth remained registered in both cases. The separate version-7 case produced the version and DB-close diagnostics, reset the DB and idle client connections, sent the Auth close frame, and completed shutdown with the window retained.

Run `Compare-Bootstrap.ps1 -CasePattern 'running-db-version-repeat-*'` for the original or differential trace. The fixtures use complete version frames over loopback.

The rebuild shares version validation and reply generation between startup and running dispatch. The Win32 Debug and Release unit suites exercised the real DB handler over loopback. Both saw the repeated bulletin request, the reset after version rejection, and the posted stop command. Whole-process comparison remains open. [Version repeats during Castle and War](STARTUP_DB_LOSS.md#version-exchange-during-the-waits)
