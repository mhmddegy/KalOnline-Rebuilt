# Unowned Castle startup rows

DB opcode 17 enters the Castle result handler at `0x40D56E`. It reads the one-byte record marker and calls `CCastle::Load` at `0x40D57D`. Under the Castle write lock, marker zero signals the startup event at `0x419B4C`. A nonzero marker reads three little-endian 32-bit fields at `0x419B99` through `0x419BC5`, then two byte fields at `0x419BDB` and `0x419BF9`.

The base frame is 18 bytes. After the three-byte framing header and marker, the five fields are Castle ID, guild ID, tax, tax rate, and gate limit. The handler inserts by Castle ID at `0x419C29`. A duplicate logs `CCastle::Load() castle insert error ( cid:%d )` and retains the first record. `CCastle::Stop` at `0x419AB0` releases the records and clears the map.

The original calls the standard and gate creation routines for an unowned record at `0x419D53` and `0x419D6C`. Their lookup tables contain only Castle ID 1 in the active IDB. The fixture uses synthetic ID 9001, guild ID zero, tax 22,136, rate 6, and gate limit 9. This exercises the database contract and record ownership without loading associated game objects.

The supplied original accepted the fragmented row `12 00 11 01 29 23 00 00 00 00 00 00 78 56 00 00 06 09` and logged the duplicate for the second copy. It issued no War request before the separate `04 00 11 00` terminator. After that frame, it emitted `03 00 3A`, accepted the empty War reply, reached readiness, and shut down normally.

Debug and Release matched the fragmented row, duplicate diagnostic, terminator gate, and normal shutdown. The rebuild owns the unowned base records until shutdown. The [War startup trace](WAR_STARTUP.md) exercises lookup against those records. Guild-owned rows and the original's object creation paths remain open.

The sibling interoperability fixture inserted the same synthetic row in a disposable SQL catalog. The rebuilt DataSvrT sent identical 18-byte frames followed by the terminator to the original and both rebuilds. Each reached readiness with the AuthSvrT listener and shut down with the same peer-close frames. The fixture verified that the Castle row was unchanged, War stayed empty, and the expected Mail cleanup ran.

## Owned startup row: bounded implementation

The matching-input IDB at `0x419C61–0x419CB7` checks the guild ID, handles marker 2 with the guild-error diagnostic, and passes the remaining row bytes directly to `0x411C80` with the guild ID and castle object. The guild loader at `0x411CFF–0x411E5F` decodes the guild name, date, experience, message, six titles, permissions and alliance ID; `0x411ED2–0x411FAC` reads the member records. At `0x4121CA–0x4121E8` it binds the loaded guild to the castle. The DataSvrT serializer `CSocket::LoadGuildCastle` appends `AppendGuildInfo` directly after the 18-byte base row. No separate guild request is needed.

A bounded rebuild change decodes an inline no-alliance guild snapshot and installs it in the client guild registry before the Castle terminator can release startup. The earlier character-trailer decoder and registry are reused because their guild-body fields match; unsupported alliance payloads remain rejected. Castle-to-guild ownership linkage, castle standards/gates and runtime interactions are not implemented by this change. The marker-2 diagnostic is retained. Debug and Release builds and synthetic peer tests passed. Both builds also reached ready and scripted world entry with copied supplied configuration, a synthetic owned castle, one guild member, and scripted Auth/Data peers; [evidence](../reverse/owned-castle-entry/README.md). Live DB/client and matching-original owned-row runtime comparisons remain open.
