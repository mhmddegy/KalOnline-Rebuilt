# Ordinary local chat

Client opcode 17 selects `0x4535F1` through the jump-table entry at `0x456564`. It checks `(playerBits & 9) == 8` and silently skips loaded-only sessions. The lowercase `s` scan at `0x45361D` searches the first 129 bytes for a terminator. It retains up to 128 data bytes and ignores trailing input after the first NUL. If the payload lacks a terminator in that window, `0x497412` supplies the empty string and dispatch still calls `CPlayer::ProcessMsg` at `0x45362F`.

The constructor initializes the next-message tick at `0x45034A`. `ProcessMsg` checks the unsigned 32-bit deadline at `0x460A76`, accepts equality, and sets the next deadline to the current tick plus 1,000 milliseconds at `0x460A89`. That update precedes the first-byte dispatch. Leading `#`, `$`, `&`, `*`, `/`, `@`, and `~` select other branches. Leading whitespace and subsequent bytes remain part of ordinary text.

The ordinary branch constructs opcode 60 at `0x460F96` with `ss`, the loaded character's name and message as two NUL-terminated byte strings. The radius-25 collector at `0x460FB5` uses the shared ordinary surface and includes the sender. It visits players only. The collector pushes each resident at the head of a list at `0x4023F0`, reversing the tile traversal for sends. Delivery thus uses descending Y and X and oldest-first player order on each tile. This branch issues no Auth or Data request.

The confirmed PE matches the active IDB in the dispatch at `0x4535F1–0x453638`, terminator scan `0x4973B9–0x497439`, timer load `0x4502F0–0x45034E`, message routine `0x460A50–0x460FFA`, first-byte table `0x460FFB–0x461076`, rectangle collector `0x4934F0–0x49359E`, resident collector `0x490A40–0x490B03`, and reference-list insertion `0x4023F0–0x402420`.

Both Win32 loopback suites checked the exact sender echo and nearby delivery, distant and loaded-only silence, the 999/1,000 millisecond boundary with a controlled tick source, the 128-byte message and the empty fallback. A leading reserved prefix consumed the cooldown while ordinary interior punctuation stayed in the message. The rebuilt Auth/Data matrix passed its regression runs. Matching-original runtime comparison remains open.

## Direct chat

A leading `@` selects `0x460BEA` after the same deadline update as local chat. It extracts the bytes before the first ASCII space after `@` or the end of the string. The token is limited to 16 bytes at `0x460C1D`. `IsValidAdminName` at `0x497B80` rejects empty names and checks the same byte classes and DBCS pairs as friend lookup. The parser accepts a bare `@Name`. It keeps the complete supplied text, including the prefix and repeated spaces, for the reply.

`FindPlayer` at `0x460C56` searches loaded names using the bytewise `strcmp` comparator at `0x40EEE0`. Registration at `0x452536` occurs before world entry. A distinct loaded recipient receives opcode 60 even outside the scene, and the sender sees the same frame first at `0x460C7D`. A valid name that is missing sends `04 00 43 19` to the sender at `0x460CC4`. Self and invalid tokens are quiet. Retirement erases the loaded name at `0x4525F3`.

The confirmed PE and active IDB agree in the router at `0x460A50–0x460FFA`, lookup at `0x450890–0x450909`, registration at `0x452360–0x45258E`, removal at `0x452590–0x452618`, comparator at `0x40EEE0–0x40EF05`, and validator at `0x497B80–0x497C17`.

Both Win32 harnesses verified entered-to-loaded delivery, both directions of the shared cutoff, out-of-sight delivery, exact case and length boundaries, missing and self results, invalid tokens, and name removal on retirement. Friends and direct chat share the bounded validator and the loaded-name index. The index preserves the first registration of a duplicate name and erases it on that registration's retirement. Party chat uses the shared deadline. Duplicate original identities, remaining channel and command routes, recipient queue loss and matching-original runtime remain open. [Party chat](PARTY.md)
