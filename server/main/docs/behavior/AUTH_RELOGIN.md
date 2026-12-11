# Active accounts after Auth reconnect

## Loss, retry, and registration

After the initial Auth startup succeeds, `CAuthSocket::OnClose` at `0x401490` logs the transport loss at `0x4014AE` and schedules a ten-second retry at `0x4014C0`. The startup latch remains set. This callback leaves the client registry and account state in place. Before initial acceptance and during deliberate shutdown it signals the startup or shutdown event at `0x4014CD`.

The timer handler at `0x401460` calls `CAuthSocket::Start` at `0x401470` while shutdown is clear. A failed connection rearms the ten-second timer at `0x401483`. After connection, `CAuthSocket::Initialize` at `0x401380` resets pending output and frees the previous transport's queued write buffers at `0x4013EF–0x401431`. The initial startup wait at `0x40129D` is conditional on the startup latch.

The Auth version handler reads `bdb` at `0x401615`. When the version is at most 2 and the country matches, it sets the latch and signals the event at `0x40167D–0x40168E`. It queues Main-to-Auth registration opcode `8` with `wb` at `0x4016A8`, logs the accepted version at `0x4016BA`, then calls `CServer::Relogin` at `0x4016C2`. The FIFO therefore places registration ahead of all frames produced by that replay. This call runs on every accepted greeting, including a valid reannouncement on the same transport. Rejected greetings close the Auth socket without registration or replay. [Auth negotiation and reannouncement](AUTH_NEGOTIATION.md) · [Running peer traces](RUNNING_PEERS.md)

## Account replay

`CServer::Relogin` at `0x47E880` tests the Main client listener's handle against `INVALID_SOCKET` at `0x47E886`. The handle is `g_server + 0x10` at `0x4E2168`. Listener stop sets it to `INVALID_SOCKET` at `0x424BB5`. The Auth packet writer independently tests its own socket handle at `0x401E0D`.

The replay holds the client list read lock from `0x47E899` through `0x47E929`. `CServer::Add` appends a socket at the tail through `CLink::Insert` at `0x47E63B`. The replay starts at the first link and follows the next links at `0x47E8A3–0x47E8AD`, so the order is oldest accepted socket first. It skips sockets whose stored UID is zero at `0x47E8CE–0x47E8D2`. A nonzero UID qualifies regardless of whether the client is awaiting its roster, selecting a character, or already in the world.

Each eligible socket queues Main-to-Auth opcode `3` with format `dddwbdd` at `0x47E91A`. Offsets below include the three-byte frame header.

| Offset | Width in bytes | Field |
| --- | --- | --- |
| 0 | 2 | Little-endian total size, 26 |
| 2 | 1 | Opcode `3` |
| 3 | 4 | Main client socket ID |
| 7 | 4 | Account UID |
| 11 | 4 | Client IPv4 address from the accepted socket |
| 15 | 2 | Stored port word from `sockaddr_in::sin_port` |
| 17 | 1 | Low byte of the stored AuthType |
| 18 | 4 | Stored customer ID |
| 22 | 4 | Stored expiry |

The socket constructor stores the endpoint at `0x494327` and `0x494337` and initializes the customer ID to zero at `0x49438B`. Ordinary Auth acceptance stores UID, AuthType, and expiry at `0x4957CF–0x4957FA`. The returned customer ID contributes to high AuthType bits in that path. The replay uses the socket's customer ID field and only the low AuthType byte. The ordinary path leaves the constructor's zero customer ID in that field.

The replay uses stored session metadata, with no credentials or client or DataSvrT requests. Client removal takes the same list lock before the disconnect path sends Auth logout. This preserves replay before logout when the replay already holds the lock. The separate character-copy forwarding opcodes are outside this reconnect call chain.

## Auth peer behavior

The AuthSvrT dispatcher reads opcode `3` as `dddwbdd` at original address `0x416D28`. The ordinary handler inserts by UID and supplies zero company and expiry fields to its active-user record. With Auth System mask `0x04`, the extended handler retains the supplied company and expiry and applies its own paid-user and address accounting. The rebuilt sibling implements both dispatch paths. An incoming relogin updates in-memory ownership with no wire acknowledgment or admission audit. A duplicate keeps the existing owner and logs a diagnostic. Closing the old Auth game connection removes the entries owned by that connection. [AuthSvrT active-user evidence](../../../AuthSvrT/docs/behavior/ACTIVE_USER_COMPAT.md) · [Rebuilt dispatcher](../../../AuthSvrT/src/AuthSvrT/auth/ProtocolSocket.cpp#L216)

## Auth kick

Auth-to-Main opcode `4` is a separate dispatch. Main reads a client socket ID as `d` at `0x401832` and looks it up at `0x40183E`. A found socket reaches `CSocket::OnKickOut` at `0x401852` without an additional account or character-state check. The kick handler queues client opcode `45` with reason byte `3` at `0x495C34`, then calls `Logout(3)` at `0x495C41`. Ordinary logout reports an existing UID to Auth, clears the UID, marks the socket closed for session dispatch, and deletes an attached player through the normal path. With the ordinary packet writer, the close frame is a protocol notification and the handler leaves TCP teardown to the connection path. Sibling duplicate relogin has no kick or relogin reply. [Character save and release](CHARACTER_SAVE.md) · [AuthSvrT duplicate handling](../../../AuthSvrT/docs/behavior/ACTIVE_USER_COMPAT.md#duplicate-diagnostics)

## Verification status

Earlier original traces verify empty-session registration and retry mechanics. Both Win32 component suites now verify the registration-first order and exact 26-byte relogin on a repeated greeting while a character is entered. The opt-in transport-loss test keeps that same client responsive, waits for Main to reconnect to the synthetic Auth peer, and verifies the same packet and final logout.

The real-peer failover fixture keeps the entered client and DataSvrT connection in place, and drops only the two Auth relay legs. The replacement connection receives the original session's exact relogin after registration. A separate observer reads Auth's active count as one after replay and zero after the same client logs out. The runner verifies one admission and one logout for that account at the original client endpoint, and checks the separate roster account and DataSvrT audit.

Both Main Win32 harnesses passed with the Debug and Release sibling builds. The Auth game-listener fixture uses one worker. Multiworker Auth, extended accounting, and matching-original active-session comparison remain open. [Reproducible session fixture](../../tests/unit/README.md#live-datasvrt-fixture) · [Verified duplicate login and kick](AUTH_KICK.md)
