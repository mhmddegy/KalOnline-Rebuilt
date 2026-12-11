# Data19 prefix statement ownership

Only `CSocket::UpdateItemPrefix` changes ownership. A handler-local CDB and local ItemService replace the member service call; their scope includes the existing unconditional audit and optional nested Info clear. Upfront matching-F5 evidence was committed in Main87ffcc7 before this edit and is retained in [the static snapshot](../reverse/data19-statement-evidence.json). Both full Debug/Release Win32 rebuilds pass with PDB/MAP. Original/Debug/Release strict PrefixOnly and both rebuilt FullRebuilt contracts pass; [exact input/runtime proof](../reverse/data19-statement-runtime.json) keeps their scopes separate.

## Recovered contract

Data opcode19 (`0x13`) dispatch41155E..4115B9 parses intact `ddbb` at411583: IID DWORD,PID DWORD,newPrefix BYTE,clearInfo BYTE. Both bytes are zero-extended before the four-argument call414CB0; framed size13. No response is emitted. PID is audit metadata,not an SQL owner predicate or prefix-registration lookup.

The handler constructs stack-local CDB414CD1,executes the intact string42C924 at414CEE:

```text
UPDATE Item SET [Prefix] = %d WHERE [IID] = %d
LOG_DB(9,27,PID,0,IID,newPrefix,0,0,0)  //414D0E
```

No Execute-result gate intervenes. Any nonzero clear flag takes414D16's branch. Local DWORD255 is written414D1C and passed at414D36 to UpdateItemInfo with Info64,set0. The outer CDB remains alive through the nested handler and audit,then is destroyed414D45. Constructor4026C0 borrows a configured pooled connection; destructor4026F0 cleans statement state and returns its node. No Open,global execution lock,transaction,retry,new SQL predicate or unrelated handler change was added.

## Original consumer limitation

The internal tail255 does not prove matching-Original clear audit255. F5 format42CA7C is empty; its ReadPacket core returns without assigning the clear-reason byte. InfoAND SQL42CA80 remains intact and audit9/44 follows it unconditionally,but the exact reason remains unresolved. Canonical Data deliberately retains its explicit-byte deterministic rebuilt contract. No uninitialized-value emulation,constant0 rule,field omission or normalization is introduced. The separate empty Protect SQL42CA4C concerns Data21's long set branch and is unchanged here.

## Verified focused acceptance

Guarded `Invoke-Data19Tests.ps1 -Contract PrefixOnly` ran matching Original first,then fresh Debug11E9E7A3/ReleaseD9A7B295. All three match identical frames,all17 item-field stage rows,unchanged player PID/UID/marker rows and seven complete ordered nine-field audits. Prefix0/7/8/255,sequential writes,foreign actor suppliedIID,absent IID and Prefix201 CHECK failure all pass with silence. Prefix201 leaves prior255 intact while the unconditional9/27 audit still records requested201. Missing6756 shares original low-byte queue100 with existing6500; ordinary no-op DB8/reason9 plus disposable trigger fences completion without an extra item audit.

Separate `-Contract FullRebuilt` passes both builds with identical frames/full rows and13 complete audits. Successful clear flags64/2 and Prefix201 SQL rejection still produce Info200→136,exact9/27 then9/44reason255. F5 is rejected for this contract; it is rebuilt verification only. All five ordinary exits0 and complete disposable baselines pass. Sources/snapshots and prior EXE/PDB/MAP backups match. Immediate post-finalizer audits held each own exclusive slot and canonical manifest read lease while confirming old SHA,UTC timestamp ticks,attributes and zero slot processes. All five catalogs/32-bit DSNs were independently absent. No extra runtime fixtures or Money/version regressions were run.

Direct independent-key held-SQL/concurrency,malformed packets,Original short reason and full Data parity remain open. Main prefix source consumption/client rows and Auth interoperability are separate application-flow acceptance gates.
