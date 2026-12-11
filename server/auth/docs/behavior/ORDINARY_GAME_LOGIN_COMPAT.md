# Ordinary Game Login

Wire opcode 1 reaches `0x416B6C`, which reads `dssdw` for client ID, account text, password text, address, and port. System flag `0x08` selects Netmarble first. Flag `0x04` otherwise selects extended login. The rebuilt dispatcher handles the ordinary branch when both flags are clear.

At `0x417080`, the status checks run in order: missing account gives UID 0/result 2, account type bit 1 gives result 2, bit 2 gives result 5, and bit 4 gives result 8. Age below the server's signed registration limit gives result 3 unless the account has bit 8 and the limit differs from 18. Wrong password retains result 1, the same reply value as successful insertion. Only a successful insertion actually creates an active user and reaches `LOG_DB(8,0,uid,0,serverId,ntohl(ip),port,0,type)`.

At `0x417214`–`0x41735F`, a duplicate removes the prior UID, decrements the requesting socket's count, and sends the prior socket opcode 4 with its old client ID. The rejected replacement is freed and gets result 4. The ordinary response is opcode 1 and format `ddbbdd` with client ID, UID, result, and three zero fields.

The [IDA log calls](../reverse/function-417080-disasm.json) show the blocked row at `0x4170F0`, after the Type bit `0x01` check. The duplicate row at `0x4172C9` uses a quoted account name and precedes the kick. Successful Type bit `0x08` accounts write `[Login] ID:%s, UID:%d` to the normal log at `0x417410`. Other successful accounts use the screen-only `[Login] ID:%s, Type:%d, Server:%d` at `0x417431`. Both routes precede the database audit and reply.

Loopback covers missing, blocked, underage, wrong-password, accepted and duplicate requests, including exact replies and active UID transitions. The focused fixture uses substituted account lookup and audit, and checks the rebuilt normal log for blocked, admitted and duplicate accounts. Type bit `0x01` suppresses the blocked row even when Type bit `0x02` is also set. The rebuild bounds the packet reads and initializes the age limit to zero before registration. The native constructor leaves that field unspecified until registration. Rendered log text and cross-socket original runtime observations remain open. See [extended login evidence](EXTENDED_GAME_LOGIN_COMPAT.md) for System flag 4.

## Disposable ODBC Verification

The Debug and Release Win32 `-VerifyOrdinaryLoginOdbc` fixture uses two registered game connections and real `CLogin::Get` against disposable SQL Server. It checks the missing and blocked replies and the wrong-password reply, which uses result 1 without creating an active user. A cross-server duplicate sends the original client ID in the old connection's kick, returns result 4 on the requesting connection and removes the active UID. The old server's displayed count remains one and the requester's count is serialized as `0xFFFF`. A subsequent admission on the requester brings its count to zero.

SQL Server receives the admission rows for the accepted requests with the corresponding server IDs, client addresses, ports and Type. A constraint rejects a separate account's admission audit. The server logs the exact rejected SQL with SQLSTATE `23000`, returns the success reply and retains the admitted user. See the [fixture](../../tests/parity/verify-billing-pending.ps1).

### Reply Timing During the Audit

IDA calls `LOG_DB` at `0x417462` before calling the game reply writer at `0x4174A2`. A disposable SQL Server trigger pauses a separate admission insert on a transaction-owned application lock. The Debug and Release fixtures use SQL Server request and lock metadata to confirm the worker's insert is waiting on that lock. The account is already in the active-user map while the game socket has no reply available. Releasing the lock lets the insert commit and the exact success reply arrive. The runner checks all three committed audit rows afterward. Comparison against a matching original executable remains open.

## Game-listener interoperability

The Win32 game-listener fixture can open a disposable ODBC DSN with `AUTHSVRT_GAME_COPY_CAPTURE_DSN`. It uses the rebuilt production ordinary login and logout handlers. MainSvrT Debug and Release both verified missing-account rejection, two successful logins, and matching SQL logout records against Debug and Release AuthSvrT fixtures. The ordinary SQL statement and packet formats were unchanged. Full-service and matching-original runtime comparison remain separate checks. [MainSvrT fixture](../../../MainSvrT/tests/unit/Invoke-DataSessionTests.ps1)
