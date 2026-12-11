# Packet Dispatch Queue Compatibility

## Evidence

- `CSocket::OnRead` at `0x410cd0`
- command-packet callback mislabeled by IDA as `CSocket::OnRead_0` at `0x410880`
- `CSyncPacket::OnIOCallback` at `0x4108d0`
- `CSyncPacket::Pop` at `0x41aef0`
- `CSyncPacket::CElement::CElement` at `0x41af80`
- `CSyncPacket::Push` at `0x41b050`
- `CMemoryPool<CCmdPacket>::Alloc` at `0x41b400`
- `CPacket::CPacket` at `0x41b640`
- `CIOSocket::Read` at `0x40b9f0`

## Recovered Behavior

`CSocket::OnRead` now follows the original dispatch split after complete packet framing: increment the pending-packet counter, queue opcodes below `0x1f` through `CSyncPacket`, post opcodes `0x1f..0x50` as command packet IO objects, and log invalid opcodes `>= 0x51`.

Queued packets keep the current socket and read buffer alive until the worker callback runs. `CIOSocket::Read` mirrors the original ref-count check: if the old read buffer is shared by queued packets, a fresh read buffer is allocated and only the unread tail is copied forward.

`CSyncPacket` now uses the original ring-vector shape: a vector with one sentinel slot, separate front/back positions, wraparound after `end`, and insertion of a new sentinel when pushing would make back catch front. The invalid sync packet path now emits the recovered `Invalid Sync Packet ...` diagnostic, followed by `LogPacket`-style packet and raw-buffer hex dumps using the original clamp rules: 64 bytes for typed packets and 1024 bytes for raw buffer dumps.

## Remaining Parity Gates

Remaining parity gates are golden runtime traces under concurrent packet load and exact `EBREAK`/fatal behavior on invalid sync packet detection.
