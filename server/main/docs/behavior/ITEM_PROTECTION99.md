# Protection effect99 through C2S57

Protection99 is an item specialty token, not a new client opcode. The entered C2S57 route still decodes source and target DWORD IIDs, holds owned inventory access, invokes the source's lowest numeric specialty, consumes a successful General source with reason21, then performs the existing spent-target cleanup.

## Recovered behavior

Matching D7 Original evidence precedes implementation: the core package contains54 complete functions/21,402 function bytes and eight ranges/932 bytes; separate defense finalization and prefix-loader captures retain their own overlapping scopes. All recorded ranges independently match the Original PE. Original runtime profiles cover all ten supported equipment constructors, refusals, prefix grade, country2, worn state and source properties.

- Effective grade is a signed DWORD sum of definition `level` and the resolved prefix's `level`; it must be at least40. The definition's wear class/level (`limit`) is independent.
- `level` and `maxprotect` default to0. Defense-class finalization forces maxprotect30 when BASE level>=40, overriding authored2,0 or−1. Base39 plus prefix1 reaches effective40 without that override.
- Current protection count and cap use signed DWORD comparison. Country2 bypasses the cap; it does not bypass grade or Info65. Count255 becomes live256 and wire0. The model retains the full DWORD and narrows only while encoding.
- Info bits1 or64 refuse protection. Normal wear→refusal→unwear→success is verified. Other Info bits, including the authored136, remain intact: success produces200.
- The source's own grade/cap do not gate the target effect. `(level99)(maxprotect−1)(specialty(protect123))` succeeds like the baseline; trailing protect arguments are ignored. Lower-token hp14 suppresses protect99; there is no fallback search.

## Packets and persistence

Success queues Data21 first, then sets local Info64, sends the full single-item S2C92 row, then debits/deletes the General source. Target/source order is retained independently in each raw stream.

Data21 has27 bytes: header/opcode followed by `dddbwddb`: IID,PID,Info64,set1,indexWORD,packedA,packedB,countBYTE. Weapon A is XAttack|Version<<8|MaxEnd<<16|resolvedPrefix<<24; B is XHit<<8|XMagic<<24. Armor A omits XAttack; B is XDodge|XDefense<<16. These are the original first two destruction metadata words. The message has no extra protection-count audit field.

S2C92 has29 bytes and one ordinary26-byte equipment row, without an inventory count. Armor emits Special/Scale0 while SQL retains its raw7/8. No other item metadata changes. The shared codecs keep fixed-width wire values and directional opcode constants.

The Data21 handler performs InfoOR then Protect UPDATE as separate statements and emits unconditional `LOG_DB(9,44,PID,1,IID,64,index,packedA,packedB)`. Its local CDB lifetime is restored in the sibling Data source; original failure and held-SQL concurrency remain separate obligations.

## Prefix loading correction

The first rebuilt prefix profile failed before C2S57 with67/7 although its Data load bytes matched the passing Original. Existing blanket weapon/armor prefix rejection caused it. Known prefixes containing recovered grade/sell metadata and no stat attributes now load; weapon and armor normalize missing prefix lookup to0. Literal decoder/model regressions cover prefix7, missing9 and retained rejection of stat-bearing8. Original runtime parity is claimed for the authored prefix7 profile. Arbitrary stat-prefix producers/consumers remain unresolved.

## Acceptance and limits

Both Win32 configurations build with PDB/MAP. Full native suites pass87 markers/106 scripted world visits each. The nine Original/Debug/Release process profiles pass27 comparisons, completed as24 image-bound observations before pause and three resumed worn observations with identical executable hashes. The pause interruption and prior rejected fixture/loader assumptions remain preserved.

Four rebuilt Main/Auth/Data SQL pairings verify the separately authored positive catalog: six owned rows become five plus an unchanged foreign row; four protections produce12 complete17-field mutations,eight complete nine-field audit records,one unchanged full save,two Auth pairs and normal selection reload. Old and current input hashes remain distinct in their proofs. See `ITEM_PROTECTION99_SQL.md` for the literal catalog and exact peer images.

Static recovery, rebuilt verification and matching-Original process comparisons are separate. This is no whole-server or unconditional raw-byte/timing claim: only driver-validated actor/calendar fields are normalized; raw streams/configs are retained. Positive charming82/prefix88, stat-bearing prefixes, additional paid constructors, zero-endurance protection interactions, malformed/allocation/queue failures and fine-grained concurrency remain open. Earlier repair and other application contracts retain their exact historical images.
