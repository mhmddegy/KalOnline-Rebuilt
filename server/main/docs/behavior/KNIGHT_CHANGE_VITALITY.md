# Knight Change Vitality

Knight class0 skill33 now converts the caster's current MP into HP, with the original's maximum-MP threshold and failure result behavior. The original's static evidence and PE-checked bytes are in `docs/reverse/KNIGHT_CHANGE_VITALITY_PREREQUISITES.md` and its companion JSON.

Debug and Release Win32 builds and focused native suites passed. A guarded Original/Debug/Release two-viewer rank1 case passed unarmed abort plus support result, HP100→271, MP213→0, empty-MP abort plus result and retirement. Fingerprinted traces are under `tests/parity/traces/knight-change-vitality/`.

The observed heal was clamped at maximum HP. Unclamped healing, exact threshold equality, rank2, party HP updates, real SQL and live-client behavior remain unverified against the original.
