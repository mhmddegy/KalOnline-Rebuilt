# Knight Edge

The matched Clean Repack Main PE has base `0x400000` and SHA-256
`D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The supplied definition identifies knight class0/index9 as
Edge with MP19, maximum rank3 and delays 800/3300/0. This slice covers
ordinary real-monster combat with a learned rank. [Matching PE ranges](../reverse/knight-edge-pe-ranges.txt).

- `0x4AEC16` constructs `0x48E110`, and `0x4AEC36` registers key9
  with vtable `0x4BC970`. The class/index pair distinguishes this skill
  from Archer Stun Arrow even though both have index9. Edge uses physical
  eligibility `0x480E80`, execution `0x481750` and preparation true stub
  `0x406970`. The normal client sends C2S16 with index, kind and target
  ID. C2S43 preparation echoes the actor, index and DWORD value. An absent
  target broadcasts S2C61 action0 when first delay is nonzero.
- The MP callback `0x48EFB0` reads configured MP at skill+0x24 with no
  rank adjustment. The interval callback `0x4820F0` uses weapon speed
  plus the sum of the first two delays minus `100*((rank+1)/2)` with
  signed division. It shares the Transcendental interval formula. The
  common dispatcher advances the independent weapon-speed normal clock.
- Power `0x48E130` adds `50+10*rank` to rolled weapon attack. Accuracy
  `0x48E150` adds `9+rank`. Contribution `0x48DE50` adds 100%
  of actual loss. The fatal additive callback `0x48E5A0` is zero. The
  ordinary monster damage callback still owns its fatal draw and limit.
- At `0x48216D` and `0x482198`, power is rolled before accuracy.
  A hit consumes the level-adjusted `0x480F80` effect roll. Success at
  `0x4821C2–0x4821D6` applies type7 with duration `rank` seconds,
  before neutral auxiliary damage `0x4821E8` and target damage
  `0x48224B`. Damage consumes its own later fatal draw. A landed edge
  can therefore apply stun even if its later damage is reduced to zero.
  Normal auxiliary damage is zero when caster field149 is zero.
- Type7 uses the same monster magic bit, timer and duplicate behavior as
  Stun Arrow. A new activation sends S2C71 **before** any damage/Rage
  notices. MP and S2C63 follow the damage stage. A failed accuracy or
  zero-damage result still takes common dispatcher callback
  `0x4818CC`. Race1 virtual `0x4B91D8+0x50` points to `0x43AEB0`,
  which selects the caster only if the monster has no current target.
  It does not increase contribution. This also applies to the shared
  Archer Stun Arrow result. A refresh retains the same effect owner.
  [Type7 lifecycle](ARCHER_STUN_ARROW.md).

The focused checks cover distinct class/index resolution, power, accuracy,
effect-before-fatal draw order, zero loss, miss and an early cast. The
guarded `-VerifyKnightEdge` fixture loads rank3 into a neutral level25
knight. It compares the surviving race1 AI1 monster's 201-damage or
defense-reduced zero-damage routes. Both require S2C71 attachment before
Rage, MP and result, a three-second stun, observed respite until expiry,
then resumed neutral retaliation and a complete retirement save. Each
attempt is kept in the raw trace. All six Original, Debug and Release
cases passed across 45 common contract records. The final builds were
warning-free. Both native suites passed 45 groups in the immediately
preceding composed build. [Runtime proof](../reverse/knight-edge-runtime/README.md).

Player targets, inactive monsters, auxiliary enchant damage, live
refresh, progression and SQL remain open.
