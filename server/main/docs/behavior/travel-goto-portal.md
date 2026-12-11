# Goto destinations and portals

## Static evidence

The matching Clean Repack `MainServer - 3.exe` (SHA-256
`D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`)
is the source for this contract. The captured instructions and bytes in
`docs/reverse/travel-goto-portal-primary.json` were compared to the PE with
image base `0x400000`. These are static observations, not a runtime parity
claim.

- The goto setter at `0x40E8D0` reads a language index, destination map,
  pixel X, pixel Y, and Z. The language lookup at `0x432EF0` supplies the
  string key; a missing index logs the missing-word message and supplies an
  empty key. Registration at `0x40E990` retains the first entry for a key.
- The portal setter at `0x40EA90` reads country mask, source map and tile
  rectangle, then destination map and raw pixel X, pixel Y and Z. The load
  callback at `0x40EC10` registers entries whose mask contains the configured
  country bit, preserving authored order.
- Movement at `0x491460` calls the portal consumer only when the destination
  tile has attribute `0x10000`. The consumer at `0x40EC70` examines player
  tile coordinates against the rectangles with `PtInRect` semantics: left and
  top inclusive, right and bottom exclusive. It selects the first match and
  does not compare the stored source map. It sets general-state bit `0x1000`
  and calls the travel-offer function at `0x45CC90` with mode zero and the
  unscaled destination coordinates.
- The original GM goto paths near `0x461B26` and `0x462549` look up a named
  destination and use travel-offer mode one, including a path targeting another
  player. Their complete command dispatch and authorization behavior is not
  yet reconstructed.

## Rebuild scope and gaps

`CObjectConfig` registers goto and portal entries into `CWorldMaps`; movement
checks the destination tile and queues an offer for a matching portal. The
focused map fixture covers the tile attribute, rectangle bounds, ordered
selection, and first-key destination behavior. It does not establish original
runtime parity. The existing travel-offer implementation performs bounded
destination validation and needs comparison with the full original
`0x45CC90`/`0x45CD80` behavior. GM goto dispatch remains unresolved. Malformed
input behavior has not been compared with the original parser. Real-config
startup, portal use, and actual game entry require independent runtime checks.
