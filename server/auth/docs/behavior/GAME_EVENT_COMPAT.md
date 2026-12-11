# Game Server Event Dispatch

Wire opcode 11 reaches the jump table branch at `0x416E13` and calls `CSocket::ProcessEvent` at `0x4193D0`. Requests start with `bdd` for subtype, request ID and UID. Subtype 1 appends a NUL-terminated card ID. Subtype 3 appends a dword sponsor UID. Other subtypes are silent. No System flag gates these branches.

Replies use opcode 7 and `dbbb` for request ID, subtype, result and reward. The UID fields are interpreted as signed integers when formatting SQL.

| Subtype | Condition | Result | Reward |
| --- | --- | ---: | ---: |
| 1 | Card query or fetch fails | 0 | 0 |
| 1 | Fetched Used equals 1 | 1 | 0 |
| 1 | Remark query or fetch fails, or Remark is at least 5 | 2 | 0 |
| 1 | Card and allowance checks pass | 3 | Card reward byte |
| 3 | Recipient Info query or fetch fails | Silent | |
| 3 | Recipient Info bit 0 is already set | 1 | 4 |
| 3 | Sponsor count is zero, or query or fetch fails | 1 | 5 |
| 3 | Recipient and sponsor checks pass | 1 | 9 |

The card branch binds reward and used as bytes, then resets and binds Remark as a long. On the success path it resets, increments Remark, resets again and sets Used to 1. The sponsor branch binds Info as a byte, resets and binds a long for the sponsor count, then resets before each update. It sets the recipient's Info bit 0 and increments the sponsor's Temp. Both branches keep the statement alive through reply submission. The original ignores both update results in each success path. It performs separate statements without a transaction.

The rebuild bounds the request reads. A missing NUL or incomplete dword gives no reply. Card IDs containing a quote or producing an oversized SQL statement return the missing-card result without SQL. The original lacks those checks.

The disposable fixture compares every reply branch and persisted state. An injected Remark failure verifies the original sequence of attempting to consume the card and returning the success reply. Original-executable traces, concurrent requests and additional database failure timing remain open.

## Failed Event Writes

The native card branch executes the Remark and Used updates at `0x419560` and `0x41957D`. The sponsor branch executes the Info and Temp updates at `0x4196D8` and `0x4196F5`. Both branches proceed to the success reply after the second update without testing either result. See the [IDA instructions](../reverse/function-4193d0-disasm.json).

The Debug and Release Win32 `-VerifyEventAccountingOdbc` fixture uses disposable SQL Server tables with constraints that independently reject three updates. The card consumption failure leaves the card unused while the user's Remark increments and the game receives result 3 with the expected reward. A rejected recipient Info write leaves the recipient unchanged but still increments the sponsor's Temp. A rejected sponsor Temp write leaves the sponsor unchanged but keeps the committed recipient Info bit. Both sponsor attempts return reward 9. A repeat after the sponsor failure returns the already-registered reward 4. Each rejected statement logs its exact SQL with SQLSTATE `23000`. Native runtime comparison remains open. See the [fixture](../../tests/parity/verify-billing-pending.ps1).
