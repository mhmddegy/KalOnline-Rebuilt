# Character restart and exit probes

## Original MainSvrT static evidence

The entered-character dispatch uses the gate `(bits & 9) == 8` for both requests. Opcodes below are decoded values.

| Client request | Body | Original effect |
| --- | --- | --- |
| `C2S_RESTART` (`19`) | One byte equal to zero | Returns the authenticated connection to character selection. |
| `C2S_RESTART` (`19`) | One nonzero byte | Sends `S2C_RESTART` (`29`) with one eligibility byte. |
| `C2S_GAMEEXIT` (`27`) | Empty | Sends opcode `93` with one eligibility byte. |

The restart case starts at `0x452FA8` and reads the body byte at `0x452FCF`. A nonzero byte checks whether at least 10,000 milliseconds have elapsed since the last damage and whether `MState & 0x20` is clear at `0x452FE5–0x453002`. The tick subtraction is unsigned. The reply encodes the combined result as `0` or `1`.

The exit probe applies the same test and replies at `0x4530CD` or `0x4530E7`. Both probes leave the character and client connection in place. A later ordinary disconnect follows the character save path. [Character save](CHARACTER_SAVE.md)

## Return to character selection

A zero restart byte calls `CPlayer::GameRestart` from `0x45305B`. It invokes one-shot character deletion at `0x4585BA` to save and release the entered character. The path detaches the player and clears the entered bit at `0x458612` and `0x458628`. It then sends DataSvrT opcode `33` with `dd` socket ID and account ID at `0x458653`. The connection remains authenticated on the same socket and receives its new rosters through the ordinary roster handlers. [Client login and roster flow](CLIENT_LOGIN_FLOW.md)

## Verification scope

The Debug and Release Win32 synthetic fixtures checked both eligible probes, the property save before the roster request, placement release, and re-entry on the same authenticated socket. The fixture also checked that a stale saved-destination response from the first activation is ignored. [Saved destinations](SAVED_DESTINATIONS.md)

Both DataSvrT-backed runs refreshed the rosters, loaded the same character, re-entered the world, and recorded two disposable property saves for restart and final disconnect. The seeded SQL values remained unchanged. The covered sessions have no damage or revival-state transitions. Matching-original runtime comparison remains open.

A later two-worker run caught a sibling ODBC cursor failure during the restart roster query. DataSvrT commit `33923da` gave its save and roster handlers private cursors, as in the archived original. Three subsequent disposable runs passed Main's same-connection restart in both configurations without an invalid-cursor fetch. [Sibling save cursor ownership](../../../DataSvrT/docs/behavior/OPCODE_02_SAVEALLPROPERTY.md)
