# Knight Reinforce Defense

Knight class0 skill18 now applies a self-owned 20-minute defense buff. It requires an armed, active caster and configured MP plus 20 per skill rank. The buff applies two distinct rank-based defense percentages, announces the magic state and is removed through the group2 effect owner. Original instruction ranges and matching PE bytes are recorded in `docs/reverse/KNIGHT_REINFORCE_DEFENSE_PREREQUISITES.md` and its companion JSON.

Debug and Release Win32 builds and focused native suites passed. A guarded two-viewer Original/Debug/Release comparison passed rank1 unarmed refusal, self cast, duplicate payment without a second effect, state and result audiences, MP debit and retirement. Input fingerprints and traces are archived under `tests/parity/traces/knight-reinforce-defense/`.

The synthetic caster has zero base defense and uses authored MP20 to permit two casts. Nonzero defense scaling, the supplied MP300, natural expiry, mixed effects, real SQL and live-client behavior remain unverified against the original; the modifier channel arithmetic has focused unit coverage.
