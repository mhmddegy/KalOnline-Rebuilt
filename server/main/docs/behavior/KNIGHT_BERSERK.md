# Knight Berserk

Knight class0 skill24 now applies its timed Berserk buff: rank-based percentage physical attack increase and defense reduction, with a private extended-state flag. The cast requires an active armed character and configured MP plus 15 per rank; an invalid cast sends the actor abort. The original's static evidence and PE-checked instructions are in `docs/reverse/KNIGHT_BERSERK_PREREQUISITES.md` and its companion JSON.

Debug and Release Win32 builds and focused native suites passed. A guarded Original/Debug/Release two-viewer comparison passed rank1 unarmed abort, initial stat/state notices, duplicate payment without a second effect, result audiences and retirement. Fingerprinted traces are under `tests/parity/traces/knight-berserk/`.

The fixture authors MP20 instead of the supplied MP200 and begins with zero defense. Nonzero defense reduction, natural 60-second expiry, mixed effects, other ranks, real SQL and live-client behavior remain unverified against the original.
