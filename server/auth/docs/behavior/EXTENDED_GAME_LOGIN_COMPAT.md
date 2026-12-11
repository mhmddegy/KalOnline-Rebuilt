# Extended Game Login

When System flag `0x04` is set and Netmarble flag `0x08` is clear, wire opcode 1 selects `CSocket::LoginEx` at `0x4174D0`. It reports missing account as 2, insufficient age as 7, blocked account as 5, and wrong password as 3, in that order.

The company query executes at `0x4175E2` and fetches at `0x4175F5`. It uses host-order IPv4 and binds byte type, signed long expiry, and signed long CID in order. An existing IP entry for a company type with bit `0x10` forces the account fallback. Otherwise bit `0x20` with positive credit succeeds without IP insertion. Bit `0x10` with a future expiry adds the IP and accepts the company fields.

The account fallback uses CID zero and the account type/expiry. If bit `0x40` is set and absolute expiry has passed, it clears that bit and expiry through the catalog update at `0x42F5C4`, then removes the cached account name. A remaining nonpositive expiry returns result 6.

Successful insertion increments current/peak users and credits a paid user if type has any high-nibble bit. The extended success database log sends zero in its final field. A duplicate removes the prior UID, debits the requesting slot and debits paid users according to the displaced user's type. It sends opcode 4 to the previous socket and returns result 4 to the requester. The response remains opcode 1 with `ddbbdd` and includes the selected type, expiry and CID.

The [extended login disassembly](../reverse/function-4174d0-disasm.json) shows the blocked row at `0x417558`, the occupied-IP row with the queried CID at `0x41765E`, and the IP-map insertion error at `0x4176EE`. The duplicate row at `0x41793D` uses an unquoted account name and precedes the kick. Successful admission writes the screen-only `[LOGIN] ID:%s, Type:%d, Server:%d` at `0x417AFE` before the database audit and reply. Its Type field comes from the selected entitlement.

Debug and Release loopback with substituted lookups covers the dispatch, company reservation, occupied-IP fallback, duplicate eviction, and text diagnostics. The rebuilt [disposable ODBC fixture](../../tests/parity/verify-billing-pending.ps1) also exercises the real Login password row, company lookup, occupied-IP fallback, missing company match, and expired entitlement cleanup. It verifies exact game replies, the displaced-client kick, both successful audit rows, and the persisted Type and expiry changes.

### Reply Timing During a Held Company Admission Audit

IDA keeps the company statement checked out through account fallback and the admission audit at `0x417B2D`. It destroys the statement at `0x417B48` before submitting the reply at `0x417B8D`. The rebuild retains the statement in the login handler until the same point.

In Debug and Release Win32, the fixture holds UID 101's admission audit with a SQL Server application lock. The lock holder queries SQL Server without borrowing another pool connection and observes two other fixture sessions on the first login, one for the company lookup and one for the blocked audit. The active-user count is one and there is no reply data during a 100 ms read check. SQL Server still reports the blocked insert after that check. The game client receives the company-entitlement success reply after release, and the fixture verifies the committed audit row. Original SQL traces, rendered logs, the failed IP-map insertion branch, and concurrent differential traces remain open.
