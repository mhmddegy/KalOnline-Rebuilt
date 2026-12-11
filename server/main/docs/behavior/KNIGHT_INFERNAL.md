# Knight Infernal

Knight class0 skill17 now follows the physical combat path for monsters and players. It requires a positive property36 charge, uses the original's rank and charge damage formula, consumes configured MP plus three per rank, and clears the charge after an admitted cast. The original's instruction ranges and matching PE bytes are recorded in `docs/reverse/KNIGHT_INFERNAL_PREREQUISITES.md` and its companion JSON.

Debug and Release Win32 builds and focused native suites passed. A guarded Original/Debug/Release loopback comparison passed a rank1 neutral monster sequence: zero-charge refusal, Upper Smash charge generation, Infernal result and debit, charge clear, and character retirement. The fixture validates random hit, miss and fatal outcomes independently. Inputs and traces are archived under `tests/parity/traces/knight-infernal/`.

A two-client Original/Debug/Release comparison also passed a rank1 player sequence: nonlethal Upper Smash charge generation, Infernal knockout, result audiences, debit, charge clear and knockout persistence messages. Traces are archived under `tests/parity/traces/knight-infernal-player/`. Knockout clamps damage; nonlethal Infernal player damage, multi-charge casts, blocks, other ranks and defenses, live-client behavior, real SQL and wider combat policies remain unverified.
