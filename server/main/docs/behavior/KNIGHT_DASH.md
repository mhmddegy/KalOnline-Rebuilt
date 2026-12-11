# Knight Dash

Knight class0 skill21 now uses the original's targeted stun behavior for normal monster and player targets. Despite the skill name, the original cast does not move the caster. It requires an active armed caster, a permitted target and configured MP plus four per rank; a successful control roll applies a rank-dependent stun. Matching-original static evidence and PE-checked bytes are in `docs/reverse/KNIGHT_DASH_PREREQUISITES.md` and its companion JSON.

Debug and Release Win32 builds and focused native suites passed. A guarded Original/Debug/Release neutral-monster comparison passed rank1 missing-target abort, stun, MP50, support result and retirement. Fingerprinted traces are under `tests/parity/traces/knight-dash/`.

A separate guarded Original/Debug/Release two-client rank2 player case passed stun, MP54, result audiences and retirement; traces are under `tests/parity/traces/knight-dash-player/`. Wider player-target callback behavior, natural stun expiry, special monster handling, other ranks, real SQL and live-client behavior remain unverified against the original.
