# Knight Shield Attack

Knight class0 skill22 now follows the physical attack path against monsters and players, requiring an equipped shield. It uses the original's rank-based damage, MP cost and configured cooldown. An accuracy hit can apply a three-second-per-rank stun before damage. Matching-PE static evidence and instruction bytes are recorded in `docs/reverse/KNIGHT_SHIELD_ATTACK_PREREQUISITES.md` and its companion JSON.

Debug and Release Win32 builds and focused native suites passed. A guarded Original/Debug/Release neutral-monster comparison passed for rank1 damage, MP88 and retirement; random hit, fatal and control outcomes were checked independently. An additional Original diagnostic observed the stun notice before damage. Both sets of input fingerprints and traces are under `tests/parity/traces/knight-shield-attack/`. The fixture uses an authored 700 ms cooldown, while the supplied configuration specifies 25000 ms.

The player route, no-shield refusal, shield without a weapon, different ranks and defenses, real configured cooldown, SQL and live-client behavior remain unverified against the original.
