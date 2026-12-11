# Archer Stun Arrow against a player

Class2 skill9 now follows the existing PvP admission and player physical-damage path, using the original skill's learned Shot-dependent power, +2*rank hit, configured MP plus rank and delay minus 100*rank. After an accuracy hit it rolls the control chance even on zero damage; a surviving normal target gets transient type7 stun for rank/2+1 seconds. The existing player stun lifecycle publishes magic bit 0x100 and its expiry. [Static evidence](../reverse/ARCHER_STUN_PLAYER_PREREQUISITES.md).

The matching original, rebuilt Debug and rebuilt Release agree on a normal-entry two-player rank2 case without learned Shot: unflagged denial, preparation, 4 MP per attempt, zero damage, stun state on both clients, natural expiry and retirement. [Per-image evidence](../reverse/archer-stun-player-runtime/README.md). Positive damage, player blocking, refresh, fatal and lethal outcomes, actual SQL and the real client remain unverified.
