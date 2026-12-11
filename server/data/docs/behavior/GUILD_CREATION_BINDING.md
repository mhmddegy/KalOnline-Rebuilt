# Data41 and Data42 guild names

F5 original disassembly `docs/reverse/function-417950-opcode40-49-disasm.json` shows operation-local CDB construction at 41796E–417971, interpolated lookup at 417989–417996, failure count 2 at 4179AE, and reply `dbs` at 4179B5–4179CD. `function-417a00-opcode40-49-disasm.json` shows a single operation-local CDB at 417A1E–417A21 and three unconditional statements at 417A48, 417A63, and 417A7C. The existing raw SQL string at 42E248 carries the legacy title bytes.

Rebuild binds the supplied name as a SQL parameter and retains the original statement ownership, ordering and failure continuation. Treating quotes as data is an intentional security difference from original string interpolation. `-VerifyGuildCreationPersistence` is prepared for matching-original and rebuilt ordinary-name comparison; `-VerifyGuildCreationBinding` is rebuilt-only and checks quote and injection-like strings. Neither test claims runtime parity until executed.

Ordinary Original/Debug/Release and rebuilt quoted-name disposable SQL checks pass; [proof](../reverse/guild-creation-sql/README.md).
