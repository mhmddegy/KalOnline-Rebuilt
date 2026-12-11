# Knight Transcendental against players

The loaded class0/index5 player path uses the original neutral eligibility, block, defense and lifecycle with Transcendental's skill-specific power, MP, timing and fatal rules. In the player-target physical-skill path, the fatal bonus uses half the positive post-defense damage before the knight's +30% adjustment; this differs from the ordinary monster path. [Static evidence](../reverse/PLAYER_TRANSCENDENTAL_PREREQUISITES.md).

A guarded Original/Debug/Release two-client comparison passed one loaded rank1 nonfatal case: an unflagged cast aborts, then an eligible hit deals219 and spends31 MP. Both result audiences, retirement saves and a loaded-only readback are checked. [Proof](../reverse/knight-transcendental-player-runtime/README.md). Model tests cover both fatal and nonfatal player arithmetic, but a fatal player hit has not been compared against the original at runtime.

Matched fatal, block and miss cases, varied ranks and defenses, lethal/PK-victim penalties, wider duel/guild-war policies, SQL and failures remain open.
