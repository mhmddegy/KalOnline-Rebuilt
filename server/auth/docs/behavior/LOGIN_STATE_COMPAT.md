# Login State Compatibility

Primary anchors:

- `CSocket::Login` `0x417080`
- `CSocket::LoginEx` `0x4174D0`
- `CSocket::OnNMLogin` `0x417BB0`
- `CSocket::OnBillingLogin` `0x417FE0`
- `CSocket::Logout` `0x418310`
- `CSocket::LogoutEx` `0x418560`
- `CSocket::Relogin` `0x418BA0`
- `CSocket::ReloginEx` `0x418D90`
- `CSocket::Block` `0x419030`
- `CSocket::Free` `0x419200`
- `CSocket::ProcessEvent` `0x4193D0`

## Recovered CLogin Account Cache

- `CLogin` is exactly 52 bytes: UID at `0x00`, ID at `0x04`, password at `0x11`, age at `0x24`, type at `0x28`, expiration at `0x2C`, and a ten-tick cache lifetime at `0x30`.
- `CLogin::Get` (`0x415EF0`) first copies a cached record under the login read lock. A miss binds UID, 17 password bytes plus indicator, age, byte type and expiration, executes SQL literal `0x42F248`, decodes the returned password with substitution row 36, sets lifetime 10 and inserts the heap record keyed by its embedded ID.
- `CLoginObject::OnTimer` (`0x415D60`) runs every 60,000 ms, decrements every cached record and deletes entries reaching zero. Cache hits do not refresh this value.
- `CLogin::Stop` (`0x415E60`) deletes and clears the cache only when System bit `8` is clear. `Remove(char const*)` (`0x4162C0`) deletes one cached ID. `Remove(int)` (`0x416340`) is an intentional no-op.
- `CLogin::ChangePWD` (`0x416170`) encodes exactly `strlen(password)` bytes using row 36, binds parameter 1 as input `SQL_C_BINARY`/`SQL_VARBINARY` with size 16, executes SQL literal `0x42F2B0`, and only on success copies the plaintext password into an existing cached entry.

The complete 64×256 original encode and decode tables are retained as `password-encode-table.bin` and `password-decode-table.bin`. `StrCmp::operator()` at `0x404C60` confirms bytewise, case-sensitive `strcmp(a,b) < 0` map ordering.

`CLogin::Get`, `ChangePWD`, both `Remove` overloads, stop cleanup, and one expiry tick are implemented from this static evidence. The cache uses the reconstructed 24-byte `CRWLock`. Application startup invokes `CLogin::Start`, which schedules through `CIOObject::AddTimer` for the local account mode. Command `login` uses the same lookup and `changepwd` uses the same update. The disposable SQL Server test verifies encoded storage and that password rotation changes the cached value while retaining its lifetime. The packed workspace application and rebuilt command listener both served the cached account after deletion of its synthetic row. Original ODBC binds, expiry timing, lock diagnostics and cache race traces remain pending. See [command login comparison](COMMAND_SERVER_COMPAT.md#login) and [IOCP timer and object ownership](IOCP_TIMER_COMPAT.md).

The Clear Login menu also calls `CLogin::Stop`. The packed reference and rebuilt GUI fixture both reloaded the updated SQL row on the next local login. Both retained the cached value in Netmarble mode. See the [Clear Login lifecycle evidence](APPLICATION_LIFECYCLE_COMPAT.md#clear-login).

## Startup Timer Gate

The active IDA backend calls `CLogin::Start` at `0x40382C` after Netmarble Start succeeds. `CLogin::Start` checks System bit `0x08` at `0x415E38`. With that bit clear, it adds timer ID 0 with a 60,000 ms delay at `0x415E4B`. With the bit set, it returns before adding the timer.

The Debug and Release Win32 `-VerifyLoginTimerStartup` fixture verifies the Login timer and insertion wake with System `0x00` and `0x80`. It observes a successful handshake and no Login timer with `0x08` or `0x88`. The [four-mode timer matrix](IOCP_TIMER_COMPAT.md#initial-account-timers) also verifies Billing timer selection.

## Scheduled Expiry and SQL Reload

The active IDA callback decrements the lifetime at `0x415DB5`, keeps positive entries at `0x415DC3`, deletes expired entries at `0x415DD7` and `0x415DEC`, and rearms timer ID 0 for 60,000 ms at `0x415E15–0x415E1F`. The lock is released before rearm.

The Debug and Release Win32 `-VerifyLoginCacheExpiryOdbc` fixture fills the cache through `CLogin::Get` and changes the synthetic account's Type and ExpTime on disposable SQL Server. It starts the real Login timer and observes the real wait loop and IOCP callback. The fixture shifts the scheduling tick and holds each callback after expiry processing, before rearm, to observe one transition at a time. Lookups retain the original Type and ExpTime through life one and do not reset the lifetime. After tick ten, the same ID returns the changed SQL values with life ten. This verifies the expiry boundary and reload on the rebuild. Wall-clock timing and a matching original-runtime comparison remain open.

## State To Recover

- Account-name and UID login maps.
- Server-ID/socket maps and server status records.
- IP occupancy/company range state.
- Pending NM and Billing correlations.
- Per-server, all-user and maximum-user counters.
- Login time, logout time, expiration and PC-room accounting.
- Duplicate-login displacement and response ordering.
- Timer cleanup and socket-close cleanup.

Implementation must be driven by a transition table with before/after map membership, DB effects, packet outputs, logs and ownership/ref changes for every success and failure branch.
