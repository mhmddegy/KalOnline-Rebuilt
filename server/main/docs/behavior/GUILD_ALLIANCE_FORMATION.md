# Guild alliance invitation and formation

## Static ownership

Matching Original is Clean Repack `MainServer - 3.exe`, SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`, x86/image base `0x400000`. The active IDB bytes were compared against section-mapped bytes from that freshly hashed file.

| Start | Bytes | SHA-256 | Owner |
| --- | ---: | --- | --- |
| `0x4615BD` | 213 | `19b10995f5fb834fd5d3f54637a2782844895ae96b48eddacaf9f2638a477eee` | Language918 command |
| `0x454E50` | 113 | `c774a7e82ffc008640df1206d63caa566abd90bec36638642dbf8719f1dabbd2` | C2S46 submode18 argument and dispatch |
| `0x416DE0` | 512 | `394117b9b2d8e8ac4384877dddcae0bc53c923e2059ba8255c502ba5107ad115` | Alliance invitation |
| `0x416FE0` | 892 | `c28f36159efa78cf6b647deb0e9e733e779fcf4ee9bad8b02b927fa21c1b744b` | Alliance answer |
| `0x419110` | 602 | `9b49b66bc9cb9b71b280da926476898b54588a8dc186ab856bcaace726642472` | Creation and append |
| `0x4162B0` | 114 | `20163f781debc6b5754cead839c32e501826baeb08e6e49e5d61657e2628db96` | Exact guild-name search |
| `0x416330` | 114 | `f13085f99035d77140acbe47609fc60c19a83a8a8e797fd838a1ba53d719dd06` | First rank-one member's live owner |
| `0x416970` | 64 | `c8119f45ad7d4aa751ef765023190fd86b7e30799cb99195da5f7953274b7a03` | Guild-level bit projection |
| `0x4173F0` | 16 | `eab9f94202c1f5fd12b273a2ab192d5661bb3940eb284c9de336e6397c539a5b` | Peace-state predicate |

## Proposal and consent

- Entered chat compares the slash token with LanguageMap key `0x396` (918). At `0x4615E8` it splits the next guild-name token at the first ASCII space. `0x461622` reads the remainder through signed `atol`. A null guild association is quiet. The guild lookup is case-sensitive `strcmp`. Original targets the first rank-one row in guild member key order and uses its current live owner.
- `0x416DE0` requires the issuing PID equal saved GID (error22) and guild-level mask8 (only level4, error57). In an existing alliance the source must be its founding guild (error58), with fewer than eight descriptors (64). New alliances require a signed period from 1 through 15 (59). The requested period uses 86400-second days, or 3600-second hours under System bit `0x100`. Existing alliances use the head's date. Nonzero live war phase suppresses ordinary mutation with error68. Missing guild/leader gives 60 and an already allied target gives 61.
- The invitation is private S2C94 `bbdsd {0,62,issuerPid,issuerGuildName,expiration}` at `0x416FA7`, followed by private acknowledgment S2C94 `bbs {0,63,targetGuildName}` at `0x416FC5`. Proposal performs no Data write.
- Entered C2S46/18 reads `ddb {issuerGuildId,expiration,accept}` at `0x454E5C` and calls `0x416FE0`; absent guild association is quiet. The target's PID must equal GID, with no existing alliance. The issuer must still have a live rank-one owner and tier4. An existing founding alliance uses the existing date and capacity; a new date must be strictly future and at most current epoch plus 1296060 seconds (normal) or 54060 seconds (novice). Nonzero accept enters the mutation. Zero sends private S2C94 `bbs {0,66,targetGuildName}` to the inviter and answering leader, with no Data write.
- The rebuild binds consent to a server-owned proposal with both session owners and the offered date. The Original accepts ordinary prompt replies with the same wire fields. Unmatched, replayed, or disconnected proposal ownership is a deliberate rebuild guard.

## Commit and projection

`0x419110` first installs the founding descriptor when the issuer has no alliance, writes Data23 `dd {foundingGuildId,expiration}` at `0x419234`, then sends the one-guild S2C94/17 snapshot to the founding guild. It inserts the target directly behind the head and writes Data24 `ddb {foundingGuildId,targetGuildId,priorDescriptorCount}` at `0x41934F`. Slot1 is GID2 and the last supported slot7 is GID8. There is no backend acknowledgment in this Main path. The sibling Data ordinary handlers already own SQL GID1/Date creation, updating the target Guild.AID, and filling the indicated GuildAlliance slot. Those owners are documented in the sibling's `OPCODES_23_28_GUILD_BUFF_UPGRADE.md`.

The target guild's linked members receive full S2C94/17 at `0x4172AA`. The entire linked alliance receives S2C94 `bbsdssd {0,65,issuerGuildName,targetGuildId,targetGuildName,targetFounderName,expiration}` at `0x4172EF`. A pre-existing alliance sends no founding one-guild snapshot. Descriptors and audience are traversed in the same head-first order as the persisted alliance implementation. [Roster and chat contract](GUILD_ALLIANCE_CHAT.md).

## Runtime scope

The guarded Original-only run passed the normal-entry checks for tier57 and period59 refusal, decline, founding Data23 and Data24, Data24-only append, exact roster and event65 ordering, and downstream alliance chat. It preserved the raw dated frames and checked the offered expiry against the runtime clock before normalizing the date fields. The 66-line normalized contract SHA-256 is `2FAA237F8C976F3A9A27638B4928CE38292BE757C0352A52B6B0003502393E3C`. Raw and normalized traces were captured in an isolated temporary parity directory (`mainsvrt-parity-f491023292cb42a783a54c2bca9ea9ba`).

Both Debug and Release Win32 builds completed with no compiler warnings or errors, and both native suites passed 45 groups. The subsequent guarded Original/Debug/Release run produced identical 66-line contracts with the same SHA-256 as the Original-only run. This covers ordinary peace-state formation, decline, append, retirement and live allied chat. Four rebuilt Main/Data SQL pairings separately pass founding and expansion, original-shaped Data audits, full-row preservation, cold guild reload with retained alliance cache and an explicit persisted Data1 detail read. [Runtime proof](../reverse/guild-alliance-formation-runtime/README.md), [composed SQL proof](../reverse/guild-alliance-formation-composed-sql/README.md). Matching-original composed SQL, dynamic war phases, castle ownership, novice duration, full alliance, backend failures and complete alliance dissolution/expiry remain open.
