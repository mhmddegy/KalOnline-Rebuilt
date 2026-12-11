# Persisted character skills

DataSvrT writes a one-byte skill count followed by two bytes per row, the skill index and level. This section follows the name and 52-byte fixed character profile suffix and precedes the inventory count. The rebuilt writer is `CSocket::LoadPlayer` in the sibling `src/DBSvrT/net/DBSocket.cpp`. The archived DataSvrT disassembly places the count initialization at `0x4130C0` and the index and level writes at `0x413154` and `0x413170`. Its query fetches up to 84 rows without an explicit sort.

Main saves the pointer to the count at `0x457001` and reads it at `0x45700B`. The two byte reads for each row are at `0x457043` and `0x457056`. When the count is nonzero, the writer at `0x45709F–0x4570A8` sends client opcode `0x10` using the entire original count-and-pair sequence. This preserves the DB response order. A zero count takes the branch at `0x45701B` directly to inventory parsing and emits no skill snapshot.

The decoded frame has two little-endian length bytes, opcode `0x10`, one count byte, and one index and level byte per row. Its total length is `4 + 2 * count`. The skill snapshot is sent before the inventory is parsed and before character creation at `0x457DF8`. A subsequent missing-surface failure can therefore follow a snapshot in the original.

## Original registration

The loop calls `CPlayerSkill::SetSkill` at `0x457077`. The implementation at `0x47F6B0` skips indices at or above 84. Within range, it searches for the definition with key `index + (characterClass << 16)` at `0x47F6CF–0x47F6DF`. A missing definition logs at `0x47F744`. A known definition is copied and initialized with the index and level at `0x47F720`, then assigned to the indexed slot at `0x47F72E`. A later duplicate assignment replaces that slot. The raw outgoing snapshot still carries the DB rows in their original order, including rows skipped or replaced during registration.

## Country-zero database preparation

The sibling's configuration sets `s_nEvent` from the database country. Its archived country-zero branch at `0x41305D` checks for skill 62 at `0x413092` and inserts level 1 at `0x4130B2` if the row is missing. The DB then queries the skill list. This row preparation belongs to DataSvrT.

## Verification scope

The Debug and Release harnesses loaded a country-one disposable SQL character with skill index 7 and level 2. The decoded snapshot was `06 00 10 01 07 02` before inventory. The persisted skill row stayed unchanged.

The synthetic cases verified that an empty list sends no snapshot. They also verified that duplicate and unknown indices are delivered in response order and that a valid profile sends its skill snapshot before a missing-surface rejection. The rebuild validates the full supported profile before sending the snapshot. For Reinforce Vitality in slot 30 it uses the last row and sends the resulting HP notice before the raw skill list. Class-zero learning and upgrade use the last matching known rank. Remaining passive effects, complete registration diagnostics, country-zero insertion runtime, and matching-original byte comparison remain open. [Reinforce Vitality](STAT_ALLOCATION.md#additional-base-selectors) · [Skill progression](SKILL_PROGRESSION.md#rebuilt-class-zero-progression)
