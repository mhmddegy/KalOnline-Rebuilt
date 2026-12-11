# LOG_DB SQL audit behavior

Verified November 28, 2026, isolated branch `codex/sql-audit-log` based on `b305a35`. Function owner: `CSocket::LogDb`; ODBC statement, pooling and diagnostics owner: `database::CDB`. [Upfront original evidence](../reverse/LOG_DB_SQL_EVIDENCE.md) records original instructions, pool ownership, call order, exact SQL and failure handling before implementation.

The rebuilt route now constructs an operation-local CDB, executes the original unqualified `INSERT INTO Log VALUES ( GETDATE(), nine signed integers)` and ignores the result. The DSN and default catalog are the ordinary configured database destination. The audit borrows its own pool element and does not join an Item transaction. Callers retain their existing audit conditions. In particular, DB8 audits even when its UPDATE fails; DB3 calls the audit only when its delete helper reports success. No DB wire acknowledgment is added.

The existing normal-file `LOG_DB(...)` text record remains. This is an explicit rebuilt observability difference: original `0x40DD10..0x40DD8C` contains no text logger call. Existing text-audit assertions remain useful but are separate from SQL audit acceptance.

## Acceptance and inputs

`tests/integration/Invoke-SqlAuditTests.ps1` ran the same eleven frames through normal TCP entry points against Debug, Release and the unmodified Clean Repack `DBServer - 2.exe`. It created a distinct disposable catalog, 32-bit user DSN, loopback port and CWD for each process, then removed only its own catalog and DSN. Originals, existing configs/DBs, registry credentials, stable sibling binaries and services were not changed. Original SHA-256 was rechecked immediately before its launch: `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`.

All three passed:

- DB7 reason11 detach and reason12 pickup from durable PID zero preserve all non-PID fixture columns and log exact old/new PID fields.
- DB8 reason11 deltas -999, -1000, +999 and +1000 update quantities; only the two magnitude1000 calls audit. One IID keeps all four calls in its synchronized FIFO.
- DB3 removes a row and inserts all nine nonzero, distinguishable audit fields, including negative ID2 and Val3: `1,11,4321,-3456,4663,40003,9,-123456,7654321`.
- A CHECK rejection of LogType13 leaves the preceding item decrement committed, creates no Log row and sends no reply. A same-IID successful zero-delta audit fences failure completion before removing the constraint.
- A CHECK rejection of an Item decrement leaves the row unchanged but still emits DB8's unconditional audit. A subsequent successful decrement proves continued operation after both ordinary SQL errors.
- Exactly eight Log rows appear, every timestamp is between a SQL GETDATE baseline and the final server GETDATE, every nine-column integer tuple matches, and an unrelated item stays unchanged. Every stage also checks socket silence/continued connection.

SQL row multisets and all eleven outbound frame byte sequences match across the three runs. Server timestamps are checked against bounds, not normalized to literal equality. [Runtime evidence](../reverse/log-db-sql-runtime.json) preserves each timestamped SQL snapshot, executable hash, CWD and request frame. The startup greeting's timestamp bytes differ between original and rebuilt; greeting/version parity was not an acceptance target.

Final Item rows in all three runs: `4661|5432|40001|2995|32` and `4662|5432|40002|7|64`. Original/rebuilt scope covers SQL effects, the selected ordinary SQL errors and wire silence for DB3/7/8; it does not claim full Main player-drop acceptance or all LOG_DB callers.

## Builds and regression checks

Debug and Release `Win32` build with v145/C++14, zero warnings/errors, PDB and MAP outputs under `bin`/`obj`. The existing `Invoke-TeleportAckTests.ps1` now creates the original ten-column Log table, so its audit calls reach SQL. Both configurations pass item consumption, whole storage, paired stack storage (fragmentation, split/merge/depletion and rollback), chained Strength allocation, exact reload replies, concurrent lookups and existing text-audit assertions.

Local retained transcripts are under `bin/audit-validation`: `build-audit-debug.log`, `build-audit-release.log`, `audit-test-transcript.log`, `audit-regression-transcript.log`. The runtime JSON includes independent fixture CWDs with timestamped audit snapshots.

## Residual scope

General CDB reconnect/disconnect/fatal-error parity, every caller's SQL and audit predicate, production catalog schemas, arbitrary concurrency and GUI/log flush behavior remain separate work. The normal-file audit is intentionally extra. Full matching-original Main player-drop/client flow byte comparison remains scheduled after those client flows are ready. Audit existence alone cannot prove Item success or atomicity.
