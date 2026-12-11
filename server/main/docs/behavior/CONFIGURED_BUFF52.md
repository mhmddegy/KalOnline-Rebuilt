# Configured buff52: monster damage reduction

The supplied configuration's item877 is an unpaid plural General item with `(buff 52 3600 7)`, effect6 and a 1300 ms use cooldown. The rebuilt action admits that literal shape, attaches timed group32 mask `0x400`, queues the ordinary state notice and Data25 insert, consumes one item with reason9, and broadcasts effect6. The original factory ignores the authored magnitude7 for this effect. Saved type52 rows load as a seconds counter and survive the revival group256 clear. [Matching original instructions](../reverse/CONFIGURED_BUFF52_PREREQUISITES.md)

When an ordinary monster hits a player carrying this state, the original player damage routine subtracts signed damage divided by10 after its ordinary damage processing and before the HP clamp. The check applies to the victim and is skipped for player attackers. A separate seven-percent fallback mask is not implemented by this slice. The rebuilt normal monster attack path implements the same bounded branch.

## Verification and limits

Both Debug and Release Win32 builds and their focused native tests passed. The native tests include item-definition recognition, saved-row decoding, group ownership, damage reduction and a player-attacker bypass control. The matching Original, Debug and Release each passed one normal-entry saved-buff comparison: a 600-second type52 row produced the state notice; a scripted monster's neutral 25-point hit became 23; the character saved HP126 and issued a Data25 countdown update on retirement. Random missed attacks are retained in the raw traces rather than asserted to match across runs. [Inputs, image hashes and traces](../reverse/buff52-combat-runtime/README.md)

The item877 use/debit/effect, natural expiry, the player-attacker bypass against the original, other monster attack or skill families, SQL/reload, failure handling and the separate fallback mask remain unverified. The process comparison uses authored fixture data and scripted loopback peers; it does not establish full server parity.
