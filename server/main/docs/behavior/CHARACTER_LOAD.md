# Selected character load

DB opcode 4 reads the session ID and outcome at `0x40D041` and dispatches to the client socket at `0x40D066`. `CSocket::OnLoadPlayer` starts at `0x495E50`. Outcome 2 clears the pending load and sends client opcode 67 with message 7 at `0x495F44–0x495F51`. Outcome 0 clears the pending load and sends message 8 at `0x495F6B–0x495F78`. The source evidence also uses the missing-character message for other outcomes outside 1 and 2.

Outcome 1 enters `CPlayer::OnLoadPlayer` at `0x456C40`. The flow keeps a strong player reference while it processes the reply and sets the socket's loaded-session state only after activation succeeds. Creation checks for a map registered through `CInitMap::OnLoad`. It then registers the live player identity. Map insertion happens later, at the client's separate start request, through `CPlayer::GameStart` and `CSMap::SetOnMap`.

The success fixture uses a generated map and a synthetic, guildless character carrying a supported General item. It checks the inventory and loaded-session acknowledgment before the separate world-entry request.

### Registered map prerequisite

`CInitMap::Set` at `0x420CE0` handles `index`, `kind`, and `xy`. The coordinates select a file named `n_%03d_%03d.ksm` in the configured Map directory. `CInitMap::OnLoad` at `0x420E10` registers the surface cell. The version-1 tile reader at `0x48FFB0` reads a little-endian version value followed by 256 × 256 32-bit attributes. `CSMap::FindSMap` at `0x491080` checks whether a surface exists for the supported map ID range. The rebuilt startup parser publishes the map registry after reading all startup configuration files.

## Rebuilt behavior

DB load results are delivered to the owning session only while a character load is pending. The session returns to character selection after a rejection. The Debug and Release loopback fixture passed both rejection responses, selected the same character again after each response, and then logged out while a final load was pending.

For outcome 1, the rebuilt server decodes the guildless record with persisted skills, inventory, account storage, and quest flags. Nonempty skill and quest snapshots precede the map registry check in that order. A missing surface or unsupported record returns the client to selection. A successful activation reserves the loaded character ID and sends inventory, the loaded-session acknowledgment with X and Y, and the default map state. Logout releases the reservation. [Persisted skills](CHARACTER_SKILLS.md) · [Persisted inventory](CHARACTER_INVENTORY.md) · [Account storage](ACCOUNT_STORAGE.md) · [Quest flags](QUEST_SNAPSHOT.md)

Both Win32 functional suites passed the generated-map startup, unavailable-surface recovery, and activation of the same character in successive sessions. The loaded-session clock uses local hour and minute. The full property snapshot, other nonempty character collections, and executable byte comparison remain open. [Separate world-entry transition](WORLD_ENTRY.md)

The Debug and Release component harnesses loaded the guildless record directly from both rebuilt DataSvrT configurations. The latest disposable SQL fixture verified the active and deleted rosters, owned skill, inventory, storage and quest rows, persisted X and Y, and an unchanged catalog after logout. Both rebuilt AuthSvrT game-listener configurations passed the same sessions.
