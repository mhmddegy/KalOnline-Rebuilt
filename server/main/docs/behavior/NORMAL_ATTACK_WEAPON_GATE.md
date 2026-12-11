# Normal attack weapon prerequisite

Static recovery confirms that ordinary C2S15 does not provide an unarmed fallback. The matching original entry45C740 calls427BE0 with bit0 at45C769 and returns before target lookup when the bit is clear.427BE0 reads player+0x234;427BB0 sets the selected bit. Weapon loaded-wear427AA0 sets bit0 at427B22 after class/level and occupancy checks; manual wear428140 sets it at4281FD before effects and notices. Two-hand subtype21 also sets bit12 after checking the shield slot. This audit concerns the bit0 prerequisite only; it does not broaden special weapon/effect support.

The five captured functions independently match3098 bytes of the original PE, SHA256 D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4. [Instructions, decompilation and disk audit](../reverse/normal-attack-weapon-gate-evidence.json). The active IDB currently identifies that same input, x86, image base400000, entry4A1A83.

The rebuild's normal entry point requires a supported equipped weapon. Existing native normal-combat and ordinary-monster-death scenarios exercise an unarmed observer request, fence both client streams with ordinary C2S27/S2C93 and require Data to remain quiet. Both complete root suites pass79 checks on e7f42c7; [image-bound acceptance](../reverse/mage-fire-main-integration.json). No production change is necessary for this prerequisite.

This is static recovery plus rebuilt verification. A dedicated matching-original unarmed differential is not newly recorded by this audit. Full occupancy-bit lifecycle, unsupported weapon constructors and malformed speed modifiers remain governed by their respective equipment/combat contracts. Do not add an unarmed damage path based only on the absence of a reconstructed subsystem.
