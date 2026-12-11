# Data17 property statement ownership

Canonical Data restores only `CSocket::UpdateItemXValue` ownership and result handling. Matching F5 evidence was captured before editing in Main commit eef58d2 and is retained in [the static snapshot](../reverse/data17-statement-evidence.json). Both full Win32 rebuilds pass. [Runtime proof](../reverse/data17-statement-runtime.json) separates matching-Original property behavior from the rebuilt clear contract.

Opcode17 decimal (`0x11`) parses `ddbbb`: IID,PID,propertyType,XValue,clearInfo. The three byte fields are zero-extended. Types9/10/15/27/28 select XHit/XDodge/XDefense/XAttack/XMagic; exact SQL remains `UPDATE Item SET [column] = %d WHERE [IID] = %d`. PID is audit metadata,not a SQL owner predicate. Unsupported types produce no SQL,audit or clear.

Original414AA0 constructs local CDB414AC1 before selecting the type. All recognized Execute calls414B08/414B23/414B3E/414B59/414B74 flow into LOG_DB414BA9 without checking success:

```text
9|21|PID|0|IID|propertyType|XValue|0|0
```

Any nonzero clear flag then calls UpdateItemInfo414E10 at414BCA with Info64,setFlag0 and the address of propertyType as the tail. The outer local survives through the nested call and audit,then is destroyed414BD9. Unknown types destroy414B88 instead. The rebuild now constructs local CDB/local ItemService,recognizes the five selectors independently of Execute's bool,and preserves the unconditional property audit plus optional clear. ItemService SQL is unchanged. No global serialization,Open,transaction,new PID filter or Data21 rewrite was added.

## Matching Original property acceptance

Guarded `Invoke-Data17Tests.ps1 -Contract PropertyOnly` passes hash-verified F5 Original and fresh canonical Debug636F42D2/Release8B18B8A3. All three send identical recorded frames and produce identical full17-field item snapshots and eight complete nine-field SQL audits,in insertion order:

- All five properties,including byte0/255,update the exact field with clearFlag0.
- Six unsupported selectors0/8/11/26/29/255 with clearFlag1 remain silent and change no row or audit.
- A mismatched actor still updates the supplied foreign IID,as the original IID-only SQL does; other metadata remains exact.
- CHECK rejection of XHit201 leaves its prior value0 intact while still recording requested201 in the unconditional9/21audit. The connection remains usable and silent.
- Missing IID6756 still produces its recognized property audit. Existing IID6500 shares its original low-byte queue key100 and fences completion.

The no-op DB8/reason9 completion frame uses the original same-IID queue and a disposable SQL trigger marker; it adds no item audit. This proves unknown/failure completion without arbitrary waits or relaxed fields. All ordinary exits0,complete baseline resets,immediate locked private-image restoration audits and independent catalog/DSN cleanup pass.

## Explicit Original short-clear discrepancy

The archived Data IDA decompile calls format42CA7C `b`. Fresh matching F5 bytes instead contain NUL. The initial static manifest already recorded the empty string,but its narrative incorrectly treated the archived alias as fresh literal evidence. Rejected Original trace047cba6a8801428abd564553e4695b5d is preserved: property10 and Info200→136 match,while9/44 reason is0 rather than10. Offline ReadPacket core41C860 maps NUL selector0 to41CA74 and returns without writing a destination. No explicit initialization of the handler's reason byte is visible before its read. This is an unresolved field,not a deterministic0 rule. No uninitialized-value emulation was added. [Raw discrepancy,parser bytes and rejected trace](../reverse/data17-original-clear-discrepancy.json).

Fresh F5 also has an empty literal at42CA4C where archived IDA names the Protect UPDATE; long format42C9BC remains `wddb`. Earlier Main protection SQL pairings prove rebuilt persistence only. Matching Original Data21 Protect persistence has not been tested. Main D7's independently recovered producer bytes do not settle these Data F5 consumer differences.

## Separate rebuilt clear acceptance

`-Contract FullRebuilt` passes Debug/Release with identical frames,full17-field snapshots and16 complete nine-field SQL audits. It covers clearFlag1/2,property failure with clear1 and0,9/21 before9/44,standalone short Data21 reason130 and missing-IID clear. The explicit-byte parser preserves the requested reason and InfoAND behavior; this is rebuilt verification,not matching-F5 clear-reason parity. The observer rejects FullRebuilt on the F5 hash rather than normalizing or omitting the divergent field.

All seven disposable catalogs/DSNs,including prelaunch SQL setup failure and stopped Original mismatch,were independently absent. Prior canonical EXE/PDB/MAP outputs are hash-preserved under ignored obj. No reference file,IDB,firewall rule/profile or credential store was changed.

Direct independent-key held-SQL/concurrency,malformed packets,Original short reason/Protect persistence and other shared families remain unresolved. The local lifetime is statically recovered; sequential controls do not establish general concurrency parity. Full Data parity remains open.
