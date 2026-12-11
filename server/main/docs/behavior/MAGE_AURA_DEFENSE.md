# Mage Aura Defense

Mage class1 skill39 now applies a timed two-channel defense effect to a player target. The caster pays the configured MP plus 31 per rank; duplicate casts retain the original effect while still paying. Static evidence and PE-checked instruction ranges are in `docs/reverse/MAGE_AURA_DEFENSE_PREREQUISITES.md` and its companion JSON.

Debug and Release Win32 builds and focused native suites passed. A guarded Original/Debug/Release two-viewer rank1 case passed player-ID lookup with kind1, initial and duplicate casts, target magic state and defense35, caster MP72 per cast, result audiences and retirement. Fingerprinted traces are under `tests/parity/traces/mage-aura-defense/`.

Secondary defense25 in combat, self-target, insufficient MP, natural expiration, real SQL and live-client behavior remain unverified against the original.
