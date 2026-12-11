# Invalid Packet Logging Compatibility

## Evidence

- `CSocket::OnRead` invalid branch at `0x410e16`
- `CSocket::Process` default branch at `0x412672`
- `LogPacket(int,int,char*)` at `0x41dc30`
- `docs/reverse/function-410f10-disasm.json`

## Recovered Behavior

`CSocket::OnRead` now matches the original invalid opcode branch for packet opcodes `>= 0x51`: it logs `Invalid packet Type at CSocket::OnRead\n` and dumps the packet with `LogPacket(opcode, size, packet + 3)`. Because the original increments the pending-packet counter before this branch and shows no normal decrement on the invalid path, the rebuild preserves that counter behavior.

`CSocket::Process` now routes opcode `31` and any default dispatcher path to the original invalid-packet log string, then calls `LogPacket(opcode, size, packet + 3)`.

`LogPacket` uses the recovered formatting rules: it logs `LogPacket nType(%d) nSize(%d)\n`, clamps typed packet dumps to 64 bytes, clamps raw dumps with type `-1` to 1024 bytes, and emits up to 32 bytes per line as two-digit hex grouped every four bytes.

## Remaining Parity Gates

The original `CSocket::Process` log includes two `dwEIP` values. The first is recovered from the return address in the rebuild. The second comes from the original SEH registration record and is currently emitted as `0` until the process-wide exception frame layout is recovered.
