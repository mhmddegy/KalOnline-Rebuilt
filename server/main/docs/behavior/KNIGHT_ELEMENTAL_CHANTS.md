# Knight elemental defense chants

Knight class0 skills27, 28 and 29 now apply Lightning, Ice and Fire resistance chants through the shared party and chant ownership path. Their rank-based resistance and private extended-state changes replace the caster's supported previous chant. The matching original's static evidence and PE-checked byte ranges are in `docs/reverse/KNIGHT_ELEMENTAL_CHANTS_PREREQUISITES.md` and its companion JSON.

Debug and Release Win32 builds and focused native suites passed. A guarded Original/Debug/Release comparison passed a solo rank1 Lightning→Ice→Fire→Protect sequence, including exact resistance and state notices, replacement order, result audiences and retirement. Separate Chant Healing and Protect regressions passed on the same builds. Fingerprinted traces are archived under `tests/parity/traces/knight-elemental-chants/`, `knight-elemental-chant-healing-regression/` and `knight-elemental-chant-protect-regression/`.

Elemental party propagation and departure, other ranks, mixed effects, real SQL and live-client behavior remain unverified against the original.
