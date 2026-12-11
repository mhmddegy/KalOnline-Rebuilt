# Opcode 03 - DeleteItem

## IDA Evidence

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`, case `3` at `0x411001`
- Handler: `CSocket::DeleteItem` at `0x413e80`
- Packet format: `ddwdbddd`
- SQL string: `DELETE FROM Item WHERE [IID] = %d`
- Focused disassembly: `docs/reverse/function-413e80-deleteitem-disasm.json`
- Decompile: `docs/reverse/function-413e70-deleteitem-decompile.txt`

## Packet Fields

The original dispatch reads fields in this order:

```text
d  itemId
d  logId1
w  logValue1
d  logValue2
b  logType
d  logValue3
d  logValue4
d  logId2
```

The original call site pushes the socket pointer as the first stack argument and caller-cleans `0x24` bytes, so IDA's member-style prototype is misleading. The observable behavior is mapped from the `ReadPacket("ddwdbddd")` locals plus the callee stack usage.

## SQL Behavior

On opcode `3`, the server deletes exactly one item row by IID:

```sql
DELETE FROM Item WHERE [IID] = %d
```

The first `d` packet field is the value used for `[IID]`.

## Log Behavior

If `ExecuteNoData` succeeds, the original emits:

```text
LOG_DB(1, logType, logId1, logId2, itemId, logValue1, logValue2, logValue3, logValue4)
```

This is equivalent to the original push order:

```text
LOG_DB(1, b, d2, d6, d1, w, d3, d4, d5)
```

No response packet is produced by this handler in the recovered case body.

The hash-confirmed Clean Repack PE constructs an operation-local `CDB` at `0x413EE1` before the SQL call at `0x413EFA`. The rebuilt `ItemService` uses a local statement for this operation. The disposable fixture checks last-unit removal, the unchanged unrelated item, socket silence, and the version field in the info log.

## Ownership Decision

`ItemService` owns the SQL mutation because this opcode is a pure item-table operation. `CSocket` owns packet parsing and compatibility logging because both are protocol-facing and tied directly to `CSocket::Process` evidence.

## Remaining Verification

- [ ] Confirm the semantic names for the six log fields against golden gameplay traces.
- [ ] Confirm `ExecuteNoData` success/failure behavior and diagnostics exactly match original ODBC traces.
- [ ] Confirm no hidden response or socket side effect exists outside the recovered handler body.
