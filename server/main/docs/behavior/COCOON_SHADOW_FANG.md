# Cocoon ShadowFang (71)

[Matching PE table 0x4BF7B8](../reverse/transformation-prerequisites/CONSUMED-SKILL-VTABLES.json) binds 48B230 to the configured slot. It consumes a target kind/id and three signed movement deltas. Important ordering: the normal skill relocation owner 491460 processes the move before the target lookup or Rage cost. That path uses finished skill movement notice 102, a correction/portal gate inherited from ordinary movement, and the slot's special 100-pixel horizontal limit. The tested unavailable point is a landing outside the loaded map, not a collision flag. This does not change ordinary movement limits or add authored-map collision behavior.

- The map-edge landing failed with private 67/68, then sight abort 61, with no cost or relocation.
- A valid +16 move to X32 published the actor-bound 102 even though the selected monster was missing. Abort followed without payment, and an independent Original-only control retired at X32 in Data2.
- A second accepted +64 move to X96, with a live ordinary monster target, published 102 first. Its natural level roll attached 21 and 22, exposing masks 0x00800000 then 0x01800000. The original ordinary monster emitted no movement-property packet for 21. One Rage7 debit and a targeted 63 followed. On the ten-second natural visit, 22 and 21 cleared in reverse insertion order even after the owner exited the form. Data2 records X96, followed by Data20 and Auth retirement.

## Verification

`Compare-Bootstrap.ps1 -VerifyCocoonShadowFang -CasePattern running-client-cocoon-shadow-fang`: both Original-only variants passed before running three images (mainsvrt-parity-2d28823fae0043129d55fbfa49f95f04). Original, Win32 Debug and Win32 Release matched 38 normalized records, with [contract](../reverse/cocoon-shadow-fang-runtime/contract.txt) SHA-256 2933D5283691E01B28437B66F75B745F653927226E9F5169C19B28370C8F0FD1 before checkout newline conversions. Both native suites passed 45 checks and both builds ended with zero warnings/errors. The ordinary movement and correction regression (Mage Frost Movement) also passed Original and both Win32 builds. Native checks cover exact signed delta decode, marker independence and shortened reapplication via the existing timed-effect behavior.

The fixture uses a synthetic class-minus-one available setting on an ordinary species-zero egg, not the retail species-four asset configuration. The server continues to use each actual loaded definition's species, tier and Rage values. It verifies accepted ordinary monsters, not player-target permissions/property effects, special monsters, portal travel, second-player movement audiences, or actual client/SQL. Runtime negative-proc sampling, rollover, combinations with unrelated effects and full authored-map movement parity remain outside this proof. Slot 66 remains open.

| Image | SHA-256 |
| --- | --- |
| Original | D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4 |
| Debug | B6469A1B982A416054CA28A73B4B5E59CD34F8CBF8D57B8BD367CB27A98DCD36 |
| Release | 40C88AE347133D5408D0740B42D34504A8D611FE70803B4A3A0CADEE54120918 |
| Native Debug | 4573AF191B619F8F0BB9A99FE3AD99B34B8A86823D726FDA3DE74C16A09E3D5F |
| Native Release | F9A462063565426CB453DDDEE0EF0B36C87E8C369E9555EBB70386A1B5E1E769 |
