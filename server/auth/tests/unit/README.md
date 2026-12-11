# Unit Tests

Planned deterministic coverage:

- `ConfigTests.cpp` covers recovered `CConfig` grammar, defaults, duplicate keys, quote escaping, nested lists, invalid comma handling, timestamp access and `Close` semantics.
- The same executable verifies the recovered DB credential DES algorithm against ciphertext `49 C6 D8 C2 78 52 33 11` for plaintext `secret`, plus raw encode/decode length behavior.
- The same executable checks the 60-row native-addressed SQL catalog, lookup behavior, ordering and password-statement execution kinds.
- Login password substitution-row 36 is checked against native ciphertext and a decode round trip.
- Compile-time and runtime checks enforce the native 52-byte `CLogin` field layout; disposable ODBC/cache-race tests remain in the integration lane.

Build through `AuthSvrT.sln` (or the root `KalOnline.sln` / `build.ps1 -Component Auth -RunTests`), then run `bin\Win32\Debug\AuthSvrT.ConfigTests.exe` or its Release counterpart from an isolated scratch directory.
- Event/System bit parsing.
- Subnet address/mask matching.
- Packet read/write/scan formats and bounds.
- Packed header sizes and field offsets.
- ODBC SQL formatting and binding metadata.
- Command tokenization and response framing.
- Login state transitions independent of sockets.
- Ref-count, buffer-pool and queue invariants.

Unit tests prove local behavior only; they do not by themselves establish original parity.

## Game-listener SQL fixture

The existing game-listener capture mode accepts an optional `AUTHSVRT_GAME_COPY_CAPTURE_DSN` in addition to `AUTHSVRT_GAME_COPY_CAPTURE_PORT`. Run it from a scratch directory with a matching `AuthConfig.txt`, a loopback port and a disposable 32-bit DSN. With the DSN set, the fixture opens ODBC and starts the real login cache and game listener. This mode leaves the running AuthSvrT service independent.

The MainSvrT integration runner (`../main/tests/unit/Invoke-DataSessionTests.ps1`) seeds two disposable accounts, then verifies login and logout through this listener and rebuilt DBSvrT.
