# AuthSvrT startup negotiation

After DataSvrT accepts, `StartThread` calls `CAuthSocket::Start` at `0x4352E8`. The socket resolves and connects in the same order as the DB socket. `0x401287` initializes the connected socket and `0x40129D` waits for the initial result.

In `CAuthSocket::Process`, case zero at `0x4015FF` reads a nine-byte frame. Its header is the little-endian size and opcode zero. The payload is the version byte, a little-endian 32-bit timestamp, and the country byte. Versions greater than 2 fail before the country check. A country mismatch also fails. Both paths log a diagnostic, close with zero linger, and release the waiting startup worker through `OnClose`.

On acceptance, the callback sets the startup state and signals the waiting worker. The write at `0x4016A8` uses opcode 8 and format `wb`. The frame is six bytes comprising the size, opcode, low 16 bits of ServerId in little-endian order, and low 8 bits of AgeLimit. The callback logs the accepted version and calls `CServer::Relogin`. Version zero is accepted. [Running peer traces](RUNNING_PEERS.md) · [Active-account replay](AUTH_RELOGIN.md) · [Administrative notices](AUTH_NOTICES.md)

The startup worker advances to the [object configuration sequence](OBJECT_CONFIG.md). `CObjectDB::Open` calls the per-file opener with `Config\InitMap.txt` at `0x44C014`. On open failure, `0x44C340` logs the filename and stops startup.

Split-frame traces matched in the supplied original and both rebuilt configurations. They covered two rejection messages and TCP resets, version 2 and version 0 registration frames, integer truncation, and the missing map diagnostic.

The confirmed original also accepted a complete, country-bearing version-1 greeting at fresh startup with `Country = 1`, `ServerId = 0xBEEF` and `AgeLimit = 21`. It returned `06 00 08 EF BE 15`, logged Version 1, and advanced to the missing-map diagnostic. The current rebuild already uses the same registration path for all versions through 2. This fresh-start case remains pending on rebuilt executables.

A second fixture connected the supplied original and both rebuilt MainSvrT binaries to the Release DBSvrT peer and to AuthSvrT's rebuilt game listener. The latter ran inside the sibling's Release `AuthSvrT.ConfigTests.exe` with SHA-256 `8626FE0DE60D318F4C55C325F2DF83AD5B161CB1FD5E4D9BF253D04E77A6FCB3`. With `Country = 0` it sent `09 00 00 02 5B 9B 02 6B 00`. The timestamp bytes identify that build. A loopback relay forwarded and recorded `06 00 08 01 00 12` back to the listener for all three Main processes. All reached the same missing map diagnostic.

The sibling can omit country in its legacy version-1 form, which corresponds to its active IDA build. The sibling's separate Clean Repack Auth runtime evidence records a country-bearing version-2 greeting. IDA and the fingerprinted Main PE agree on the original's common country-bearing parser, and give no verified default for the legacy form. Its behavior remains open. The rebuilt parser requires a country-bearing frame. Full AuthSvrT service and database-backed sessions remain open.

## Reannouncement on the established connection

The opcode 0 branch at `0x4015FF–0x4016C2` uses the same version and country checks after startup. An accepted repeat writes the registration at `0x4016A8`. Version rejection reaches the socket close at `0x40163F`, and the running close callback schedules the existing retry at `0x4014C0`.

The original accepted a complete country-bearing version-1 frame on the initial registered socket. It wrote `06 00 08 00 00 12`, logged Version 1, and stayed connected. A separate version-3 case reset the Auth socket, logged the version and Auth-close diagnostics, and registered again after 10,006 ms. DB stayed connected during both tests. The rebuild already routes these frames through its common Auth registration and retry handlers. The new executable comparisons remain open.

Run `Compare-Bootstrap.ps1 -CasePattern 'running-auth-version-repeat-*'` to reproduce both cases.
