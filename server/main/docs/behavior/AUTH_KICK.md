# Auth kick and duplicate login

## AuthSvrT producer

The ordinary duplicate-login branch at AuthSvrT `0x417214–0x41735F` removes the prior account from the active map and decrements the requesting game connection's status slot. With both clients on Main server 1, that server's current count goes from one to zero. The candidate session is rejected.

The rebuilt AuthSvrT handler logs the duplicate under the account name and queues a seven-byte Auth-to-Main opcode `4` to the previous owner. Its four-byte payload is the previous client's socket ID. On the same registered game connection, that frame precedes the Auth-to-Main opcode `1` login response for the new socket ID. The 21-byte response is `ddbbdd` with the new socket ID, same UID, result `4`, and zero type, expiry, and company ID. The admission audit belongs to successful insertion, so the duplicate contributes no admission row. [Ordinary Auth login evidence](../../../AuthSvrT/docs/behavior/ORDINARY_GAME_LOGIN_COMPAT.md) · [Rebuilt duplicate branch](../../../AuthSvrT/src/AuthSvrT/auth/Server.cpp#L245)

This kick producer is the ordinary duplicate login path. Auth relogin has its own duplicate ownership rule and does not emit a kick. [Auth relogin](AUTH_RELOGIN.md#auth-kick)

## MainSvrT consumer

The original Auth dispatch reads opcode `4` as a client ID dword at `0x401832` and looks up the socket at `0x40183E`. A found socket reaches `CSocket::OnKickOut` at `0x401852`. The handler at `0x495C20` queues client opcode `45`, format `b`, reason `3` at `0x495C34`, then calls `Logout(3)` at `0x495C41`. On the challenging socket, the ordinary login rejection handler sends client opcode `43`, format `b`, result `4` at `0x4958B0` and clears the pending login bit at `0x4958C0`.

| Recipient | Decoded frame | Effect |
| --- | --- | --- |
| Previous client | `04 00 2D 03` | Close hint with reason `3` |
| Challenging client | `04 00 2B 04` | Login rejected with result `4` |

Logout writes Main-to-Auth opcode `2` with reason `3` at `0x495B99` when the old socket has a UID. It clears that UID at `0x495BA4`, sets session-closed bit 6 at `0x495BB9`, and calls the one-shot player deletion at `0x495BEA`. For an entered character, deletion queues one full property save through `CPlayer::SaveAllProperty` at `0x4511CE` before releasing placement. The UID clear and one-shot delete prevent a second Auth logout or save at eventual transport retirement. A repeated kick while the socket is still registered can queue another close hint. [Property save and ownership](CHARACTER_SAVE.md)

The ordinary client TCP connection stays open after the hint. `CSocket::OnRead` continues to decode and dispatch at `0x49464F` and `0x4946DC`. The login and selection gates at `0x494F9E` and `0x4953BF` exclude the closed session. The original game-exit probe also requires an entered player with its deletion bit clear at `0x45306E–0x453074`. Physical client closure retires the connection and its listener slot.

## Disposable verification

The synthetic Win32 fixture checks an unknown socket ID, the targeted close hint, the Auth logout matching the original socket with reason `3`, and the exact DB save frame. It checks placement release, a retained TCP slot, suppression of duplicate logout and save on another kick, exclusion from relogin, the game-exit gate, and retirement after the client sends FIN.

The live peer fixture uses `Invoke-DataSessionTests.ps1 -VerifyAuthKick` with the rebuilt AuthSvrT game listener, rebuilt DataSvrT, and its own 32-bit disposable SQL DSN. Two fixture-owned clients negotiate with Main. The original enters and re-enters the world before the second client submits the same fixture account. The driver checks the two decoded replies, placement release, and physical retirement of both sockets. It uses the existing same-character DataSvrT readback to fence the save. The SQL audit expects two character updates in this session, one for the earlier restart and one for the kick.

For the duplicate pair, the Auth audit consists of the original endpoint's successful admission and the subsequent reason-`3` logout. Both rows use UID 1234, server ID 1, loopback address 2130706433, and the same stored port word. Admission has `MainType=8`, `LogType=0`, elapsed zero and Type `8`. Kick logout has `MainType=8`, `LogType=1`, elapsed seconds and reason `3`. Auth writes the logout audit before checking active ownership, so the audit persists after the duplicate branch removes the old account. The later independent roster account retains its ordinary reason-`0` pair. [Auth logout evidence](../../../AuthSvrT/docs/behavior/SINGLE_USER_LOGOUT_COMPAT.md) · [Fixture procedure](../../tests/unit/README.md#live-datasvrt-fixture)

Both Win32 harnesses passed the synthetic fixture and the live duplicate-login path with the Debug and Release sibling builds. The live run also passed with Auth failover enabled. The relay observed zero active accounts after the kick, and the SQL audit recorded one matching reason-`3` logout for the original endpoint. Matching-original kick comparison remains open.
