# Behavior Parity Notes

The rebuild targets behavior compatibility rather than byte-identical output.

Track parity for:

- Packet IDs, packet layouts, and response bytes.
- SQL statements and stored procedure calls.
- Registry keys under `Software\Inixsoft\KALServer\DBLogin`.
- Log messages, crash dumps, and error handling.
- Socket lifecycle, timing, and retry behavior.

Golden traces from the original server belong in `tools/traces/`.
