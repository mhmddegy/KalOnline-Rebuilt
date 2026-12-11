# Opcodes 70-71: Teleport

Source evidence:

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`
- Case `70`: `ReadPacket("dd")`, handler `CSocket_LoadTeleport` at `0x41a5b0`
- Case `71`: `ReadPacket("dbs")`, handler `CSocket_ProcessTeleport` at `0x41a750`

## Opcode 70: LoadTeleport

- Dispatch packet: `dd`
  - `d`: request id
  - `d`: player id
- Response opcode: `22`
  - Evidence: `*((_BYTE *)Src + 2) = 22` at `0x41a5e7`
- Response prefix: `db`
  - `d`: request id
  - `b`: fetched row count
- SQL: `SELECT * FROM Teleport WHERE [PID] = %d`
- The Clean Repack handler constructs its `CDB` on the stack at `0x41A5FE` and passes that object to the query at `0x41A65D`.
- Column binding/order:
  - Skip column 1 (`PID`)
  - Column 2: `LocName`, bound char buffer length `21`, emitted with `PutString`
  - Column 3: map byte, emitted as `unsigned char`
  - Columns 4-6: three `int` coordinates
- Per-row payload: `s b d d d`

## Opcode 71: ProcessTeleport

- The Clean Repack PE constructs a local `CDB` at `0x41A771` for the insert, delete, and rename branches. The rebuilt handler uses one statement per operation.
- Dispatch packet prefix: `dbs`
  - `d`: player id
  - `b`: mode
  - `s`: current location name

Mode `0`: insert

- Body: `bddd`
  - map byte, x, y, z
- SQL: `INSERT INTO Teleport VALUES ( %d, '%s', %d, %d, %d, %d)`
- Uses `CDB::ExecuteInsertUnique`; original success is return value `0`.
- Response opcode: `23` (`SetTeleport`)
- Response format: `dbbs`
  - `d`: player id
  - `b`: fixed `0`
  - `b`: success byte (`inserted == 0`)
  - `s`: current location name

The Clean Repack `DBServer - 2.exe` has SHA-256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`. Its insert path converts the signed SQL result to `result == 0` at `0x41A7ED–0x41A7FE`, pushes the format string `dbbs` from `0x42F30C` at `0x41A807`, and pushes opcode `0x17` at `0x41A80C`. The call at `0x41A812` reaches the writer at `0x410EA0`, which stores the opcode byte at offset two at `0x410EC0`. The matching Main executable dispatches opcode `23` to the save-result path at `0x40D6DD` and the list opcode `22` to `0x40D65E`.

Mode `1`: delete

- Body: none
- SQL: `DELETE FROM Teleport WHERE [PID] = %d AND [LocName] = '%s'`
- No response packet in the original handler.

Mode `2`: rename

- Body: `s`
  - new location name
- SQL: `UPDATE Teleport SET [LocName] = '%s' WHERE [PID] = %d AND [LocName] = '%s'`
- No response packet in the original handler.

## Verification

- Debug and Release Win32 passed exact insert-success and duplicate-failure reply checks with a disposable SQL catalog. The lookup used a request ID distinct from the character ID and returned opcode `22` with the first insert's map and coordinates. The final SQL read confirmed one unchanged row. [Fixture procedure](../../tests/integration/README.md#saved-destination-insert)
- The rebuilt Main Win32 harnesses used the real Data peer create write on both DataSvrT builds. The disposable catalog kept the first coordinates after the duplicate write and preserved another owner's same-name row. Rename and delete also passed in the same run.
- The rebuilt lookup owns its statement. In a two-worker Main entry trace, the concurrent mailbox list reset the shared socket statement and produced an ODBC `HY010` fetch error instead of the populated saved-destination list. The local statement matches the recovered handler ownership.
- The two-worker fixture sent six pairs of adjacent DB opcode `70` and `30` requests in each Win32 configuration. Every pair returned both populated frames with exact bytes in an allowed order. Neither run logged `HY010` or `24000`. [Fixture procedure](../../tests/integration/README.md#saved-destination-insert)
- [ ] Golden-trace opcode `70` response bytes for multiple Teleport rows and row counts above `255`.
- [ ] Compare the matching original's opcode `71` fresh and duplicate insert replies at runtime.
