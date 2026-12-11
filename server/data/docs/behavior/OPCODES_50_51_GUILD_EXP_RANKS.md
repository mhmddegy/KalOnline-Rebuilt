# Opcodes 50-51: Guild Exp And Rank Permissions

Source evidence:

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`
- Case `50`: `0x411d34`, `ReadPacket("ddd")`, handler `GuildAddExp` at `0x417ec0`
- Case `51`: `0x411dbc`, `ReadPacket("dddddd")`, handler `GuildSetRankPermissions` at `0x418020`

## Opcode 50: GuildAddExp

- Packet: `ddd`
  - `d`: guild id
  - `d`: player id
  - `d`: exp delta
- SQL:
  - `UPDATE Guild SET Exp=Exp+%d WHERE GID=%d`
- Log:
  - `LOG_DB(0, 32, playerId, guildId, 0, exp, 0, 0, 0)`
- Matching F5 SHA256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`, independently verified with dumpbin: `417EE1 E8 DA A7 FE FF` constructs local CDB; `417EFE E8 2D A8 FE FF` performs the update; `417F1E E8 ED 5D FF FF` logs; `417F30 E8 BB A7 FE FF` destroys the CDB. The rebuild now retains a caller-owned local statement through the audit.
- Pending standalone `Invoke-TeleportAckTests.ps1 -VerifyGuildExperiencePersistence` sends positive and negative deltas and a missing guild, observing the post-update value at audit insertion and preserving a foreign row. No runtime or concurrency result is claimed until run.

## Opcode 51: GuildSetRankPermissions

- Packet: `dddddd`
  - `d`: guild id
  - `d`: `SubLeaderAble`
  - `d`: `CenturionAble`
  - `d`: `TenAble`
  - `d`: `RegularAble`
  - `d`: `TempAble`
- SQL:
  - `UPDATE Guild SET SubLeaderAble=%d, CenturionAble=%d, TenAble=%d, RegularAble=%d, TempAble=%d WHERE GID=%d`

## Ownership

- Dispatch remains in `DBSocket.cpp`.
- SQL lives in `GuildService`.
- `GuildAddExp` keeps the original `LOG_DB` side effect in `CSocket` because logging is socket/server behavior in the current rebuild.

## Remaining Verification

- [ ] Golden-trace opcode `50` SQL and `LOG_DB` ordering.
- [ ] Golden-trace opcode `51` SQL argument order.

Data50 local statement lifetime and direct signed update/audit behavior now pass the bounded Original/Debug/Release disposable SQL fixture; see [proof](../reverse/guild-exp-sql/README.md).
