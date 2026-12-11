# Statistics operation ownership

Status: recovered, implemented, and compared against the matching original on November 28, 2026. Original Clean Repack Data SHA-256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3` was independently rehashed and the complete `41AB20–41AB99` handler plus exact `42F658` SQL string remapped from PE sections before implementation. The active IDB remains Main; archived Data IDA is a lead, not a newly selected database. [Static evidence](../reverse/statistics-statement-evidence.json), [runtime results and retained artifacts](../reverse/statistics-statement-runtime.json).

Original `41AB41` constructs a stack-local CDB at `EBP−1C`, `41AB72` executes the seven signed `%d` values, and `41AB84` destroys it. No LOG_DB or reply exists in this handler. Keep the exact SQL/column order Knight, Mage, Archer, TotalUser, FishTrap, PrivateShop, Currency. The previous shared socket member in `CSocket::InsertStatistics` violated that ownership when another synchronous-key bucket ran concurrently. DB74's first payload byte supplies its bucket; a Knight `73` report differs from IID `5450`'s low byte `74` for DB4/5.

Acceptance captured before code:

1. Match Original/Debug/Release 31-byte report frames for a singleton, mixed class/mask/negative currency, and signed int boundaries. Exact Statistics rows/order, no acknowledgment, no SQL Log and unchanged foreign Player/Item metadata.
2. Reject one report with a disposable SQL CHECK constraint, then accept a later report; failure remains silent and does not poison the next operation.
3. Hold a Knight `73` Statistics INSERT inside a five-second trigger, observe its uncommitted `Done=0` signal through NOLOCK, then send DB4/DB5 for owned IID `5450` on the same TCP stream. Both wear writes must finish while Done remains zero. The delayed row must subsequently commit exactly once. Preserve all raw item metadata, foreign IID `5451` and Player sentinels. Require the pre-fix rebuild to fail this deterministic concurrency contract; do not infer ownership from healthy sequential success.
4. Build full Debug/Release Win32 with PDB/MAP and run focused comparisons using disposable databases/DSNs and loopback peers. Preserve all original inputs and record hashes/logs/artifacts before committing.

Only DB74 operation ownership changes. Other shared Data handlers and global queue/failure/concurrency semantics remain independently owned; this is not whole-Data parity. The already verified Main hourly reports and direct 20:00 SQL process composition have their own exact source snapshots.

## Verified implementation and comparison

`CSocket::InsertStatistics` now constructs a local `database::CDB`, executes the recovered SQL, and destroys the local statement on return. It does not reset the socket member, add SQL audit records, send a reply, retry a rejected INSERT, or change queue keys. The seven signed arguments and exact SQL literal are unchanged.

Before changing production code, a copied matching original passed the held-Statistics test, while a hash-bound copy of stable `2ef959c` Debug failed: the visible SQL state remained `Done=0, WearCount=0` throughout the three-second observation window, and that old Debug process later exited with access violation `0xC0000005`. Repeated old Debug and Release controls both fail the same overlap assertion; the old Release shuts down normally but has no wear writes. These failures are preserved, not treated as matching-original behavior. No stable executable was rebuilt or replaced.

The final Original/Debug/Release comparison sends nine frames on one ordinary loopback TCP connection: seven 31-byte DB74 reports, then DB4 and DB5. One report is rejected by the disposable Currency CHECK; the other six rows match exactly in arrival order. Cases cover singleton counts, mixed fields, all-negative values, signed 32-bit limits, and a same-key valid report after rejection. Wire silence is checked after the healthy/failure groups and after concurrency. The version handshake's dynamic timestamp is retained raw and validated structurally rather than compared literally.

For concurrency, Knight `73` selects queue key `73`; owned IID `5450` selects key `74`. The SQL trigger records an uncommitted `Done=0`, waits five seconds, then changes it to `1`. Both exact wear events `5450:0→1→0` must be visible while the same signal remains `0`, within a three-second bound. Original and both corrected builds meet that requirement, then commit exactly one delayed Statistics row. There are no SQL Log rows, foreign Player/Item changes, or metadata changes. All three passing processes exit normally with code zero. After capturing raw final rows, each fixture verifies the complete initial Player/Item rows plus empty report, signal, event, Log and Mail tables, and removes only its own catalog and 32-bit DSN. An expected old crash may leave a late owned wear value; that raw state is retained before the disposable owned row is restored.

Both full Debug and Release Win32 solution builds pass with zero warnings/errors and EXE/PDB/MAP artifacts. Existing skill ownership tests pass all 24 markers across both builds, SQL audit tests pass two markers, and teleport/friend/item/storage/Strength tests pass 22 markers. The repository has no separate native unit-test executable; these focused checks execute the actual native server through its normal GUI startup, TCP dispatch, SQL and shutdown paths. The new standalone PowerShell runner has no MainSvrT plugin or test-library dependency.

Reproduce with PowerShell 7 and disposable SQL permissions:

```powershell
./tests/integration/Invoke-StatisticsOwnershipTests.ps1 -Executable ./bin/Win32/Debug/DBSvrT.exe, ./bin/Win32/Release/DBSvrT.exe
```

The matching `DBServer - 2.exe` uses the same runner and receives a fingerprint check before copying and launching. `-ConcurrencyOnly -ExpectOwnershipFailure` is reserved for the old, hash-recorded counterexample; a corrected build must use the default passing contract. Cross-queue ownership in other Data handlers, broader CDB failure behavior, and Main gameplay interoperability remain separate audit work. Next: parent review/integration of this isolated Data commit, followed by the parent-owned combined Main/Auth/Data regression against the reviewed Data images.
