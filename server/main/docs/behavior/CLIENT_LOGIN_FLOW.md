# Client login and character selection

The confirmed original passed a complete loopback test from client login through character selection. The fixture uses a synthetic account and character, disposable working files, and loopback Auth and DB peers.

| Step | Static evidence | Original runtime observation |
| --- | --- | --- |
| Submit client login | `CSocket::Process` opcode 2 at `0x494F95` forwards at `0x495118` | Auth received the synthetic login correlated with the client socket ID. |
| Accept the account | `CAuthSocket::Process` at `0x40172B` calls `CSocket::OnLogin` at `0x495770` | Main requested the character list with DB opcode 33, the same socket ID, and the test account ID. |
| Deliver the roster | DB opcode 0 at `0x40CF13` calls the roster handler at `0x4958F0` | Main sent client opcode 17. The empty response carried zero characters. The populated response preserved the supplied character record. |
| Select the character | Client opcode 10 at `0x4953B6` calls `CSocket::LoadPlayer` at `0x495D30` | Main sent DB opcode 1 with the selected character, account, and socket IDs. |
| Disconnect while the load is pending | `CSocket::Logout` | Auth received a logout and the original reached normal ordered shutdown. |

Run `Compare-Bootstrap.ps1 -IncludeClientLoginFlow -CasePattern running-client-login-character-selection` with the standard executable arguments. The fixture records the roster request, decoded roster, and selection request in `login-flow.txt`.

The rebuilt session correlates the Auth result and DB roster with the accepted client connection. It forwards character selection and sends one Auth logout when the authenticated client disconnects. `CharacterRoster.cpp` owns the active and deleted roster frame layouts and the optional billing frame. `ClientSession.cpp` controls reply order and the transition to character selection.

The native loopback fixture passed in both Win32 configurations. It exercises a rejected login and successful retry on the same socket, the populated roster, the character-load request, and logout while that load is pending. The rebuild also returns a retryable error to a client whose Auth request was outstanding when the Auth connection dropped. The original's pending-login recovery remains unverified. The executable byte comparison is deferred. [Character-load outcomes and activation](CHARACTER_LOAD.md)

## Rebuilt sibling sessions

Both MainSvrT Win32 component harnesses passed the ordinary login and logout path alongside rebuilt AuthSvrT game listeners and rebuilt DataSvrT. The Auth fixture uses its production game socket, account lookup and login cache with a disposable ODBC DSN. Main verified missing-account rejection, successful retry, saved destinations, restart on the same connection, and owned roster deletion and restore.

The fixture verified matched Auth SQL admission and logout rows for both accounts and both client endpoints. DataSvrT recorded both property saves and the delete-and-restore transitions. The seeded account and character rows matched the initial catalog after each run.

The Auth fixture uses sibling commit `7330ffc`. The tested Win32 fixture hashes were:

| Build | SHA-256 |
| --- | --- |
| Debug | `8238C3A19D3B6864C40D894DDEDEBCEF7E46AC47A65B0FCD7D1D79ECE415F306` |
| Release | `C0037E5A4DE8EC610596F3DC25C161B44082884209E002DF51CE85D9B8F03BB1` |

The integration exercised the component harnesses and left the running Auth service untouched. Full application and matching-original comparisons remain open. [Reproducible integration fixture](../../tests/unit/README.md#live-datasvrt-fixture)
