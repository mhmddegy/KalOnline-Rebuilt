# Mage Frost Blast

Mage skill 27 targets a player or monster. A valid cast charges configured MP and rolls a level-dependent chance to attach type8 freeze for eight seconds. The target publishes magic bit 0x200 and clears it on expiry; skill result63 indicates whether the control roll succeeded. Refreshes retain the recovered diminishing-duration history.

The matching original, Debug, and Release each passed the rank1 monster case including natural expiry and full retirement. Original and Debug attached on the first cast; Release had a non-proc followed by a successful cast. Separate rank2 player fixtures independently passed state/result to both viewers, natural expiry and retirement on each image. Random streams were not required to match. See [evidence](../reverse/MAGE_FROST_BLAST_PREREQUISITES.md) and [traces](../reverse/mage-frost-blast-runtime/README.md).

A forced C2S20 (+1,0,0) while frozen was accepted and observed by a second player on Original, Debug and Release. [Evidence](../reverse/mage-frost-movement-runtime/README.md). This does not establish ordinary client behavior.

A positive normal player attack breaks freeze before the attack result on Original, Debug and Release; zero-loss attacks did not clear it in the observed Original trace. [Evidence](../reverse/mage-frost-break-runtime/README.md). Other damage sources and protection ordering need runtime comparison.

Open: other player movement and target AI effects while frozen, duplicate/refresh runtime, effect overlap, damage/death ownership during freeze, differing levels, unusual target policies, SQL and actual-client coverage. Monster freeze uses a distinct movement deadline; it is not the separate stun effect. The implementation's general target and movement policy needs wider original comparisons.
