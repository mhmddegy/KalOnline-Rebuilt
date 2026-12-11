# Original ReadPacket Compatibility

IDA evidence identifies the original helper as:

```text
?ReadPacket@@YAPADPADPBDZZ
ReadPacket(char *packet, char const *format, ...)
```

The rebuild now exposes `dbsvrt::protocol::ReadPacket(const void* packet, std::size_t packetSize, const char* format, ...)`.

## Supported formats

- [x] `b`: reads one byte into `u8*`.
- [x] `w`: reads one little-endian word into `u16*`.
- [x] `d`: reads one little-endian dword into `i32*`.
- [x] `I`: reads one little-endian qword into `i64*`.
- [x] `s`: returns a null-terminated string pointer through `const char**` and advances past the terminator.
- [x] `m`: copies raw bytes into a caller buffer and consumes an additional integer length argument.

## Current policy

- [x] Use recovered `ReadPacket` format strings in packet dispatch and handlers when IDA evidence gives a format.
- [x] Preserve the returned tail pointer and tail byte count for sub-handlers.
- [x] Keep `PacketReader` available for scaffolded code and tests until each opcode is migrated to evidence-backed format strings.
- [ ] Golden-trace malformed packet behavior against the original EXE; the rebuild currently fails closed when a bounded read would overrun.

## Converted call sites

- [x] Opcode `29` dispatch prefix: `db`.
- [x] Opcode dispatch cases `0..28` now use recovered `ReadPacket` formats for fixed prefixes.
- [x] `ProcessFriend` mode `0`: `ds`.
- [x] `ProcessFriend` mode `1`: `b` followed by repeated `d`.
- [x] `ProcessFriend` mode `2`: `s`.
- [x] Opcode `30` dispatch prefix: `dbd`.
- [x] `MailUpdate` modes `0`, `1`, `3`, `4`, `6`, `7`, and `8`.
- [x] Opcode `34` `NewPlayer`: `dsdbbbbbbbb`.
- [x] Opcode `35` `InitCodepage`: `bdwbddbbdds`.
- [x] `SaveAllProperty`, `UpdateProperty`, and `UpdateItemInfo` implemented-handler tails now use recovered `ReadPacket` formats.
