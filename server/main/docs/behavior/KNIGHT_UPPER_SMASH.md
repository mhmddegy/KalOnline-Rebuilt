# Knight Upper Smash

Class 0 skill 16 follows the normal physical-combat path for monster and player targets. The matching original's static evidence and PE-verified instruction ranges are documented in `docs/reverse/KNIGHT_UPPER_SMASH_PREREQUISITES.md` and its companion JSON. The recovered skill uses rank-dependent damage and MP cost, a fixed hit bonus, and increments player property36 after positive primary damage when below five.

Debug and Release Win32 builds and focused native suites passed. Controlled loopback comparisons against the matching original passed for a rank-1 monster hit and a rank-2 player knockout; the archived traces under `tests/parity/traces/knight-upper-smash/` and `tests/parity/traces/knight-upper-smash-player/` record their input images and scenario outcomes. The fixture checks the result packets, resource debit, initial property36 increase, and knockout persistence messages where applicable. Random hit and fatal outcomes are handled by retrying misses and validating each permitted result before comparison.

The player knockout clamps damage to remaining HP, so it does not verify nonlethal player damage. Repeated stacks, the property36 cap, other defensive combinations, a live client, and broader interoperability remain unverified by these comparisons.
