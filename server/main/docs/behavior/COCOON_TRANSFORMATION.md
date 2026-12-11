# Race-zero cocoon transformation

This slice uses the existing race-zero cocoon inventory row and
Data20 writer. The matching Clean Repack PE has base `0x400000` and
SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The C2S82, equipment, timer and scene ranges matched
the active IDB and matching PE before implementation.
[PE ranges](../reverse/cocoon-form-pe-ranges.txt), [full static contract](../reverse/transformation-prerequisites/CONTRACT.md).

- C2S82 `0x4555B7–0x45560B` accepts an entered actor and mode/tier.
  Mode2 bypasses the normal tier, terrain and Rage checks. Other modes
  require tier1–3 and General0x30 clear. `0x46BA77` checks terrain
  0x20000 before signed Rage thresholds 34280, 137140 and 308571
  at `0x4D669C`. Refusals are private S2C67/67 and S2C67/66.
  Once transformed, a repeated preparation or activation is quiet
  after the earlier checks. Mode0 announces S2C61/12 and changes no
  resource. Mode1 requires the worn cocoon.
- Worn initialization `0x42E820` applies slot10 and the race-zero
  attribute callbacks. `0x42EA00` adds Strength `grade/2+1`,
  Health `grade/4+1` and Dexterity `grade/6+1` in that order.
  Manual wear `0x42EAE0` sends private S2C5 before Data4. Manual
  removal `0x42EBD0` is refused while transformed. Otherwise it
  subtracts the same attributes in forward order, sends private
  S2C6 and queues Data5 followed by Data20 flag0.
- `0x42F300` requires the requested tier at or below signed
  `(grade-1)/10`. It applies movement percent+30 and, for tier2+,
  defense36/45. The subsequent percentage29 callback is a no-op in
  the concrete player. Tier3 also applies physical+4% and magic+1%.
  After these notices it sets General512 and broadcasts S2C61/13
  with the tier byte. No immediate Rage debit or Data write occurs.
  `0x42F460` reverses the modifiers in the same order before clearing
  the flag and sending S2C46. It does not unequip the cocoon.
- `0x452A7F–0x452B06` services the independent DWORD Rage deadline
  after paired PvP visits. The first due tick can follow activation
  immediately. Tier1/2/3 consume 357/761/857 through private property35,
  then schedule 5000 ms when positive or 60000 ms at depletion. A
  later due visit exits when signed Rage is nonpositive. Activation
  and explicit exit retain the original timer. The ordinary death
  tail exits before the death action. Normal retirement uses the
  existing Data2 then worn Data20 order.
- The scene writer pushes actor+0x458 at `0x45CFE3`, projecting the
  active race-zero tier into S2C50's existing TFlag byte. Teleport
  retains it. No synthetic exit is emitted during a normal retirement.

Draft files remain intact. The entered slice uses the currently
committed cocoon item and save representation. Additional species scenarios,
ride producers, mixed-effect gameplay, and wider SQL behavior remain open.
[Species6](COCOON_SPECIES.md), [Fury](COCOON_FURY.md), [cocoon growth](COCOON_GROWTH.md).

The guarded `-VerifyCocoonTransformation` fixture covers a manual
grade11 tier1 wear and removal plus loaded grade31 tiers2 and3. It
asserts the whole initial scene and property frames, private refusal,
quiet ownership and grade branches, ordered activation and exit
notices, the first due Rage debit, and exact Data4/5/20/2 and Auth
retirement. Original, Debug and Release passed all nine process cases,
with 81 common contract records. Both builds passed without warnings
and native46 each passed. Native cases cover grade and Rage boundaries,
effect plans, unsigned deadline behavior and the active scene TFlag.
Active scene, death/teleport, and a naturally depleted form need their
own original process checks. [Runtime proof](../reverse/cocoon-transform-runtime/README.md).

The separate [composed SQL fixture](COCOON_TRANSFORMATION_SQL.md) verifies rebuilt Main/Data grade11 wear, tier1 activation/exit, retirement and worn cold reload in all four Debug/Release pairings. It freezes the clock before a Rage visit and does not compare the original server against SQL.
