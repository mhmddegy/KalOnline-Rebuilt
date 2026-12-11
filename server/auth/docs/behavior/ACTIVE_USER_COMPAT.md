# Active Users and Relogin

- `0x415B30` constructs a Win32 `CUser` of size `0x50` with client ID, UID, network-order address, port, type, company ID, expiry, owner, 13 account bytes and 33 session bytes. Ordinary relogin zeros company, expiry and the text fields. Its destructor at `0x415CE0` releases the socket reference acquired by the constructor.
- `0x418BA0` checks that the socket remains open under the user lock and inserts by UID. A duplicate retains the old record and destroys the new candidate. Only a new UID increments the current slot count, updates that slot's peak and raises the historical global maximum. `0x415D00` reads the map size.
- `0x416720` and `0x4189D0` clear the game status slot, remove the accepted socket from its registry, and delete the user records owned by the closing socket. This leaves the historical global maximum intact.
- `0x416D28` reads the relogin payload as `dddwbdd`. The dispatcher selects extended relogin when System mask `0x04` is set and ordinary relogin otherwise. Extended relogin stores company and expiry through the constructor shape at `0x415BC0`.

Debug and Release Win32 loopback tests use the real ordinary relogin dispatcher. They cover duplicate UIDs, per-slot count and peak replies, socket-owned cleanup and historical peak retention. The rebuild protects map reads with the map lock and uses a standard mutex in place of the native diagnostic critical section. Original concurrent traces remain open.

- `0x418D90` increments current and peak paid-user counts only after a new UID insert and when `type & 0xF0` is nonzero. After releasing the user lock it attempts to insert a host-order IPv4 key with a borrowed socket pointer when `type & 0x10` is nonzero. A duplicate UID still reaches that insert. A duplicate IP keeps its existing entry.
- The direct `OnClose` call at `0x416776` goes to ordinary logout-all with either System setting. That removes socket-owned users but leaves paid totals and IP entries intact. The distinct `LogoutAllEx` at `0x418A90` decrements paid users and clears the IP map. The live IDB reported no xrefs to that function, so the rebuild does not activate it.

Debug and Release loopback verifies the extended dispatch, distinct masks, duplicate UID indexing and retained paid/index state after game close. [Single-user logout](SINGLE_USER_LOGOUT_COMPAT.md) handles owner-checked deletion and IP erasure. The index has no pointer reader yet. Its borrowed pointers may outlive their sockets, so future readers need lifetime verification. See [server status evidence](SERVER_STATUS_COMPAT.md) for the all-user reply.

The [Debug Win32 Status fixture](STATUS_SCREEN_COMPAT.md#paid-user-counts) verifies the displayed current and peak totals through those transitions, including explicit paid logout followed by socket-owned cleanup.

## Duplicate Diagnostics

The [ordinary relogin disassembly](../reverse/function-418ba0-disasm.json) at `0x418CB3` and [extended relogin disassembly](../reverse/function-418d90-disasm.json) at `0x418EAB` call `LOG_NORMAL` under the user lock before destroying the new candidate. Both convert the old owner's socket address, the old user address, and the new user address in that order with `inet_ntoa`. The pointers share the Winsock buffer, so all three address fields display the new address and the two ports remain distinct. The extended IP insertion at `0x418FDD` logs a collision through `LOG_ERR` at `0x419005` under the IP lock. Its message displays dotted IPv4 and uppercase host-order hex.

The Debug and Release Win32 `-VerifyReloginDiagnostics` fixture checks both timestamped normal-log rows and the error-log row. Two game sockets exercise duplicate UID ownership, current and peak slot counts, and the absence of a kick or relogin reply. Extended relogin indexes a new IP on a duplicate UID, then retains a newly admitted UID when its IP collides. Closing the requesting socket leaves the original users owned by the other socket. Original runtime log comparison remains open.
