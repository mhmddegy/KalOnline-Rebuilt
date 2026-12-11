# Archer Stun Arrow

The statically recovered route covers a class2 archer's learned skill9 on live
generated race0/race1 monsters. The matching Clean Repack PE at base
`0x400000` has SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`.
The addresses below are virtual addresses. Supporting ranges were compared
byte-for-byte against the active IDB and the matching PE.

## Combat

- Registration `0x4B1437` calls the Stun Arrow constructor `0x48E230`; the
  class/index key `0x20009` is at `0x4B145A`. Its vtable `0x4BCB50` shares
  the ordinary physical admission `0x480E80`, execute/response `0x481750`,
  and true preparation predicate `0x406970`. C2S16 consumes index, target
  kind and target ID. C2S43 preparation uses the actor/index/target result.
- The supplied skill definition sets MP50 and a first delay of 3000 ms.
  `0x48DF00` adds rank to MP, `0x48DE80` subtracts 100 times rank from the
  sum of the first two configured delays, and `0x48DEA0` adds twice rank to
  accuracy. The common normal-attack clock still resets to weapon speed.
  `0x48E0E0` gives +50% monster contribution. The vtable fatal additive
  callback `0x48E5A0` returns zero.
- `0x4829BC` loads the pointer at player+0x284. From `0x457071` and
  `0x47F72E`, this is the embedded skill owner at player+0x270, plus
  the slot offset `8+4*3`. The slot key `0x20003` at `0x4B1202`
  identifies Shot. Its vtable `0x4BC6F0+0x10` invokes `0x481F60` with
  base zero and returns the capped Shot bonus
  `min((7*ShotRank*effectiveDexterity/4)/2+50, 70*ShotRank+200)`.
  The Stun raw attack is weapon attack plus that bonus and twelve times
  Stun rank. Without learned Shot it is zero. `0x482A00` still draws
  weapon power before the accuracy roll in either case.
- The common result callback at `0x4818CC` can select the caster as the
  initial monster target after a miss or zero damage, with no added
  contribution. The race1 target path at `0x43AEB0` preserves an
  existing target. For Archer Stun Arrow this takes place after the
  effect callback on zero loss. Both stationary profiles match all
  three images after the correction. [Follow-up evidence](KNIGHT_EDGE.md), [regression](../reverse/archer-stun-runtime/edge-regression/README.md).
- An accuracy hit continues through target damage at `0x482AB4` and also
  consumes a separate 1–100 stun chance draw, including on zero damage or
  death. `0x480F80` reads `0x4D8CAC`. Odds at same level through target +9
  are 89, 83, 74, 65, 56, 48, 32, 19, 5 and 3 percent, with larger target
  advantages clamped to +9. For caster +1, +2, and +3 or more, odds are
  91, 93 and 95 percent. `0x482AD4` checks the target is still normal
  before attaching, and `0x482ADD–0x482AF3` supplies effect type7 with
  whole seconds equal to signed rank divided by two, plus one.

## Monster effect

- Factory `0x40297E`, constructor `0x405DE0`, and vtable `0x4B4708` create
  type7/group4. `0x407010` sets ordinary magic bit `0x100`. The target
  publishes the whole ordinary magic mask in S2C71 with actor DWORD and
  QWORD state, before the caster's S2C69 MP and S2C63 skill result.
- The effect updates the monster action deadline and calls virtual
  `0x439880` to set the movement deadline and mark an existing chase path
  for replanning. `0x43E470` discards the old path. Monster attack and
  movement masks at `0x43D510` and `0x43DBD0` include the stun bit.
- Duplicate callback `0x4070A0` retains one effect per owner. The five
  successive refreshes shorten each new duration by 25%, 50%, 75%, 90%
  and 95%, using the original table at `0x4D8CE4`. A sixth refresh is
  declined while the previous deadline plus 600,000 ms is greater than
  the current tick. An active refresh changes deadlines with no separate
  magic-state frame.
- The monster's approximately one-second visitor at `0x43D140` calls the
  effect tick `0x407200`. At the deadline, expiry `0x407080` clears the
  magic bit and publishes the current mask while retaining type7's
  refresh history. A later successful application can publish the bit
  again. Death clears the owning monster's active effect before the
  corpse/disappearance action.

Focused checks cover hit/miss and zero damage, the learned Shot bonus,
percentage boundaries, refresh reduction, expiration and reactivation.
The guarded `-VerifyArcherStunArrow` process fixture exercises the normal
login, stored skills, full world entry, C2S43 preparation, invalid target,
landed attack and zero-loss control on a stationary race1 monster, and
observes natural expiry before retirement. The authored fixture uses MP20
and 1,000 ms base delay to allow bounded attempts, with the exact live MP
and health-loss effects checked. Positive damage uses rank2 Shot and
effective Dexterity5. The zero-damage profile instead learns Flame6, the
same input that produced a stun without a preceding Rage frame in the
[v2 Original diagnostic](../reverse/archer-stun-runtime/ORIGINAL_V2.md).
Both profiles matched Original, Debug and Release across 42 common
records. The Shot profile landed 90 damage and added 9 Rage per hit.
The Flame profile applied stun with zero HP loss and no Rage. All casts
debited MP21. Natural expiry was observed between 1312 and 1516 ms across
the six process cases. Raw traces retain the Release hit that failed its
effect roll before the accepted retry. Both clean Win32 builds and all
45 native test groups in each configuration passed. [Runtime proof](../reverse/archer-stun-runtime/README.md).

Active retaliation, runtime refresh, race0 and race6, player-target
control, mixed control-effect death order, elemental-enchant secondary
damage, legal progression and actual SQL remain open.
