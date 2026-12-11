# Archer Fatal Chance

The matching original D7, rebuilt Debug and rebuilt Release agree on the rank2 normal-entry self-cast and duplicate in `-VerifyArcherFatalChance`. The fixture uses a bow, 157 initial MP and configured cost25. First cast produces hit1018, magic state16, MP132 and skill7 self-result; duplicate produces MP107 and the same result without another hit or magic notice. A client fence confirms no extra Data state write; retirement saves MP107. See [static evidence](../reverse/ARCHER_FATAL_CHANCE_PREREQUISITES.md) and [per-image traces and fingerprints](../reverse/archer-fatal-chance-runtime/).

An additional `-VerifyArcherFatalAttack` comparison exercises ordinary monster damage using synthetic persisted rank49, which supplies 101% fatal chance. The configured bow yields fixed70 damage; all three images produce 105 actual damage, Rage10 and result flags3 against a surviving 150-HP target. This synthetic rank establishes the forced fatal branch and is not a claim that rank49 is attainable in normal play. Per-image traces, image fingerprints, and earlier rejected fixture attempts are retained in [fatal attack evidence](../reverse/archer-fatal-attack-runtime/).

These comparisons do not establish expiry, legitimate-rank fatal probabilities, other damage consumers, cast rejection or actual-client behavior.
