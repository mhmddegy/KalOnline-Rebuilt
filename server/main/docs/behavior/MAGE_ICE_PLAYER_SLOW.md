# Mage Ice slow against a player

Mage Ice and Ice Lance player targets now use passive13's original type0 transient slow: a successful control roll applies magic state2 and reduces the movement property by 20 per passive rank; its retained effect supports refresh and expiry. The effect is announced after the attack result, and expiry removes the movement property before clearing the magic state. [Static evidence](../reverse/MAGE_ICE_PLAYER_SLOW_PREREQUISITES.md).

Matching Original, Debug and Release agree on a normal-entry two-player Ice rank2/passive13 rank1 cast with 87 damage, 6 MP, -20 movement notice to both players, and natural expiry followed by retirement. [Per-image proof](../reverse/mage-ice-player-slow-runtime/README.md). Player movement enforcement, refresh, Ice Lance, other ranks and target states, actual SQL and real-client behavior remain unverified.

The revised comparison permits up to three independently checked natural control rolls and passed Original/Debug/Release. The earlier first-roll non-proc and bounded retry traces are retained in the linked evidence.
