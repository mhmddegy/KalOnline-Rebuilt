# Persisted quest flags

The confirmed Clean Repack Data executable queries `Quest` by the entered character's persistent PID at `0x413846`. It writes a count byte followed by four-byte `wbb` rows at `0x413882`, `0x41389E`, and `0x4138BA`. Those fields are the two-byte quest ID, one-byte flag, and one-byte clear value. This section follows inventory and account storage in the ordinary character-load body.

Main reads the count and rows at `0x457943–0x4579CF`. Its quest map retains the first entry for each ID at `0x4579F6`. A duplicate writes the error at `0x457A19`. Main then copies the original counted section to client opcode 87 at `0x457A3F`, preserving byte order and duplicate rows in the client snapshot. An empty section emits no packet.

The snapshot follows the skill packet at `0x4570A8` and precedes `_Create` at `0x457DF8`. A missing surface can therefore follow the quest snapshot with a load failure. The earlier negative-position rejection precedes both snapshots. A separate event section follows the quest rows under Main's event mask `0x04`. Mentoring, buffs and the loaded guild ID follow that section. Their nonempty cases remain open.

The confirmed Main PE and active IDB match at `0x456C40–0x457E25`, `0x457ED0–0x458209`, `0x472860–0x47288A`, and `0x4715D0–0x471778`. The fixtures use synthetic quest IDs and disposable rows. Acceptance checks exact client ordering, duplicate records and the error log, quiet empty flags, retry after a truncated section, and exclusion of another character's quest row.

Both Win32 component suites verified the exact nonempty packet, including a duplicate and DB ordering, after skills and before inventory. They also verified the packet before missing-surface failure, silence for an empty section, and selection retry after a truncated row. The unit runner verified the three exact duplicate diagnostics in the error log. The stored profile retained the first row for each ID.

Both rebuilt sibling configurations supplied the one owned quest row before inventory on initial selection and on restart. The disposable catalog check verified both characters' unchanged quest rows. Ordinary quest mutations, reason16 item actions and durable normal-selection reload are now verified separately in [quest interaction](QUEST_INTERACTION.md). Matching-original comparison of an initially nonempty persisted snapshot remains open.
