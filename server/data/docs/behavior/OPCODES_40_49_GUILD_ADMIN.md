# Opcodes 40-49: Guild Admin

Source evidence:

- Dispatch: `CSocket::Process(DBPACKET*)` at `0x410f10`
- Case `40`: `0x411ab4`, `ReadPacket("ddd")`, `CSocket::GuildSecedeCheck` at `0x417850`
- Case `41`: `0x411aff`, `ReadPacket("ds")`, `CSocket::GuildSameNameCheck` at `0x417950`
- Case `42`: `0x411b3c`, `ReadPacket("ds")`, `CSocket::GuildCreate` at `0x417a00`
- Case `43`: `0x411b79`, `ReadPacket("dd")`, `CSocket::GuildConflux` at `0x417ab0`
- Case `44`: `0x411bb6`, `ReadPacket("d")`, `CSocket::GuildSecederDelete` at `0x417b40`
- Case `45`: `0x411be5`, `ReadPacket("dd")`, `CSocket::GuildSeceder` at `0x417ba0`
- Case `46`: `0x411c22`, `ReadPacket("dbd")`, `CSocket::GuildAppointment` at `0x417c20`
- Case `47`: `0x411c6e`, `ReadPacket("dd")`, `CSocket::GuildDissolution` at `0x417c90`
- Case `48`: `0x411cab`, `ReadPacket("dbs")`, `CSocket::GuildTitleChange` at `0x417d20`
- Case `49`: `0x411cf7`, `ReadPacket("ds")`, `CSocket::GuildTodayMessageChange` at `0x417e50`

## Responses

- Opcode `40` writes response opcode `10` (`D2S_GUILD_SECEDECHECK`) with format `ddd`.
- Opcode `41` writes response opcode `11` (`D2S_GUILD_SAMENAMECHECK`) with format `dbs`.
- Opcodes `42..49` perform DB mutations only and do not write direct response packets in the recovered handlers.

## SQL Summary

- Secede cooldown:
  - `SELECT Date FROM GuildMember WHERE GID=0 AND PID=%d`
  - when expired or bypassed by `System` flag bit `0x100`: `DELETE FROM GuildMember WHERE PID=%d`
- Same-name check:
  - `SELECT COUNT(*) FROM Guild WHERE Name='%s'`
- Guild create:
  - `INSERT INTO Guild VALUES (...)`
  - `INSERT INTO GuildMember VALUES (%d,%d,%d,1,0)`
  - `UPDATE Player SET GID=%d WHERE PID=%d`
- Guild join/conflux:
  - `INSERT INTO GuildMember VALUES (%d,%d,%d,1,0)`
  - `UPDATE Player SET GID=%d WHERE PID=%d`
- Seceder:
  - `UPDATE GuildMember SET GID=0, Date=%d WHERE PID=%d`
  - `UPDATE Player SET GID=0 WHERE PID=%d`
- Appointment:
  - `UPDATE GuildMember SET Class=%d, Date=%d WHERE PID=%d`
  - F5 SHA256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`: dumpbin confirms local CDB constructor `417C41`, update `417C62`, destructor `417C74`, no response/audit. Rebuild uses operation-local CDB. Pending disposable `-VerifyGuildAppointmentPersistence` exercises rank bytes, signed dates, multiple rows with the same PID, independent sentinels and no reply; no runtime result claimed until run.
- Dissolution:
  - `DELETE FROM Guild WHERE GID=%d`
  - `UPDATE GuildMember SET GID=0, Date=%d WHERE GID=%d`
  - `UPDATE Player SET GID=0 WHERE GID=%d`
- Title changes update `Leader`, `SubLeader`, `Centurion`, `Ten`, `Regular`, or `Temp` based on class `1..6`.
- Today message:
  - `UPDATE Guild SET TodayMessage='%s' WHERE GID=%d`

## Notes

- Guild create uses the original legacy encoded default title bytes recovered from the raw string at `0x42e248`.
- SQL ownership lives in `GuildService`; response packet writes stay in `CSocket`.

## Remaining Verification

- [ ] Golden-trace response bytes for opcodes `40` and `41`.
- [ ] Confirm the recovered default guild title bytes render identically on the target database/codepage.
- [ ] Golden-trace SQL text and log behavior for all guild-admin cases.

## Data49 parameter-binding change

Data48 title updates also use an operation-local CDB with a bound VARCHAR value and six fixed rank columns. Both rebuilt Win32 configurations pass guarded disposable SQL tests for all ranks, punctuation, boundaries, foreign sentinel and no reply; [proof](../reverse/guild-title-sql/README.md). The Original interpolates text into SQL, so quoted text has an intentional compatibility difference.

The confirmed F5 input has SHA-256 `F5C6EEDCCA5759E5788DF0559D7FB35404E897125B7ED87F4067C10AC61B0EA3`. Its function `0x417E50` pushes the raw SQL format string at `0x42E5B0`; [PE capture](../reverse/guild-message-parameter-binding-evidence.json) records its bytes. The original embeds the message inside a quoted SQL literal, so quote-containing input can change or invalidate SQL. The rebuilt handler uses an operation-local `CDB` and binds message bytes as a VARCHAR parameter. This is an intentional behavior change for quote/SQL-shaped text; original runtime behavior and exact diagnostic differences remain unverified. The handler still sends no reply.

The guarded disposable integration fixture passed Debug and Release with plain, apostrophe, SQL-shaped, 180-byte and empty texts, a second-guild sentinel and no reply. It compares exact length and SHA-256 of stored bytes. [Evidence](../reverse/guild-message-sql/README.md). The first observer failed at 180 bytes when sqlcmd truncated displayed hex; its failure is retained, and the corrected observer checks the entire stored value. Use the fixture only under the shared guarded-image policy.
