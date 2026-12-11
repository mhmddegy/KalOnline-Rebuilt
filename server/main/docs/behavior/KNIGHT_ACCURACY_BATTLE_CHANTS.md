# Knight Accuracy and Battle chants

Knight class0 skills31 and32 now provide group16 Accuracy and Battle chants through the shared ownership and party path. They apply rank-based absolute hit or maximum physical attack and private extended-state bits. The matching original's instruction evidence and PE-checked bytes are in `docs/reverse/KNIGHT_ACCURACY_BATTLE_CHANTS_PREREQUISITES.md` and its companion JSON.

Debug and Release Win32 builds and focused native suites passed. A guarded Original/Debug/Release rank1 solo sequence passed Accuracy→Battle→Lightning replacement, including exact nonzero stat changes, state notices, result audiences and retirement. Existing elemental, Healing and Protect comparisons also passed on those builds. Fingerprinted traces are under `tests/parity/traces/knight-accuracy-battle-chants/` and the three `knight-accuracy-battle-*-regression/` directories.

Accuracy and Battle party propagation, other ranks, mixed effects, real SQL and live-client behavior remain unverified against the original.
