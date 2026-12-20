# Cocoon Tempest (65)

[Matching PE vtable 0x4BF588](../reverse/transformation-prerequisites/CONSUMED-SKILL-VTABLES.json) binds slot 65 to the same caster-centered area executor 0x484710 used by Mage Wide Ice. The virtuals are distinct: permission 0x48AE00, power 0x48AE50, Rage debit 0x48AF90, and Tempest controls 0x48AE70. Attachment requires positive damage followed by the ordinary level roll. Tempest power is base Intelligence + signed magic roll / 2, not Wisdom, and uses elemental channel 1. Type 0 owns the movement effect, while type 20 independently owns the 0x00400000 marker on ordinary monsters. Expiry of the pair on the same visit follows their reverse insertion order.

The player sends only the slot byte. The server snapshots the clipped radius-two tile square around the caster and uses the same reverse tile scan as the already verified Mage area path. This slice implements neutral ordinary monsters, not Player or special-monster damage. It broadcasts opcode 10 form zero for damage, resolves its controls before the next target, then publishes one private Rage debit and one self-targeted opcode 63.

## Verification

`Compare-Bootstrap.ps1 -VerifyCocoonTempest -CasePattern running-client-cocoon-tempest`: Original-only first, then Original, Win32 Debug, and Win32 Release (mainsvrt-parity-e3d4e30a62a94010a9b0e334369f3491). The three images matched 34 normalized records. The [contract](../reverse/cocoon-tempest-runtime/contract.txt) SHA-256 was 17DF0ABFC13C18E7542398A30556690499DC114E8B942D4E9895C5DFA74D325F before checkout newline conversions. Both native suites passed 45 checks; both builds ended with zero warnings/errors. The preceding Lightning Blast contract also re-passed Original and Debug after the elemental arithmetic was shared. Mage Wide Ice slow regression passed all three images.

The synthetic species-six tier-two fixture exercises a two-tile boundary target, nearby target and a third target three tiles away. The first two take fixed damage 4 in observed traversal order, one cast costs Rage5, and only admitted targets can show the exact control/expiry triplets. Tests check every observed effect's actor and timing even after form exit. Unforced RNG draws can attach one or both, so the normalized contract records the invariant verified behavior and raw fixture traces retain which targets procced; all three runs separately require at least one proc. This does not establish exact RNG streams. Native tests also cover the power and resistance adjustment, zero damage, individual marker deadlines and type-0 movement.

Same-tile multi-resident behavior, independent base-INT/WIS runtime discrimination, repeated mixed-effect combat, lethal drop/experience order, player and special targets, actual client and SQL are not claimed. Slots 66 and 71 remain open.

| Image | SHA-256 |
| --- | --- |
| Original | D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4 |
| Debug | 4D1D7BE7245A95786785663AB8DC36362ECCB60E87D1D14499CC20A49CFAF10A |
| Release | 7A986398DFC966CA4E2C6256231940F10531629FDACCDD38EE9E48F19E25E0CC |
| Native Debug | 33B5E9C732805F74828B87DECB0640C53F0731D2C6F08A6818100343E696C00E |
| Native Release | 4F77C2711A160553A966106C5D3CCAB3838587176EB151C002588F3EC0B37468 |
