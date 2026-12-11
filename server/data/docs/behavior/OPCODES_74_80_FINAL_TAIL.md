# Opcodes 74-80: Final Dispatch Tail

Source evidence:

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`
- Case `74`: `ReadPacket("ddddddd")`, handler `InsertStatistics` at `0x41ab20`
- Case `75`: `ReadPacket("dbb")`, handler `UpdatePlayerFaceHair` at `0x41aba0`
- Case `76`: `ReadPacket("ddd")`, handler `NoopCDBCommand` at `0x41ac30`
- Case `77`: `ReadPacket("dd")`, handler `CSocket_LoadEventPID` at `0x41ac50`
- Case `78`: `ReadPacket("dd")`, handler `UpdateEventPID` at `0x41ad20`
- Case `79`: `ReadPacket("ddd")`, helper `RestoreDeletedPlayer` at `0x41ad90`, then response at `0x41260c`
- Case `80`: `ReadPacket("d")`, inline SQL `EXEC RestoreRestUserItem %d` at `0x412656`

## Opcode 74: InsertStatistics

- Packet: `ddddddd`
- SQL: `INSERT INTO [Statistics] ([Knight], [Mage], [Archer], [TotalUser],[FishTrap], [PrivateShop], [Currency]) VALUES (%d, %d, %d, %d, %d, %d, %d)`
- No response packet.

## Opcode 75: UpdatePlayerFaceHair

- Packet: `dbb`
  - `d`: player id
  - `b`: face
  - `b`: hair
- SQL: `UPDATE Player SET [Face] = %d, [Hair] = %d WHERE [PID] = %d`
- Log: `LOG_DB(0, 52, playerId, 0, 0, face, hair, 0, 0)`
- No response packet.

## Opcode 76: NoopCDBCommand

- Packet: `ddd`
- Original constructs and destructs a `CDB` only; no SQL, log, or response packet was found.

## Opcode 77: LoadEventPID

- Packet: `dd`
  - `d`: player id
  - `d`: request id
- SQL: `SELECT Event FROM Event_PID WHERE [PID] = %d`
- Response opcode: `28` (`D2S_GUILD_DELPLAYER | 0x10`)
- Response format: `ddd`
  - player id
  - fetched event id, or `0` on miss
  - request id

## Opcode 78: UpdateEventPID

- Packet: `dd`
  - `d`: player id
  - `d`: event id
- SQL: `UPDATE Event_PID SET [EVENT] = %d WHERE [PID] = %d`
- No response packet.

## Opcode 79: RestoreDeletedPlayer

- Packet: `ddd`
  - `d`: request id
  - `d`: account id
  - `d`: player id
- SQL/result order:
  1. `SELECT COUNT(*) FROM Player WHERE [UID] = %d`
     - query failure or fetch miss returns `3`
     - count `>= 5` returns `1`
  2. `SELECT UID FROM PlayerDeleted WHERE [PID] = %d`
     - fetch miss returns `2`
  3. `UPDATE Player SET [UID] = %d WHERE [PID] = %d`
  4. `DELETE FROM PlayerDeleted WHERE PID = %d`
     - success returns `0`
- Response opcode: `30` (`D2S_GUILD_DELPLAYER | D2S_ANS_NEWPLAYER | 0x10`)
- Response format: `db`
  - request id
  - result code

## Opcode 80: RestoreRestUserItem

- Packet: `d`
  - player id
- SQL: `EXEC RestoreRestUserItem %d`
- No response packet.

## Remaining Verification

- [ ] Golden-trace opcode `77` response value and miss behavior.
- [ ] Golden-trace opcode `79` all result codes: `0`, `1`, `2`, and `3`.
- [ ] Confirm whether `NoopCDBCommand` was intentionally reserved or tied to side effects in original `CDB` construction.
