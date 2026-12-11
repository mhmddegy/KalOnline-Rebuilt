# Knight Chant Protect

Knight class0 skill19 now applies its group16 defense chant to the caster or eligible nearby party members. The rebuild tracks the chant owner, replaces the supported chant on recast and removes it during party departure or dissolution. The effect applies two rank-based defense percentages and a visible magic-state flag. The matching original's static evidence, including party ownership and departure routines, is documented in `docs/reverse/KNIGHT_CHANT_PROTECT_PREREQUISITES.md` and its companion PE-checked byte capture.

Debug and Release Win32 builds and focused native suites passed. A guarded Original/Debug/Release two-viewer comparison passed rank1 party casting, a member leaving, two-member dissolution, notices and retirement. Original observations corrected reverse roster effect order and dissolution notice ordering. The input fingerprints and per-image traces are archived under `tests/parity/traces/knight-chant-protect/`.

The fixture starts with zero defense, so it does not verify nonzero percentage scaling. Solo casts, replacement, kick, departure of an owner from a larger party, range boundaries, other chant/group8 types, real SQL and live-client behavior remain unverified against the original.
