# Ordinary client version negotiation

This contract covers opcode 9 after the initial greeting on a ready server with System mask bit 13 clear. Static addresses refer to the active Main.exe IDB variant. The runtime observations come from the fingerprint-checked Clean Repack `MainServer - 3.exe`.

`StartThread` stores a nonzero configured Seed at `0x435430`. At `0x43544B` it defaults to `0x0ED1` (3793). Client dispatch selects opcode 9 at `0x494DEF`, tests the socket state mask `0x43` at `0x494DF8` and checks the first payload byte at `0x494E05`. Zero calls `CIOSocket::Close` at `0x494E12`.

The nonzero path computes `9052 + (challenge % seed)` using the remainder in EDX after signed `idiv` at `0x494E29`. The challenge is the positive dword previously sent in the greeting. `ScanPacket` at `0x494E56` reads the flag and little-endian version dword. The comparisons at `0x494E5E` and `0x494E70` require the dword to be at least 9052 and equal the computed value. Mismatch writes opcode 45 with reason 10 at `0x494E88` and invokes logout at `0x494E98`. Logout sets state bit 6 at `0x495BB9`. The guard at `0x4956BF` drops subsequent version requests on the logged-out socket. The matching path returns quietly under the tested System mask at `0x494EAE`.

## Original runtime

The loopback fixture passed with Seed omitted and with `Seed = 12345`. Each connection used the challenge and receive row from its own greeting.

| Response | Original observation |
| --- | --- |
| Computed dword, flag 1 | Quiet for 250 ms, then a reset after the client half-closed |
| Computed dword plus one, flag 1 | Encoded four-byte close reason 10. A repeat on the next receive row produced no second close reply. The connection reset after the client half-closed. |
| Computed dword, flag 0 | Immediate reset with no version reply |
| Matching and mismatching frames in one write | One encoded close reason 10 after the second frame. The first frame used the negotiated receive row and the second used the following row. The socket stayed open until the client half-closed. |

In the default fixture the mismatch on row 50 sent `08 00 A4 FD 3C 6A 33 33` and received `04 00 28 A7`. In the configured fixture the mismatch on row 10 sent `08 00 04 A1 09 0C 6C 6C` and received `04 00 12 20`.

In the combined default-seed trace, a single write sent `08 00 1D AD 78 EC DA DA 08 00 7C F1 45 12 6F 6F` and received `04 00 B1 F9`. OnRead masks the receive counter with `0x3F` at `0x494622`, increments it at `0x494637`, and decodes the frame at `0x49464F`. After dispatch it advances by the completed frame size and branches back at `0x4946F3`. The existing rebuild frame loop already advances the row for every complete packet.

Run `Compare-Bootstrap.ps1` with `-CasePattern 'running-client-version*'`. Each launch records the challenge, request and observed reply with its socket outcome in `client-version.txt`. Exact wire values vary with the per-connection challenge and substitution row.

## Rebuild status

The Win32 Debug and Release server sources compiled. The unit suites passed with both seed settings and rejected wrong and below-base responses. The rebuilt socket traces remain open because endpoint quarantine removed the prior server outputs. Pre-readiness negotiation, the alternate System branch, and logout effects for authenticated players also remain open.

## Operator seed change

Command 32795 opens dialog resource 131 at `0x434C14`. The edit control 1004 loads the live seed at `0x435162`. Confirm updates the same value at `0x43519E` that the client version handler uses at `0x494E29`. The tested positive change produces no additional disk log.

The confirmed original opened at the configured value 12345. The fixture changed it to 54321, passed the ordinary version cases with that seed, and reopened the dialog to confirm the new value before restoring 12345. The fixture is available with `-IncludeProtocolSeedChange -CasePattern running-operator-protocol-seed`. Cancellation and invalid input handling remain outside the verified contract.

The rebuild publishes the selected startup seed and subsequent operator updates through the same atomic value read by client workers. Its dialog accepts positive signed 32-bit values. Debug and Release C++ and resource compilation and the changed-seed arithmetic check passed. The rebuilt dialog and socket trace awaits runtime comparison.
