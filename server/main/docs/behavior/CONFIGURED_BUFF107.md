# Configured buff107: temporary Health

The supplied configuration's item869 is an unpaid plural General item with `(buff 107 1800 5)`, cooldown1300 ms and effect1. A fresh use applies Health+5, emits the private state and property notices, writes Data25 insert, consumes one item with reason9 and broadcasts effect1. Its timed state belongs to group32. Expiry removes the state and its Health contribution; it does not change the character's saved base Health.

The original's saved-row path has a distinct result: Data25 retains the remaining duration but not the fresh magnitude. Its loader calls the factory with a literal third operand of1, so a reloaded type107 applies Health+1. The rebuild preserves that observable behavior. [Matching-original static evidence](../reverse/CONFIGURED_BUFF107_PREREQUISITES.md)

Both Win32 builds and native suites pass. Original, Debug and Release each passed two scripted normal-entry cases: item869 use applied Health+5 and changed maximum HP149→156 while preserving base Health1 in the retirement save; a separately loaded three-second row applied Health+1, then removed that contribution on natural expiry and issued Data25 delete0. [Image-scoped proof and synthetic traces](../reverse/buff107-comparison-runtime/README.md)

Actual SQL persistence and cold reload, duplicate and failure paths, composition with equipment, skills, party or other modifiers, and longer timer boundaries remain open. The checks use synthetic fixture data and loopback peers; they do not establish full server parity.
