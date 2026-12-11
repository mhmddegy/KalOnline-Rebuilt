# Archer Negative

Class2/index4 Negative is a physical skill. The original subtracts 6% per rank from monster contribution while its direct damage and hit hooks add no bonus; mana cost is twice the rank, independent of configured base MP. [Original instructions and PE ranges](../reverse/ARCHER_NEGATIVE_PREREQUISITES.md).

A scoped normal-entry Original/Debug/Release process comparison checks rank2, base attack20, mana4, target-missing silence with zero first delay and the full retirement save. Random miss retries are checked before normalizing their MP impact. [Proof](../reverse/archer-negative-runtime/README.md). Contribution ownership, other ranks, player targets, SQL and real client remain unverified.

A bounded two-player rank2 case also matches Original/Debug/Release: unflagged denial, PK admission, preparation, MP4, damage78, both result audiences and exact retirement saves. Natural retries were validated before normalization. [Proof](../reverse/archer-negative-player-runtime/README.md). Other ranks, block and lethal paths, actual client and SQL remain open.
