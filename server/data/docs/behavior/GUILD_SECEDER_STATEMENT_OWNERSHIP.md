# Guild secession statement ownership

Both complete Debug/Release Win32 builds pass0warnings/errors with PDB/MAP. Four strict Main/Auth/Data ordinary secession pairings now pass. [Exact verification](../reverse/guild-seceder-main-sql-verification.json). Canonical prestate was clean master e32ee52821357ead52ff75393e85dfde6a068c4c. [Pre-edit receipt](../reverse/guild-seceder-statement-evidence.json) preserves the original source function, source hash and matching-F5 primary package hashes.

Matching Original DBServer - 2.exe SHA256 F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3 handles Main opcode45 as two signed DWORDs, PID then supplied cooldown Date. Its complete417BA0..417C1A body constructs a local CDB at417BC1, executes the GuildMember update at417BDE, executes the Player update at417BF3, and destroys the same CDB at417C05. Both calls are unconditional after an ordinary SQL failure return. It has no explicit transaction, intervening handler Reset, row-count gate, compensating action, direct wire reply or dedicated LOG_DB tuple. Main's [fresh primary package](../../../MainSvrT/docs/reverse/guild-secession-data-prerequisites/CONTRACT.md) preserves14 ranges/2091 PE bytes, dispatch, SQL and pool lifetime.

`GuildService::GuildSeceder` now constructs one local `database::CDB operationDb` spanning exactly its two existing Execute calls. The service's socket-member CDB reference remains in place for other operations. `CSocket::GuildSeceder` and all existing callers/signatures remain unchanged; the wrapper still ignores the returned boolean. The return conjunction is computed only after both separate calls, preserving the second attempt when the first fails:

```sql
UPDATE GuildMember SET GID=0, Date=%d WHERE PID=%d
UPDATE Player SET GID=0 WHERE PID=%d
```

The CDB constructor borrows from the configured shared pool; it must not call Open or become the global connection owner. Its destructor releases statement state and returns the connection node. Pool locks protect acquisition/release only; no new global operation lock or serialization was added. Existing CDB preparation/error behavior is unchanged, including its differences from the Original helper.

The failing Main SQL trace9ab166b6265346d482a19de27e21ec24 retained a successful GuildMember GID/cooldown update but Player.GID8371. Its generic SQL error showed SQLExecDirect -1 without an available diagnostic record. A separate disposable exact-DDL/trigger direct-SQL control updated both rows successfully. These observations justify retaining the failure and investigating statement ownership, but do not prove the specific interleaving or SQLSTATE. F5 local ownership is independently established by primary bytes; no race is claimed reproduced by this source change.

## Acceptance and remaining audit

1. Both Debug and Release Win32 builds pass with PDB/MAP and zero warnings/errors. Exact artifacts are in the focused verification.
2. The existing guarded Main guild-secession SQL catalog passes both Main configurations against both canonical Data/Auth configurations. Retain exact Player29 and Item17 metadata/foreign rows, three entered saves, four Auth pairs, one Player.GID update and one retained GuildMember GID/cooldown update. Verify loaded-only departed-member reload GID0, unchanged Guild rows, source/executable receipts and restored image/catalog/DSN cleanup. No assertion changes are required.
3. A direct matching-Original Data45 differential is a separate gate: use PID/date DWORD frames, exact old/new whole rows and unchanged foreign PID/Guild; no direct reply. A controlled first UPDATE failure must still permit the Player UPDATE, without a transaction or fabricated rollback. A missing PID must not create rows. Preserve diagnostics and distinguish Original runtime from rebuilt acceptance.

Held-SQL overlap, same/independent-key stress, malformed input, other GuildService users and full Data parity remain open. Successful Main interoperability alone cannot close all those gaps. No unrelated Money/version checks are part of this slice.


## Accepted ordinary scope

The unchanged strict Main fixtures now verify both Player.GID0 and retained GuildMember.GID0/date in all four pairings, three full-field entered saves, four Auth pairs, cleared-member loaded-only selection reload, complete29 player/17 item/foreign state and unchanged guild tables. All leased images were restored and all associated disposable catalogs/DSNs were removed. New Data images are DebugB1B2690FEEDBD27C627E150D3E212728D9A0E8D7DBA861C90CC0CA897B5212D8 andReleaseDA55BFEE04FCD1A69652F67236BA0BFBD8704B773C9022B1A38CB3041C64EBA0. The old partial update remains preserved; no assertion was weakened. Direct Original differential/failure continuation and broader concurrency remain separate acceptance.
