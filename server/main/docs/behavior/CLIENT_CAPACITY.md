# Client admission limit

`CSocket::OnCreate` at `0x494450` logs the endpoint, registers the client through `CServer::Add`, and posts the initial receive. The capacity branch at `0x4944B8` compares the live connection count with `MaxUser`. It writes opcode 45 with reason byte 6 at `0x4944C7` before calling `CIOSocket::GracefulClose` at `0x4944DC`. Under row zero this frame is `04 00 D9 DC`. The graceful close routine at `0x4242E0` detaches the socket, calls the close callback, and closes the native handle. The callback calls `CServer::Remove` at `0x49470D`.

A loopback capture with `MaxUser = 1` held the first admitted connection open through its 27-byte greeting. The matching original reset eight successive overflow clients. Their observed data ranged from an empty response to a prefix of the four-byte capacity frame. An exploratory capture also received the full frame followed by a reset. After the first client disconnected, a replacement received a 27-byte greeting. The comparison accepts any observed prefix and requires a reset.

Both rebuilds matched admission, the overflow reset and permissible wire prefix, and reuse of the released slot. The rebuild posts the initial read, attempts a row-zero close write, and closes the native handle while retaining the overlapped operation buffers. The exact delivered byte counts varied by build and run. In one focused comparison, Debug delivered the complete frame eight times and Release delivered it seven times.

The static code includes a source-address exception. Its external behavior remains unverified. The observed contract applies to ordinary loopback connections.
