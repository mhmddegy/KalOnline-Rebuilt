# Entry protection and the player timer

Ten virtual intervals and 20 selected instructions match the Clean Repack original and the active MainServer IDB. The original executable SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. [PE and IDA evidence](../reverse/entry-protection-evidence.json)

## Flag and deadline

On ordinary world entry, `CPlayer::GameStart` sends the entry acknowledgment at `0x45846E`. It then checks the KO state bit and, for a standing player, sets general-state bit `0x2000` at `0x458494`. The instructions at `0x458499–0x4584AA` sample the DWORD server clock, add 10,000, and store the deadline in `CPlayer+0x5A8`. The flag records active protection separately from the deadline.

The player timer calls `CPlayer::Tick` for each registered player at `0x44FEF9` and rearms timer 1 for 1,000 ms at `0x44FF0C–0x44FF14`. The player tick samples `GetTickCount` at `0x452667`. It checks the active bit, then takes the unsigned below-deadline branch at `0x4526C3`. At or beyond the deadline the tick clears the bit at `0x4526CD` and writes the sampled tick at `0x4526D8`. Until that sampled visit, the flag can remain active after the deadline has elapsed.

The aggressive monster's selector at `0x490C89` tests the active flag without reading the deadline. A stationary ordinary player can therefore remain ineligible at a stop that falls at 10 seconds after entry and before the next player visit. The player can become eligible on a later scan after the flag clears. [Monster acquisition](MONSTER_ACQUISITION.md) · [World entry and scene](WORLD_ENTRY.md)

## Immediate cancellation and normal attack timing

The ordinary movement guard clears the active bit at `0x46CDF9` and writes the current tick at `0x46CE07`. Normal attack dispatch C2S 15 clears it at `0x45325E`. The C2S 43 and C2S 16 branches do the same at `0x4532E0` and `0x4533A4`. Each replaces the deadline with the sampled tick when it clears protection. The movement and attack paths test the bit first, so an action after a completed clear does not reset this clock again.

The same field serves normal attack pacing. `CPlayer::Attack` reads `+0x5A8` at `0x45C80B` and writes its next deadline at `0x45C858`. A protection clear, including a sampled timer clear, also resets this pacing field to the sampled tick.

The rebuild keeps an explicit active flag and uses its normal-attack deadline as the original shared DWORD. The player timer clears it at unsigned equality or later, and eligible movement or combat clears it immediately. Scene snapshots, saved-destination eligibility and monster acquisition read the flag directly. No reader silently expires it from wall time.

Both Win32 native suites passed the deterministic boundary: with the player timer held and the deadline due, two monster visits stayed quiet and a new viewer still saw `0x2000`; one sampled player tick cleared it, the next viewer saw zero and a later stop acquired the player and led to chase, damage and an exact save. All fifteen native groups and both solution builds passed afterward. The nine fast acquisition process comparisons also passed again for the original and both rebuilds.

The original process cases cover active protection and immediate cancellation by normal movement. A near-deadline original process comparison remains outside the existing timing fixtures, as do explicit DWORD-wrap and nonneutral state cases.
