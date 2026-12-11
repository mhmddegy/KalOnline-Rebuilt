# Pending Packet Counter Compatibility

## Evidence

- `CSocket::OnRead` at `0x410cf0`
- `CSyncPacket::OnIOCallback` at `0x4108d0`
- `CStatus::Update` at `0x41c3c0`
- global counter storage in `stru_4441A4 + 5`

## Recovered Behavior

- `CSocket::OnRead` scans complete packet frames from the receive buffer.
- For every complete packet selected for dispatch, the original increments the global pending-packet counter with `InterlockedIncrement`.
- Low opcodes are queued through `CSyncPacket`; async command packets are posted through a packet object.
- `CSyncPacket::OnIOCallback` calls `CSocket::Process`, releases the socket/buffer refs, then decrements the global pending-packet counter with `InterlockedDecrement`.
- The async command packet callback at `0x410880` calls `CSocket::Process`, releases the socket/buffer refs, frees the command packet, then decrements the same pending-packet counter.
- `CStatus::Update` renders the counter with `Pending Packet : %d`.

## Rebuild Notes

The rebuild now queues complete packets from `CSocket::OnRead` through recovered `CSyncPacket` and `CCmdPacket` IO objects. Low opcodes `< 0x1f` route to one of 256 sync queues by raw packet byte 3. Command opcodes `0x1f..0x50` allocate a command packet object, keep the read buffer and socket alive with refs, and post the packet pointer through the IO completion queue. Both callback paths decrement the visible pending-packet count when the queued packet is processed. `CIOSocket::Read` now rotates to a fresh read buffer when queued packet refs keep the old buffer alive, matching the original ref-counted tail-copy behavior.

Remaining parity gates are fatal-path shutdown/`EBREAK` behavior and golden runtime traces under concurrent packet load.
