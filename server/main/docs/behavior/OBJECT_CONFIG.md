# Object configuration startup

`CObjectDB::Open` at `0x44BEF0` populates symbol and class tables and initializes item and skill structures before opening the startup files. The 14 class labels come from the static initializer at `0x4AE1F0`. The file sequence starts at `0x44C006` and stops at the first failed open or failed record load.

| Order | File under Config |
| --- | --- |
| 1 | InitMap.txt |
| 2 | InitMonster.txt |
| 3 | GenMonster.txt |
| 4 | InitItem.txt |
| 5 | Prefix.txt |
| 6 | ItemGroup.txt |
| 7 | Goods.txt |
| 8 | InitNPC.txt |
| 9 | InitSkill.txt |
| 10 | Quest.txt |
| 11 | Etc.txt |

The per-file opener at `0x44C300` opens in binary mode and uses the shared CConfig lexer. EOF succeeds, and a top-level closing parenthesis logs a warning and continues. An unexpected token or unknown class logs the line and skips to newline. For a known class, `CObjectDB::Load` at `0x44C5A0` reads balanced nested lists and scalars. A token outside that grammar logs its value and the current line. If scanning reaches EOF with an open record, it also logs the unmatched opening parenthesis. The per-file caller then logs the enclosing Load failure and aborts startup.

The supplied original and both rebuilt configurations matched the third-file failure after two empty/comment-only inputs, recovery from an unmatched close and unknown class, and the three rows emitted for EOF inside a known-class record. All inputs were synthetic.

The current source handles the file sequence and grammar failure paths. It dispatches flat `initmap` records and registers supported version-1 surface cells from the configured directory. Other known classes still reach a deferred dispatch boundary. Item and skill initialization, the remaining per-class effects, and the success flag at `0x44C2CD` remain open. [Map registration and selected character load](CHARACTER_LOAD.md)
