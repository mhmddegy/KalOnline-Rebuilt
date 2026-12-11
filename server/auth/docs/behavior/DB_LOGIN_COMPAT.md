# Database Login And Registry Compatibility

Source anchors:

- `CDB::Open` at `0x4096A0`
- DB-login `DialogProc` at `0x4095D0`
- `DesKeyInit` at `0x40AE30`
- `DesWriteBlockEx` at `0x40B450`
- `DesReadBlockEx` at `0x40B4F0`
- registry-string xrefs saved in `docs/reverse/registry-db-login-xrefs.json`

Implementation status: statically reconstructed. Credential encryption has a deterministic vector test, and the rebuilt dialog runs in both Win32 configurations. Registry, dialog and live ODBC comparisons with the matching original remain pending.

## Startup Connection Probe

- Enables ODBC connection pooling with `SQL_CP_ONE_PER_HENV` before allocating the environment.
- Sets ODBC version 3 and copies the configured DSN into an 80-byte global buffer.
- The original environment-result check treats only `SQL_SUCCESS_WITH_INFO` as the error branch; this counterintuitive condition is preserved.
- Temporary DBC allocation and connection tests reject only the exact `SQL_ERROR` return value.

### Allocation Results and Cleanup

The active IDA sequence sets pooling at `0x4096C0` before environment allocation at `0x4096CE`. The environment-result branch at `0x4096DB–0x4096ED` sends only `SQL_SUCCESS_WITH_INFO` to the HENV diagnostic. Other results continue to ODBC version setup at `0x40970A` and DBC allocation at `0x40972D`. The DBC branch at `0x409735–0x40973F` tests for exactly `SQL_ERROR`.

The Debug and Release `-VerifyLoginAllocation` cases verify the setup order and arguments, return values, log bytes and cleanup calls.

| Scripted result | Observed rebuild behavior |
| --- | --- |
| HENV allocation returns `SQL_SUCCESS_WITH_INFO` with a real HENV | Writes `Can't Get SQL HENV`, releases the HENV and returns false before version setup. |
| HENV allocation returns `SQL_ERROR` with a null HENV | Attempts version setup and DBC allocation with the null handle. The scripted DBC failure produces `Can't Allocate SQL Connection Handle` and a false return with no handle release. |
| DBC allocation returns `SQL_ERROR` with a real HENV and no DBC | Writes `Can't Allocate SQL Connection Handle`, releases the HENV and returns false before registry lookup. |
| DBC allocation returns `SQL_SUCCESS_WITH_INFO` with a real DBC | Reaches the saved-login fixture, returns true, releases the DBC, and retains the HENV until `CDB::Close`. |

The fixture scripts the unusual result codes. It uses local ODBC handles for valid allocations and intercepts calls using the scripted null HENV. Driver-specific error behavior and matching original-runtime comparison remain open.

## Registry Read

- Uses `HKEY_LOCAL_MACHINE\Software\Inixsoft\KALServer\DBLogin` only.
- Opens with `KEY_READ` (`0x20019`). There is no HKCU fallback.
- Reads `Id` and `Password` into separate 80-byte globals and ignores individual query return values and reported registry types.
- Password decoding calls `DesKeyInit("rkakrnl")`, uses `strlen` on the binary buffer, then writes a terminator at the length returned by `DesReadBlockEx`.
- A successful connection frees the temporary DBC while retaining the environment and global credentials.

### Startup With a Saved Login

The active IDA `CDB::Open` opens the key at `0x409761`, reads `Id` at `0x40978E` and `Password` at `0x4097B3`, and closes the key at `0x4097BD`. It resets the requested length to 80 bytes for each read. The password decode precedes `SQLConnect` at `0x40980B`. A successful attempt frees the temporary DBC at `0x40981E` and returns before the dialog path.

The Debug and Release `-VerifyLoginRegistryLoad` fixture supplies dummy registry values through fixture-only API calls. It verifies the two reads and their requested sizes, key closure, and one connection attempt using the decoded dummy value and three `SQL_NTS` arguments. It checks that success skips the dialog and writes no registry values. The real DBC is released before return, and the real HENV remains owned by `CDB` until `Close`. Live registry and matching original-runtime comparisons remain open.

### Fallback From a Saved Login

The exact `SQL_ERROR` result at `0x409816` branches from the saved-login probe to the dialog at `0x40982D`. The dialog fills both controls from the globals. On Login it replaces the globals before the second connection at `0x409870` on the same DBC.

The Debug and Release `-VerifyLoginRegistryFallback` fixture scripts a failed saved-login connection followed by a successful dialog connection. It checks that the dialog displays the loaded dummy values and that both connection attempts use the same DBC with the expected arguments. The mock registry receives only the replacement ID and encrypted replacement bytes, followed by key close. The test checks the replacement cipher against a separately generated vector and confirms that the HENV remains open until `CDB::Close`. This mode uses real local handles and fixture-only registry and connection results.

## Dialog And Registry Write

- Dialog resource is ID 129; controls 1000 and 1001 hold ID and password.
- `WM_INITDIALOG` populates both controls and returns false.
- IDOK passes `cchMax = 79` to both `GetDlgItemTextA` calls, retaining at most 78 characters plus the terminator. It returns dialog result 1. IDCANCEL returns 0 and leaves the credential buffers intact.
- Failed connection attempts reopen the same dialog until success or cancellation.
- After a successful dialog connection, the temporary DBC is freed before registry creation.
- Creates the HKLM key using `KEY_WRITE` (`0x20006`). Failure logs `can't create registry key` and follows the native cleanup path.
- `Id` is written as `REG_SZ`, including its terminator.
- Password is DES-CBC encoded with native padding and written as `REG_BINARY` without a terminator.

### Dialog Fixture

The active IDA procedure at `0x4095D0` populates both controls at `0x409601` and `0x409615`, then returns false at `0x40961B`. The OK reads use `0x4F` at `0x40963B` and `0x409651`. The `EndDialog` calls are at `0x40966D` for Login and `0x409680` for Cancel.

Both Win32 application builds contain the exact type 5, ID 129, language 2048 payload extracted from IDA, SHA-256 `69E77993834CFACF9B6591E613A566FCD494169B84AC269C2DB656134ED37451`. The [dialog fixture](../../tests/parity/verify-database-logs.ps1) loads that resource through the same modal function as `CDB::Open`. Debug and Release verify the first focus on DB ID, the password mask, Login as default, and the owner's disable and restore sequence. Login truncates both 100-character edits to 78 characters. The second dialog prefills those values and Cancel discards different edits. The fixture uses in-process dummy values and skips ODBC and registry access.

### Failed Login and Cancel

The active IDA `CDB::Open` calls the dialog at `0x409848`. A nonzero dialog result invokes `SQLConnect` at `0x409870` with `SQL_NTS` for all three strings. The exact `SQL_ERROR` branch at `0x40987B` returns to the same dialog. Cancel takes the failure path and frees the DBC at `0x409963`, then frees the HENV at `0x40997A` and clears it at `0x40997F`.

The Debug and Release `-VerifyLoginRetry` fixture calls the rebuilt `CDB::Open` directly. A fixture-only registry lookup validates the HKLM path and read access and returns missing key. The first dialog starts empty. Login submits dummy values to a fixture connection call that returns `SQL_ERROR` and records the real DBC. The second dialog shows those values, and Cancel causes `Open` to return false without another connection attempt or a registry create call. The fixture observes successful releases of that DBC and then the real HENV. The fixture allocates and frees ODBC handles locally. It connects to no server and opens no registry key.

### Registry Create Failure

After a successful dialog connection, the active IDA code calls `SQLFreeHandle` on the DBC at `0x409883`, then calls `RegCreateKeyExA` with `KEY_WRITE` at `0x4098AC`. Registry failure emits `can't create registry key` through `LOG_ERR` at `0x4098BB`. Shared cleanup reaches `0x409963` with the same nonzero DBC value and calls `SQLFreeHandle` again, then releases the HENV at `0x40997A`, clears it and returns false.

The Debug and Release `-VerifyLoginRegistryDenied` fixture calls the rebuilt `CDB::Open` with a scripted connection success and registry `ERROR_ACCESS_DENIED`. It checks the registry arguments, the exact timestamped error row, and the sequence of DBC release, registry create attempt, repeated DBC release attempt, and HENV release. The fixture returns `SQL_INVALID_HANDLE` for the repeated call and forwards only the first DBC release and the HENV release to ODBC. Actual driver behavior on that path and the original-runtime comparison remain open.

### Successful Registry Save

In the active IDA image the dialog connection's DBC is released at `0x409883`. Registry creation at `0x4098AC` is followed by the ID write at `0x409925`, the password write at `0x409940`, and key close at `0x40994A`. The ID write passes `strlen + 1` with `REG_SZ`. The password write uses the DES helper's returned byte count with `REG_BINARY`. The success return at `0x409950` skips environment cleanup.

The Debug and Release `-VerifyLoginRegistrySave` fixture accepts dummy input in the real dialog, scripts connection and registry success, and verifies the order, types, lengths and bytes of both writes. The password matches the eight-byte fixture cipher vector below. The real DBC is released before registry creation, and the real HENV allocated by `Open` is released only when the fixture calls `CDB::Close`. The mode makes no database connection or registry changes. Live registry persistence and matching original-runtime comparison remain open.

### Rejected Registry Value Writes

The active IDA instruction sequence from `0x409925` through `0x409950` calls both registry writes and closes the key before returning success. Neither write result changes that sequence.

The Debug and Release `-VerifyLoginRegistrySave` runner also executes independent cases that return `ERROR_ACCESS_DENIED` for the ID write and the password write. Each case verifies both write calls in order, key closure, a successful `CDB::Open` return, no log row, and release of the same HENV through `CDB::Close`. The fixture scripts the API results and makes no registry changes.

## Credential Cipher

- The key is formed by XOR-folding at most 40 password bytes into eight key bytes.
- Credential key text is `rkakrnl`, producing bytes `72 6B 61 6B 72 6E 6C 00`.
- Encryption uses zero-IV CBC and padding byte `8 - (length & 7)`.
- The deterministic plaintext `secret` encrypts to `49 C6 D8 C2 78 52 33 11`.
- Native decode does not validate block alignment or padding; its raw return behavior is preserved.

## Remaining Golden Work

- Compare HKLM access-denied behavior under a non-elevated account using an isolated registry. The rebuilt fixture verifies the access-denied branch with a scripted API result.
- Compare missing key, malformed binary password, failed ODBC login, retry, Cancel and successful-save paths against the matching original runtime. The rebuilt fixtures cover the missing-key retry and save paths with scripted results.
- Compare database error rows emitted through `CLog` with the matching original.
