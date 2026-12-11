# Archer Poison Arrow

Class 2 skill 13 consumes one owned template-360 reagent (reason 9) before validating the target. A valid caster pays the configured MP cost, and the level-based control roll decides whether to attach magic state `0x1000`; the client receives skill-result opcode 63 with the proc flag. Damage is caster level plus ten times skill rank, reduced by the target's applicable resistance. Poison ticks every two seconds and cannot reduce HP below one. Its initial duration is ten seconds per rank plus ten seconds.

The matching Original, Debug and Release agree for the recorded ordinary monster case through ten ticks, expiry and retirement. They also agree for the recorded PK-enabled player case through two private damage ticks, both clients' state and result packets, reagent persistence and retirement. A separate Original/Debug/Release comparison covers player expiry, natural regeneration and reactivation after the tick deadline; the 1-HP floor remains an Original-only observation. Consult [the evidence and call sites](../reverse/ARCHER_POISON_PREREQUISITES.md) and [the trace manifest](../../tests/parity/traces/archer-poison/README.md) for inputs and exact scope.

Player target classes above 2, invalid-target and PK admission rules, repeat-cast refresh, interruption and extended lifecycle/ownership cases remain unresolved. The rebuild currently leaves unsupported player classes untouched.

For a previously expired monster effect, a successful recast preserves the effect's existing tick schedule. An overdue tick therefore arrives promptly; Original, Debug and Release passed the recorded case after three inactive seconds. The same post-expiry timing also passes Original, Debug and Release for a PK-enabled player target.
