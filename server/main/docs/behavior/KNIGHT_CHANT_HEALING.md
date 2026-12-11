# Knight Chant Healing

Knight class0 skill23 now applies a group16 healing chant to the caster or eligible nearby party members. Its effect heals an active injured recipient every three seconds, replaces the supported defense chant when cast, and follows the same party departure ownership as Chant Protect. The original's static evidence and PE-checked instruction ranges are in `docs/reverse/KNIGHT_CHANT_HEALING_PREREQUISITES.md` and its companion JSON.

Debug and Release Win32 builds and focused native suites passed. A guarded Original/Debug/Release comparison passed rank1 solo casting, a bounded timed HP260-to-271 refill, Healing-to-Protect replacement, sight notices and retirement. The existing Chant Protect party cast, leave and dissolution comparison also passed on these builds. Input fingerprints and traces are archived in `tests/parity/traces/knight-chant-healing/` and `tests/parity/traces/knight-chant-healing-protect-regression/`.

The test clamps the heal to maximum HP. Unclamped random amounts, party Healing propagation, Protect-to-Healing replacement, wider timing, real SQL and live-client behavior remain unverified against the original.
