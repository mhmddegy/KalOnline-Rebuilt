# Kind-4 seal scenario

For a nearby configured kind-4 seal, the rebuilt server handles a nonzero C2S97 action for slots0–7: it consumes the configured item using reason9, sets actor state1 and sends map notice68/93. A repeated active slot returns message67/91. The 2026-12-04 initial activation and duplicate passed against Original, Debug and Release with a synthetic General token; [trace and fingerprints](../reverse/npc-seal-initial-runtime/README.md).

The ten-minute inactive reset follows static instructions but has not been checked at runtime. The eighth simultaneous activation is currently guarded: the original starts a timed map event and a special monster whose complete behavior is not yet reconstructed. Missing-token handling is static-recovered but not yet tested against the original; additional item types, expiry timing, state ownership, SQL and the real supplied-map flow remain open. [Static evidence](../reverse/NPC_SEAL_PREREQUISITES.md).
