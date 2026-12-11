# Knight Sacrifice

Knight class0 skill26 now transfers health to a distinct player target. The rank-based caster HP cost is computed from maximum HP, the target receives a rank-dependent portion, and the caster pays the full cost. The original's static evidence and PE-checked bytes are in `docs/reverse/KNIGHT_SACRIFICE_PREREQUISITES.md` and its companion JSON.

Debug and Release Win32 builds and focused native suites passed. A guarded Original/Debug/Release two-client rank2 case passed self-target abort, unclamped target HP100→140, caster HP271→231, support-result audiences and retirement. Input fingerprints and traces are under `tests/parity/traces/knight-sacrifice/`.

Full-HP clamping, the strict insufficient-HP boundary, party HP updates, rank1, real SQL and live-client behavior remain unverified against the original.
