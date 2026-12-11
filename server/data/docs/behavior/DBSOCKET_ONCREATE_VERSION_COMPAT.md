# DBSocket OnCreate Version Handshake Compatibility

## Evidence

- `CSocket::OnCreate` at `0x410c20`
- `CSocket::Write` at `0x410ea0`
- `WritePacket` at `0x41c610`

## Recovered Behavior

- A newly accepted `CSocket` starts the base read path through `CIOSocket::OnCreate`, then logs `new connection %s`.
- The subnet gate compares the accepted address with `CDBConfig::s_nSubNet` and `CDBConfig::s_nSubNetMask`; restricted clients log `IP %s is restricted` and enter the normal close helper path.
- The original still prepares the accept-time response after the subnet branch.
- When `CServer::Size() <= 1`, the original creates a `CDB` statement, binds one signed integer result column, and executes exactly:
  - `SELECT MAX([IID]) FROM Item`
- If the query fetches and the fetched value is nonzero, that value is used as the max item id. If the fetched value is zero, the original substitutes `0x80000000`.
- The selected max item id is stored in the socket static item-id state. If it is greater than `0x60000000`, the original logs `Item identity is %d. Prepare IID composition.` through the error/log path.
- The original logs `max item ID(%x)` for every accepted socket. For non-first sockets, the local value remains `0`.
- The original immediately sends `D2S_VERSION` as response opcode `1` with original packet format `bddddb`:
  - `6`
  - `CDBConfig::s_nTimeStamp`
  - max item id local value
  - the recovered global at `dword_43D974`
  - `CDBConfig::s_nSystem`
  - `CDBConfig::s_nEvent`
- `CSocket::Write` writes the 3-byte packet header as `WORD size` plus `BYTE opcode`, then appends the `WritePacket` payload.
- `CSocket::Write` builds that response in a stable `CIOBuffer`; the rebuilt vector-backed helper must therefore store the opcode byte first but write the final WORD size only after all payload bytes have been appended.

## Rebuild Notes

The rebuild now sends this version/config packet from `CSocket::OnCreate`, using the evidence-backed `D2SOpcode::Version = 1` value and preserving the original SQL text, response format string, and first-connection max-item-id branch.

This fixes the observed Main.exe stall where a TCP connection was accepted and logged but the client did not receive the original accept-time DBSvrT version/config response.

A runtime trace of the compatibility helper before this correction showed the first packet leaving as `00 00 01` with a 21-byte pending send, proving the size field could be written through a stale vector pointer. The helper now writes the final size directly into `bytes.data()` after appending the payload, matching the observable original header contract from `0x410ea0`.

## Remaining Verification Gates

- Golden-trace the first Main.exe connection against original `DBServer - 2.exe` and rebuilt `DBSvrT.exe`, confirming the first packet bytes match.
- Confirm the recovered `dword_43D974` value and naming through IDA data cross references or an original runtime trace.
- Confirm whether the item-identity warning also writes an additional exact `ELOG` file row beyond the rebuilt `LOG_ERR` route.
