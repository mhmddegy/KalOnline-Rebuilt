# Command Server Compatibility

Sources: `CCmdSocket::Process` `0x4067E0` and handler functions from `0x406FA0` through `0x407F70`.

## Confirmed Commands

`login`, `insertuser`, `requestpwd`, `changepwd`, `setdelete`, `setblock`, `setpermit`, `settype`, `registerco`, `deleteco`, `registerip`, `changeip`, `serverstatus`, `resetserver`.

The parser at `0x4067E0` uses `strtoul` with base 16 for the correlation key, skips ASCII spaces up to the command name and then consumes at most one space after each split token. Consecutive argument separators produce empty fields. Most commands compare case-insensitively. `resetserver` uses a case-sensitive comparison. Most final arguments keep the remainder of the line, including spaces. `requestpwd` and `resetserver` split their final token. `serverstatus` ignores arguments. Numeric argument conversion remains with the concrete handlers.

At `0x406F60`, an unrecognized command sends `%p -Wrong Command\r\n` and returns without closing the socket. The native CRT output path at `0x422B5F`, `0x422FC7` and `0x423027` renders the 32-bit key as eight uppercase hexadecimal digits. The write length comes from `sprintf` and excludes NUL. The rebuilt command socket now emits this reply and delivers recognized requests to its typed handler hook.

The local Debug and Release tests cover argument splitting, case sensitivity, the unknown-command response, account mutation, company and IP administration, and server status handlers over loopback. `requestpwd` still reaches the default handler, which emits a debug diagnostic without a wire reply. Original-versus-rebuild traces remain open. See [server status evidence](SERVER_STATUS_COMPAT.md).

The command listener starts on `CmdPort` after the game listener and applies `CmdSubNet` in `OnCreate`. The concrete factory passes the accepted peer address to `CCmdSocket` at `0x4064D0`. Loopback verifies the factory, admission and dispatch on the configured listener. Connect, restriction and close now emit the original text through `LOG_NORMAL`. The disposable ODBC fixture verifies the file route for connect and close. See [CLog routing](CLOG_COMPAT.md).

## Login

`CCmdSocket::Login` at `0x406FA0` calls `IsValidAdminName` at `0x41ED60`. The latter rejects an empty ID and accepts ASCII alphanumeric bytes, angle brackets and two-byte groups starting with a high-bit byte. A two-byte group requires a nonzero second byte.

| Case | Exact reply body |
| --- | --- |
| Invalid ID | `-Wrong ID` |
| `CLogin::Get` fails | `-None ID` |
| Password differs under `strcmp` | `-Wrong PWD` |
| Password matches | `+OK` |

Each reply uses the same hexadecimal key prefix and CRLF as the other commands. The handler checks the stored password without consulting age, expiry or account type. Lookup uses the shared Login cache and SQL literal `0x42F248` on a cache miss. The reply does not create a game user.

The rebuild returns `-Wrong ID` if an accepted two-byte group contains an SQL quote byte. It returns `-None ID` before lookup when the ID exceeds the 12-byte cache payload. These guards protect the existing SQL literal and cache buffer. The native name predicate does not enforce either check. Local loopback substitutes the lookup result and verifies all replies, including byte-pair validation, case sensitivity and the password's embedded space. The disposable SQL Server fixture also exercises the real lookup after account insertion.

The [command login capture](../../tests/parity/command-login-reference.json) compares the packed workspace application and the Release Win32 rebuild's command listener with the same synthetic SQL Server row and a fresh cache per process. Five requests and replies matched byte for byte. Both accepted the first login, still accepted it after SQL Server deleted the row, and rejected the case-only password change after deletion. Both returned the same absent-account and invalid-ID replies. The comparator verifies the eight-digit hexadecimal key and CRLF. It measures the live ODBC lookup and cache behavior through their replies. Original bind traces, cache expiry and full rebuilt application startup remain open.

## Insert User

`CCmdSocket::InsertUser` at `0x4070A0` uses `IsValidName` at `0x41ECC0`. The predicate rejects empty names and accepts alphanumeric bytes plus pairs with lead byte `0xB0`–`0xC8` and trail byte `0xA1`–`0xFE`. An invalid name replies `-Wrong ID`. An empty password replies `-Null PWD`.

The handler encodes the password bytes with substitution row 36, binds parameter 1 as `SQL_PARAM_INPUT`, `SQL_C_BINARY`, `SQL_VARBINARY` with column and buffer sizes 16, scale 0 and the original byte count as indicator, then executes SQL literal `0x42DB38`. Exact insert success replies `+OK`, SQLSTATE `23000` replies `-Duplicate ID`, and other errors reply `-Unexpected Err`. The write is submitted while the statement wrapper is alive.

The rebuild bounds account and password lengths to the Login cache and binary bind, and rejects birth strings with quotes or formatted queries that exceed the SQL buffer. Those checks are absent from the original handler.

The [insertuser capture](../../tests/parity/command-insertuser-reference.json) compares seven exchanges between the packed workspace EXE and the Release Win32 rebuilt listener using the same disposable SQL Server schema. Replies match for invalid ID, empty password, successful insert, duplicate ID, invalid date and both subsequent password checks. Each run leaves exactly one row with UID 1, ID `NewSample`, binary password `FE1FFCB01F79`, birth `2000-01-01 00:00:00.000`, type 0 and expiry 0. The successful insert survives both failed writes, and the first login after the insert loads the original password. Original ODBC parameter descriptors and SQLSTATE still need a driver trace.

## Change Password

`CCmdSocket::ChangePWD` at `0x407340` applies admin ID validation and returns `-Wrong ID` on rejection. It invokes `CLogin::ChangePWD` at `0x4073A6` and returns `+OK` on success or `-None ID` for a false result. Unlike account insertion, the handler passes an empty password through to the binary update. The ODBC helper executes `0x42F2B0` using `ExecuteNoData`, then changes the cached plaintext only after success. It retains the existing cache lifetime.

The rebuild applies the existing admin ID guards and rejects passwords exceeding the 16-byte SQL field with `-None ID`. Those guards are absent from the native handler. Disposable SQL Server tests confirmed the encoded replacement bytes, an empty binary value, missing-account and invalid-ID replies, and subsequent login with the updated cached password.

The [change-password capture](../../tests/parity/command-changepwd-reference.json) compares the packed workspace EXE and the rebuilt listener against disposable SQL Server. The first six exchanges match, and both write the same eight encoded bytes for the synthetic replacement. After the fixture restores the old password bytes directly in SQL, both still reject the old password and accept the rotated one. This verifies the cache update independently of database reload.

The workspace EXE checks for a zero first password byte at `0x407891`–`0x407899`. That branch formats the literal at `0x429C90` and sends it at `0x4078C7`. The reply body is `-Null PWD` followed by the three bytes `01 72 0A`. The branch skips the SQL helper call at `0x4078D6`, so the stored and cached passwords stay rotated. The active IDA handler at `0x407340` calls the helper after validating the ID, including for an empty password. The rebuild follows that path and stores zero bytes. The empty replacement, its two follow-up replies and the final SQL snapshot diverge. Packed addresses are from the unpacked image identified in the [workspace PE evidence](../reverse/PACKED_STARTUP_EVIDENCE.md).

## Set Type And Permission

The dispatcher uses `atoi` at `0x406BA9` and `0x406C22`. `settype` at `0x407890` assigns the supplied integer directly using SQL `0x42DE50`. `setpermit` at `0x407750` sets bit `0x04` with OR 4 on a zero argument, and clears the bit with AND -5 on a nonzero argument. Both submit `+OK` on `ExecuteNoData` success, `-None ID` otherwise, and `-Wrong ID` for invalid admin IDs. Neither path updates or invalidates the cache. The rebuild applies the same admin ID guards as `changepwd`.

The [Type and permission capture](../../tests/parity/command-settype-setpermit-reference.json) compares nine exchanges and the stored row in disposable SQL Server. Both listeners assign Type 17, set bit `0x04` to make 21, and clear it to return to 17. Repeating the clear succeeds without changing Type. Both reply `-None ID` on Type 256, and SQL Server retains Type 17. Both handlers match for absent and invalid IDs. The final row retains the original UID, ID, password bytes, birth and expiry. The capture starts with a cold cache. Original cache-expiry and ODBC diagnostic traces remain open.

The ODBC fixture verifies each persisted value, the stale cached Type, missing or invalid accounts, and the response to SQL Server rejecting an out-of-range tinyint. Original-executable command and ODBC comparisons remain open.

## Deletion And Blocking

`setdelete` at `0x407410` sets Type bit `0x01` with OR 1 on a nonzero argument and clears it with AND -2 on zero. `setblock` at `0x4075D0` does the same for bit `0x02` using OR 2 or AND -3. Both reject invalid admin IDs and reply `-None ID` if the primary `ExecuteNoData` returns false.

After a successful update both handlers call `CLogin::Get` for the UID. `setdelete` resets its statement and inserts a `LoginDeleted` row with `GETDATE()` or deletes the row by UID. The secondary write does not determine the reply. The handlers call `LOG_DB(8, subtype, uid, 0, 0, argument, 0, 0, 0)` with subtype 4 for deletion and 13 for blocking. The native dispatcher passes the full integer parsed by `atoi`. Both evict the Login cache entry before sending `+OK` while the primary statement wrapper is alive.

Both handlers apply the existing rebuild ID guards. When the primary update succeeds but the follow-up lookup fails, the rebuild still evicts the cache and replies `+OK`. It skips UID-dependent writes in that case. The original uses the UID field without checking the lookup result, so its behavior in this failure case remains unverified.

Disposable ODBC verifies set and clear for both flags, preservation of neighboring bits, ignored duplicate deletion rows, cache reload, exact database log arguments, and missing or invalid accounts. Original-executable timing and trace comparisons remain open.

## Company And IP Commands

- `registerco` at `0x4079B0` scans three signed decimal integers in CID, Type, ExpTime order. Fewer than three conversions return `-Wrong Data`. Characters after the third conversion are ignored. SQL `0x42DEA8` uses `ExecuteInsertUnique`. Success replies `+OK`, SQLSTATE `23000` replies `-Duplicate CID`, and other insert errors reply `-Unexpected Err`. The statement closes before the reply.
- `deleteco` at `0x407B10` deletes from CLogin first and returns `-Wrong CID` if that statement fails or affects no row. After success it resets the statement and deletes IP rows for that CID. It replies `+OK` even if the secondary deletion fails. The statement stays alive through the reply.
- `registerip <cid> <start> <end>` and `changeip <add> <cid> <start> <end>` at `0x407C00` and `0x407DA0` parse both addresses using `inet_addr`. Either all-ones result gives `-Wrong Data`. A long company count must fetch and be positive or the reply is `-Wrong CID`.
- Both IP commands insert CID and the signed host-order endpoints. They preserve the supplied order even when the end precedes the start. `changeip` with zero add first deletes all IP rows for the CID and then inserts the replacement. Nonzero add appends. Both return `+OK` after the company check even if an IP write fails. The statement closes before the reply.

The disposable fixture covers registration and expiry, duplicate or missing CIDs, SQL type errors, legacy address parsing, signed and reversed endpoints, append and replacement, ignored duplicate IP insertion, and company deletion with unrelated and orphan IP rows. A fixture trigger rejects one IP cleanup and verifies that the company deletion and successful reply survive. The fixture schema is synthetic. Original-executable comparison remains open.
