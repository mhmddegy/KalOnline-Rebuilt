# EventSave37: bounded F5 persistence acceptance

Canonical `CSocket::EventSave` now preserves the matching F5 operation-local CDB and aliased count destination. Debug/Release Win32 builds pass with zero warnings/errors and EXE/PDB/MAP. Original F5 and both rebuilt images each pass the same12-frame direct SQL scope. [Three-cohort proof](../reverse/mora-data37-runtime-integration.json).

The wire is PID DWORD, count BYTE and five-byte Type BYTE/nF1 DWORD rows. F5 dispatcher4119E5 reads`db`, retains the tail and calls4174F0. This is command opcode37; it is outside the below31 PID-low-byte queues. A same-PID Data1 fence is not its completion signal.

The owner constructs one local CDB before the loop and retains it through all SQL attempts. `417567` binds the count argument itself for SELECT COUNT(*), while original Bind41B1CA first clears that destination. Fetch therefore replaces the next loop bound. Ordinary unique PID/Type data processes only the first nonempty input row, even when count2 was sent. Count0 ignores the tail. No delete, ownership/Player existence check, transaction, direct response or LogDb audit is added.

SQL remains exactly:

```sql
SELECT COUNT(*) FROM Event WHERE PID=%d AND Type=%d
UPDATE Event SET nF1=%d WHERE PID=%d AND Type=%d
INSERT INTO Event VALUES (%d,%d,%d)
```

Only successful Execute+Fetch with positive count takes UPDATE. Every other result takes the INSERT attempt. Reset precedes either write; its return value is ignored. The rebuild uses a local CDB, explicitly zeros/binds the same count argument as four-byte SQL_C_LONG, and leaves the existing bounded tail parser in place.

The accepted Original/Debug/Release scope preserves raw0/1/80000000/FFFFFFFF ticks without rebasing, count0, count2first-only, a nullable owner update, absent Player PID/PID0 insertion, foreign raw/NULL rows and omitted Event types. Whole seeded Player29/Item17/Skill/Quest/MLM/BuffRemain/Mail remain identical; Log stays empty. Each image has nine positive committed mutations and exact full old/new receipts. CHECK-rejected UPDATE and INSERT are proved independently by two owned-database/process/constraint/SQL-text-bound XE547 events, with zero capture drops.

Completion uses committed same-transaction Event-trigger receipts followed by an ordinary pending-command shutdown drain and exact after-exit SQL checks. Each image exits0 and leaves its catalog,32-bit DSN and unique XE session absent. Historical28-role comparisons and restored journals pass. No sleeps, global command serialization or PID fence are substituted for completion.

F5 LOG_ERR40DCE0 has five NOP bytes at40DCF4 instead of a logging dispatch call. The original emits no application error file for these failures; current rebuilt images retain their existing error logs. This is an explicit logging difference, outside the matched SQL/state scope. The failed first error-file expectation and later SQLcmd-quote fixture failure remain preserved separately; neither is relabeled PASS. SQLcmd now reads owned UTF8 input files, and the exact XML query was verified read-only before the accepted run.

Remaining: full Data1 Event bit4/count/cursor/NULL loading, SELECT-failure fallback injection, held/concurrent/abort cases and broader Data audit. Duplicate SQL counts can exceed the original supplied tail; original primitive-reader overread is not emulated by the bounded rebuild. Main's complete Mora reward/retirement/real reload SQL flow is separate. These controls establish no whole-Data or whole-server1:1 claim.
