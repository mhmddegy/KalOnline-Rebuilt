# Accepted Socket Registry

| Auth IDA anchor | Behavior |
| --- | --- |
| `0x416430`, `0x4080A0`, `0x404A60` | Game and command sockets share the same base constructor and ID source. The ID cursor at `0x445954` starts at zero and the constructor increments it. The peer address is stored in network order. |
| `0x413E00`, `0x413E70`, `0x4140E0`, `0x414120` | A spin lock protects the ID map, count and circular list. Insertion is before the sentinel, so the first element is the oldest. The registry borrows the socket pointer. |
| `0x413FA0`, `0x414020` | Find by ID, or scan the ID map in key order for a server ID. Both take a reference before unlocking on a match. The caller releases that reference. |
| `0x413EE0`, `0x413F40` | Shutdown pins the oldest socket under the lock, unlocks, closes and releases it, then repeats. The pending-write accessor overwrites its result for each socket and returns the last socket's count. |
| `0x4065B0`, `0x4164C0`, `0x4067A0`, `0x416720` | Both socket variants enroll before posting their initial read and checking the subnet. Both remove the socket on close. The game variant additionally clears status and logs out users. |

The rebuild provides a shared abstract socket and registry for the concrete game and command classes. Its base close tolerates a socket that failed IOCP association before enrollment. The original removal code assumes enrollment. The rebuild inserts into the map before committing the list links, so allocation failure cannot leave a partially enrolled socket.

The native command listener constructor at `0x4082E0` calls `CServer::CServer`, which delegates to `CIOServer`. The rebuilt command and game listeners both derive directly from `CIOServer`. Their sockets still enroll in the same `CServer` registry. [Constructor and destructor instructions](../reverse/socket-function-ownership.json)

Local Win32 loopback covers enrollment, both lookups, shutdown removal with live lookup references, final destruction, and rejection after the initial receive was posted. The concrete game and command factories use the same registry, and their tests verify the game greeting, separate subnet lists and socket removal. Original shutdown traces remain open.

## Character-copy routing with duplicate server IDs

The character-copy request calls `CServer::ScanSocket` at `0x416EA2`. The scan at `0x414020` walks the ID map in key order, selects the first socket with the requested server ID, and acquires its reference under the registry lock. The answer path uses the source socket ID. [Scan instructions](../reverse/function-414020-disasm.json) · [Game dispatcher](../reverse/function-416a50-disasm.json)

The Debug and Release Win32 unit fixture registers server ID 116 on two live game sockets, registering the higher socket ID first. The first copy request arrives only at the lower socket ID, with the exact rewritten source ID and payload. After that socket closes and is destroyed, the next request goes to the surviving match. Its opaque answer reaches the original source. The fixture also checks the result 5 reply for an unknown server ID and silence for an answer addressed to a closed source socket. A matching original runtime trace remains open. [Unit fixture](../../tests/unit/ConfigTests.cpp)

## Accept during listener Stop

The native callback at `0x40F410` accepts one socket, calls its factory, initializes the result and releases the factory reference. Game and command initialization insert into the shared registry before posting the first receive. `CIOServer::Stop` at `0x40F3E0` independently invalidates and closes its listener. The application stops command and game in that order at `0x403900` and then drains the shared registry at `0x40390A`. The native instructions leave open the runtime interleaving between socket initialization and that drain. See the [accept and shutdown instructions](../reverse/listener-accept-shutdown.json).

The rebuild serializes accept and initialization against listener Stop with a shared mutex. The Debug and Release Win32 `-VerifyListenerAcceptShutdown` fixture connects two loopback clients per listener, using the real game and command socket factories. It posts the same completions the wait callback posts, with an explicit queue order. The first command socket registers and answers a command. The first game socket is accepted and held before registration. Stop remains pending while the game initialization is held. Once initialization resumes, both socket IDs are present after listener Stop and before registry drain. The game greeting and command reply identify the accepted clients. The drain removes both IDs, and the two additional queued callbacks create zero sockets after Stop. All four clients observe closure. See [the fixture](../../tests/parity/verify-log-flush.ps1).
