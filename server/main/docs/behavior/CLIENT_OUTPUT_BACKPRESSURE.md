# Client output backpressure

The original socket adds the full write buffer size to its pending output at `0x4247B3` and subtracts that size when the buffer completes at `0x424653`. The read callback at `0x4944F0` checks the pending total before interpreting client frames. The comparison at `0x494503` permits 65,535 bytes. Above that total the socket logs its address, byte count and connection ID at `0x49452B`, then closes at `0x494536`.

The hash-verified Clean Repack executable matches the active IDB at `0x4944F0–0x49454B`, `0x424760–0x424943`, and `0x4245E0–0x424759`. The comparison covers the read guard, write enqueue and completion ranges.

The rebuilt listener counts both queued and active client buffers under its existing lock. It charges a full frame on enqueue and releases the charge only after the last byte of that frame completes. The receive callback retires the connection before consuming data if the total exceeds the threshold. Retirement follows the normal client logout, character save, and socket cleanup path.

## Rebuilt verification

Both Win32 suites passed three consecutive runs of the bounded loopback fixture. The fixture stopped reading while the rebuilt server queued ordinary operator notices, then sent a normal client request. Admission stayed active until that read. The test verified one Auth logout, one exact DB save, release of the world placement and admission, and successful login on the next connection. Both Win32 sibling configurations also passed the combined login, Auth failover and kick, saved destinations, and mailbox regression. Matching-original runtime comparison remains open. [Fixture procedure](../../tests/unit/README.md)
