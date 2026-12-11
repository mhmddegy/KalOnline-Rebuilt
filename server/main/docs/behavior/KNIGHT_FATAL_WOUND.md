# Knight Fatal Wound

The matching Clean Repack Main image has base `0x400000` and SHA-256
`D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The supplied class0/index13 definition identifies Fatal
Wound with MP15, max rank5, zero configured delays, and prerequisite
UpperSlash7 at rank1. [Matching PE ranges](../reverse/knight-fatal-wound-pe-ranges.txt).

- Factory `0x4AED8B` calls constructor `0x48E170` and registers key13
  at `0x4AEDAE`. Vtable `0x4BC9D0` shares ordinary admission
  `0x480E80`, execution `0x481750`, and preparation `0x406970`.
  The request is C2S16 with skill index, target kind and runtime ID.
  C2S43 echoes the preparation actor, index and supplied DWORD.
- `0x48DF00` sets cost to configured MP plus rank, independent of outcome.
  `0x481F10` adds weapon speed to the sum of the first two configured
  delays. `0x480F20` advances the per-skill deadline and scales early
  casts by the elapsed part of the full interval. The normal attack
  clock advances separately by weapon speed. The abort notice requires a
  nonzero first delay, which the supplied default does not set.
- `0x48200D` rolls weapon damage first. The skill virtual `0x48E190`
  adds `80 + 24*rank + uniform(0,rank)`. The RNG helper `0x406E10`
  consumes no draw when rank is zero. Accuracy at `0x48DEA0` adds
  `2*rank`; its draw follows weapon power and skill power. The shared
  body `0x482000` applies no stun or timed effect.
- The target damage virtual runs only after a landed accuracy result.
  The ordinary monster callback `0x43ABB0` uses the shared defense,
  reduction, fatal and HP-limit rules. Contribution virtual `0x48DE50`
  adds 100% of actual loss. The fatal additive callback `0x48E5A0`
  returns zero. A positive neutral damage still consumes the fatal draw
  and accepts the caster's own fatal chance or forced-fatal state.
- For eligible player targets, the same skill callbacks reach
  `0x451530`. The physical fatal bonus uses half the positive reduced
  damage at `0x45178B–0x4517B7`, followed by the knight's ordinary
  +30% and level adjustment, then remaining-HP clamp. The existing
  neutral player eligibility and victim lifecycle remain in control.
  For neutral caster enchant field149, the auxiliary result is zero,
  so the S2C63 result's secondary damage word is zero.
- Common execute `0x481750` spends MP for a valid miss or hit and then
  emits S2C63 with index, two runtime IDs, attack mode, rank, primary
  loss, secondary loss and flags. Missing or rejected targets can emit
  S2C61 action0 when the first configured delay is nonzero.

The implementation scope is an ordinary learned skill against neutral
real monsters and eligible player targets. The guarded
`-VerifyKnightFatalWound` observer compares a rank2 attack against a
race1 monster with 240 HP and a rank1 attack against an eligible
level9 player. It verifies 240 actual loss, 24 Rage and MP17 with the
monster, and 113 or 114 actual loss and MP16 with the player. Cast
preparation, invalid-target or unflagged abort, result order, both
player audiences and complete retirement are asserted. The fixture
checks every retry and natural outcome on the wire before projecting
variable values for the comparison. The six Original, Debug and Release
cases matched 64 common contract records. The monster loss was 240 and
player loss was 114 in each image. Both Win32 builds were warning-free
and both native suites passed 45 groups. [Runtime proof](../reverse/knight-fatal-wound-runtime/README.md).

The alternate player damage roll, fatal casts in a running process,
progression, auxiliary enchant damage, special monsters, broader war/PK
policies, weighted reward settlement and actual SQL remain open.
