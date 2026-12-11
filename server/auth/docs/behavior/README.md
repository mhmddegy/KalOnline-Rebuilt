# AuthSvrT Behavior Contracts

Each note in this directory describes one externally observable original behavior and its evidence, implementation status and remaining golden tests.

Every note should contain:

- Original IDA address or PE/resource/runtime evidence.
- Exact inputs and preconditions.
- State, packet, SQL, GUI, log, registry and timing effects.
- Error, malformed and shutdown behavior.
- Current implementation status.
- Original-versus-rebuild verification procedure.

Use the confidence labels from `RESOURCES/EVIDENCE_POLICY.md`. Do not describe an inferred or merely implemented behavior as 1:1.

Current contracts include `AUTH_CONFIG_COMPAT.md`, `DB_LOGIN_COMPAT.md`, `DATABASE_COMPAT.md`, the complete reverse SQL catalog, GUI/lifecycle, command-server and login-state notes.
