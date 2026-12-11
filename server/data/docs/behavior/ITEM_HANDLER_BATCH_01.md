# Item Handler Batch 01

Implemented from IDA evidence for compact item-update opcodes in `CSocket::Process(DBPACKET*)`.

| Opcode | Handler | Original address | Packet format | SQL / behavior |
| ---: | --- | --- | --- | --- |
| `18` | `UpdateItemCurEnd` | `0x414C20` | `ddb` | `UPDATE Item SET [CurEnd] = %d WHERE [IID] = %d`; `LOG_DB(9,23,PID,0,IID,CurEnd,0,0,0)` |
| `21` | `UpdateItemInfo` | `0x414E10` | `dddb` + tail | Set branch: `UPDATE Item SET [Info] = [Info] \| %d WHERE [IID] = %d`; optional `UPDATE Item SET [Protect] = %d WHERE [IID] = %d`; clear branch: `UPDATE Item SET [Info] = [Info] & %d WHERE [IID] = %d`; `LOG_DB(9,44,...)` |
| `28` | `UpdateItemUpgrade` | `0x414F80` | `ddbb` | Type `1`: `UPDATE Item SET [UpgrRate] = %d WHERE [IID] = %d`; type `2`: `UPDATE Item SET [UpgrLevel] = %d, [UpgrRate] = 0 WHERE [IID] = %d`; `LOG_DB(13,46/47,...)` |

## Compatibility Notes

- SQL text and branch conditions match current decompiler/disassembly evidence.
- `LOG_DB` and `LOG_ERR` are currently compatibility log surfaces routed through `system::Logger`; exact original log file naming/format remains pending.
- `UpdateItemInfo` preserves the original protect-number error condition: `(((Info & 0x40) == 0 || !Protect) && (Info & 0x7FF00) == 0)`.
