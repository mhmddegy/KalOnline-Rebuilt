# General inventory quantity writes

The original Main uses the loaded item's definition and state when a server action consumes a unit. `CPlayer::FindItem` walks the inventory in signed IID order at `0x45D1E0`. It checks the definition index and the signed available count at `0x45D24F–0x45D252`. The virtual quantity update runs from `0x45DA90`. A result of zero removes the item from the loaded inventory.

`CItemGeneral::UpdateNum` at `0x42D6E0` examines the definition's plural flag and uses the current signed count plus the delta. For a standard one-unit consumption, it sends client opcode 9 with `ddb` at `0x42D73A` or `0x42D797`. Those fields contain the IID, the remaining count, and the reason. It then issues the matching DataSvrT write.

| Outcome | Main address | Data opcode and payload |
| --- | --- | --- |
| Positive remainder | `0x42D769` | Opcode 8, 18 bytes including the header. `ddwdb` contains IID, item owner PID, definition index, signed delta, and reason. |
| Last unit | `0x42D81E` | Opcode 3, 30 bytes including the header. `ddwdbddd` contains IID, item owner PID, definition index, prior count, reason, version byte shifted left by eight, and two zero dwords. |

Reason 50 enters an ownership-transfer branch with a different database opcode. Nonstackable items go through the base updater at `0x426C10`. The direct quantity-write contract here covers a one-unit stacked change with a standard reason. The client has no direct request for this write.

DataSvrT applies both operations by IID. Its `UpdateItemNum` handler at `0x414200` adds the signed delta and suppresses the quantity log for reason 9. Its delete handler at `0x413E80` removes the IID and logs a successful deletion. Both original handlers are quiet on the connection. The IID is a global row key and the PID fields in these frames are audit fields. Main owns selection from the server-side inventory. Both handlers construct an operation-local `CDB`, at `0x414221` and `0x413EE1` respectively. [DataSvrT update contract](../../../DataSvrT/docs/behavior/OPCODES_04_10_ITEM_SKILL.md) · [DataSvrT delete contract](../../../DataSvrT/docs/behavior/OPCODE_03_DELETEITEM.md)

The confirmed Main executable matches the active IDB at `0x42CF40–0x42CFA3`, `0x42D6E0–0x42D856`, `0x426C10–0x426CF4`, `0x45D1E0–0x45D262`, and `0x45DA90–0x45DB3A`. The confirmed Clean Repack Data executable dispatches opcode 3 at `0x411001–0x411067` and opcode 8 at `0x411199–0x411201`. The relevant code in the Data IDB archive agrees on the decoded field order and SQL behavior. Its input executable was unavailable for direct byte comparison.

## Rebuilt verification

Both Win32 Main component suites exercised the production DB socket writer and matched the complete request bytes, including a high-bit IID, signed delta, prior count, and version word. The writer declined empty and out-of-range stacks, a missing owner, nonstackable items, and the separate transfer reason. It accepts an already resolved server-owned item and reports whether the DB queue accepted the request.

Both rebuilt DataSvrT configurations passed the disposable SQL fixture after commit `3fe96c2` restored operation-local statements. The direct fixture checked positive remainders, deletion by exact IID, unchanged other-owner and bootstrap rows, and socket silence. The info log held the reason-7 writes and the delete version value `50432`. The reason-9 decrement produced no quantity log. The normal saved-destination action now exercises the General updater in both Win32 harnesses and verifies a one-unit debit with both rebuilt DataSvrT configurations. Matching-original runtime comparison remains open. [DataSvrT fixture](../../../DataSvrT/tests/integration/README.md#item-consumption) · [Saved destination creation](SAVED_DESTINATION_EDITS.md#creation-prerequisites-and-acknowledgment)

Storage deposits use the currency class's quantity updater. Both Win32 harnesses verified the distinct exact-depletion write, which carries three zero audit dwords, and the four rebuilt sibling pairings verified the positive-remainder fee. [Storage fee](STORAGE_TRANSFERS.md#whole-deposit-from-the-client)
