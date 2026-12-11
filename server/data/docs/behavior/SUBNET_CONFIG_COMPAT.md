# SubNet Config Compatibility

Source evidence:

- `CDBConfig::Open` at `0x4030a0`
- `IPAddrMask::IPAddrMask` at `0x403550`
- original accept callback at `0x40c200`
- `CServer::CreateSocket(unsigned int, sockaddr_in*)` at `0x410580`
- `CSocket::CSocket(unsigned int, in_addr)` at `0x410a80`
- `CSocket::OnCreate` at `0x410ad0`

## Recovered Behavior

- `CDBConfig::Open` finds `SubNet` through `CConfig::Find`.
- The value is treated as a list.
- The list length is used to reserve `CDBConfig::s_vSubNet`.
- Each top-level item is popped as a subnet row.
- The first row item is converted with `inet_addr` as the address.
- The second row item is converted with `inet_addr` as the mask.
- Rows are not skipped for `inet_addr` failure; `inet_addr` output is stored directly.
- The rebuild preserves top-level `SubNet` row count and uses empty text for missing row fields, so malformed/missing address or mask values still flow through `inet_addr` and push an `IPAddrMask`.
- Extra row items after the first two are ignored.
- The pushed `IPAddrMask` stores:
  - `m_nAddr = mask & addr`
  - `m_nMask = mask`
- `IPAddrMask::IPAddrMask(int addr, int mask)` writes `m_nAddr` first, then `m_nMask`.

The rebuild now exposes:

- `CDBConfig::s_vSubNet`
- `IPAddrMask::m_nAddr`
- `IPAddrMask::m_nMask`

`CDBConfig::s_strSubNet` is still retained as normalized text for diagnostics/compatibility, but the recovered vector is the parity surface.

## Accept / Access-Control Consumer

The original `CIOServer` accept callback at `0x40c200` calls `accept`, then invokes virtual `CreateSocket(socket, &addr)`. `CServer::CreateSocket` at `0x410580` constructs a `CSocket` with `addr->sin_addr`, and the constructor at `0x410a80` stores that address in the socket object.

The subnet restriction is applied by `CSocket::OnCreate` at `0x410ad0`, after `CServer::Add(this)` and `CIOSocket::OnCreate()`:

- logs `new connection %s` with `inet_ntoa(m_addr)`;
- if `CDBConfig::s_vSubNet` is empty, no restriction is applied;
- otherwise iterates `IPAddrMask` rows and accepts the first row where `(m_addr.S_un.S_addr & m_nMask) == m_nAddr`;
- if no row matches, logs `IP %s is restricted` and calls the socket close/write callback path.

The rebuild now carries the accepted `sockaddr_in` through `CIOServer::CreateSocket`, stores `sin_addr` on `CSocket`, and performs the same mask comparison in `CSocket::OnCreate`.

## Remaining Verification

- [x] Recover the original accept/access-control consumer of `CDBConfig::s_vSubNet`.
- [x] Preserve malformed `SubNet` row count and direct `inet_addr` failure storage from IDA evidence.
- [ ] Golden-trace malformed `SubNet` rows against the original EXE runtime.
