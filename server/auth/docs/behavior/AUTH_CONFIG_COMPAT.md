# AuthConfig Compatibility

Source anchors:

- `CAuthConfig::Open` at `0x401000`
- `CAuthConfig::Close` at `0x4016E0`
- `CConfig` family at `0x408440`–`0x4093A7`
- Adapter CRC helper `updcrc` at `0x41EEF0`

Implementation status: statically reconstructed and unit-tested. The first packed-reference differential exposed an adapter enumeration difference. Full configuration comparison remains open.

## Confirmed Settings

| Key | Confirmed behavior |
| --- | --- |
| `NumberOfThreads` | Default is twice the processor count |
| `ODBC` | Default is `KAL` |
| `MailServer`, `MailFrom`, `MailTo` | [Exception-mail setup](IO_EXCEPTION_COMPAT.md#exception-mail) disables SMTP when the host is empty. The report archive attempt still runs when a leftover report can be opened. |
| `Port` | Default `50001` |
| `CmdPort` | Default `50002` |
| `Title` | If non-empty, window title becomes `%s on port %d` |
| `Event` | Comma/space-separated integers set bits |
| `System` | Comma/space-separated integers set bits |
| `SubNet` | List of address/mask pairs for main listener access |
| `CmdSubNet` | List of address/mask pairs for command access |
| `NMAuthSvr`, `NMAuthPort`, `NMGameCode`, `NMServerCode` | Netmarble peer configuration |
| `BillingServer`, `BillingPort` | Billing peer configuration |
| `BillingCCode` | Default `inix` |
| `BillingGameNo` | Default `1` |
| `Key` | Checked against the local adapter-derived CRC as described below |

## Parser Behavior

- Opens files with `fopen(path, "rb")` and starts line numbering at 1.
- Skips space, tab and carriage return. Newline is a token and increments the line number.
- Semicolon starts a comment through newline; `#` does not.
- Bare symbols start with an alphanumeric character or `-`, then accept alphanumeric characters only.
- Single and double quoted strings are supported. Doubling the active quote emits one literal quote.
- A closing quote followed by EOF completes the value. EOF before a closing quote ends tokenization, so the assignment is reported as invalid. A newline inside a quote increments the line counter and returns a newline token, allowing scanning to resume on the next line. This is visible in both native quote branches. See the [tokenizer instructions](../reverse/function-4085c0-disasm.json).
- The rebuild stores token bytes in a dynamically sized string. Debug Win32 verifies both quote styles, doubled quotes, accepted and rejected EOF endings, newline recovery, and long bare and quoted values through the caption. Both Win32 application builds verify startup log order for a malformed quote followed by a valid line.
- Recognized punctuation tokens are `=`, `,`, `:`, `(` and `)`.
- Top-level assignments are case-insensitive on lookup. The first duplicate value remains active.
- Parenthesized lists may nest; comma and colon are not list separators and make a list invalid.
- A successfully parsed assignment ignores remaining tokens on that physical line.
- At `0x4090BE`, an invalid top-level token produces a diagnostic and scanning resumes on the same line. Invalid assignments and duplicate keys log at `0x40908B` and `0x40904F`, then consume through newline or EOF. The diagnostic uses the scanner's current line counter, so a missing value followed by newline reports the next line.
- EOF inside a parenthesized value propagates a parse error through `GetValue` and `GetList`. `CConfig::Open` logs the invalid assignment, retains earlier values and returns success after closing the file. The rebuild distinguishes EOF from a successful value and reads a flat list iteratively. See the [open](../reverse/function-408d60-disasm.json) and [list parser](../reverse/function-408bf0-disasm.json) instructions.
- String and integer getters use the caller's default for missing keys. A present list, including an empty list, yields empty text or integer zero. String-to-integer conversion uses `strtol` with base zero and therefore accepts decimal, hexadecimal and octal forms.
- `GetBool` recognizes only `1`, `yes` and `true`, case-insensitively. Its defaulted form uses the caller's default for empty text, including the text obtained from a missing key or list. A nonempty unrecognized value yields false.
- Debug Win32 checks all scalar getter cases and preserves the typed list getter. The Release startup fixture verifies that a hexadecimal port renders as the expected decimal caption. See the [Lisp conversion slots](../reverse/config-scalar-conversion.json) and [boolean getter](../reverse/function-4092b0.json).
- `Close` closes the file if necessary and clears every parsed entry.
- `GetTimeStamp` returns the running module PE timestamp, or zero for an invalid module/header.

## Auth-Specific Behavior

- `0x40118A` formats a nonempty title as `%s on port %d`, and `0x4011A0` calls `SetWindowTextA`. Missing or empty titles leave the current caption in place. The rebuild uses dynamically sized storage and preserves the complete caption for longer parsed titles. Debug Win32 verifies empty and absent titles, the default port, a signed port, a literal percent sign, and a long caption through the real config loader. Original runtime comparison remains open. See the [IDA instructions](../reverse/function-401000-disasm.json).
- Event and System fields use only space and comma as separators. At `0x4011F7` and `0x401287`, the native scanner calls `atoi` for each field. It accepts a signed decimal prefix and accumulates digits with 32-bit wraparound. The shift uses the low five bits, and each result is ORed into the existing flags. Tabs are handled as CRT whitespace during conversion, while only space and comma advance to the next field. Empty or list-valued settings add no flags. See the [loader](../reverse/function-401000-disasm.json) and [CRT decimal conversion](../reverse/config-bit-list-atoi.json).
- Debug Win32 verifies decimal prefixes, wrapping, separators and retention across config loads. The Release startup recovery fixture verifies the System bit 3 menu effect using a wrapped index.
- Each SubNet/CmdSubNet row consumes only its first two immediate elements. A missing field or nested list converts to empty text before `inet_addr`. The loader stores `inet_addr(address) & inet_addr(mask)` and the mask, including the Winsock result for an empty or invalid field. A scalar row produces two empty fields. A scalar setting produces one such row, while an empty list appends none. Repeated loads append to the existing vectors. See the [list-pop evidence](../reverse/config-subnet-row-conversion.json) and [loader instructions](../reverse/function-401000-disasm.json).
- Debug Win32 verifies both subnet keys through the real config loader, including extra fields, nested fields, scalar and empty rows, missing masks, and reload behavior.
- System bit `0x08` calls `EnableMenuItem(menu, 0x8004, 1)`, which greys the Clear Login item.
- The IDA build uses a four-entry `IP_ADAPTER_INFO` buffer (`0xA00` bytes) and rejects configuration on any `GetAdaptersInfo` error. The rebuild starts with the same buffer and retries with the size returned by Windows on `ERROR_BUFFER_OVERFLOW`. Startup still rejects a failed adapter query.
- The caption update at `0x4011A0` and menu update at `0x4015A0` precede adapter discovery at `0x4015BE`. The [startup fixture](../../tests/parity/verify-startup-logging.ps1) probes for overflow, checks that startup reaches Database Login using a disposable DSN, cancels the dialog, and verifies the exact startup logs, caption, greyed Clear Login item and window close.
- For each adapter, CRC state is reset, updated with the 21-byte seed `sjpark@inixsoft.co.kr`, then with the adapter address bytes.
- The native comparison is intentionally counterintuitive: configuration succeeds on the first adapter CRC that differs from `Key`; it fails only if every enumerated adapter CRC equals `Key`.
- `CAuthConfig::Close` is empty.

## Event and System Consumers

The direct reads of both flag words and the instructions that test their masks are recorded in the [IDA cross-reference export](../reverse/config-flag-consumers.json).

| Field and mask | Native operation | Rebuilt location |
| --- | --- | --- |
| Event `0x02` | Updates PC-room accounting during ordinary logout at `0x4184C3`. | `CSocket::ProcessLogout` |
| System `0x04` | Selects extended local login, logout and relogin at `0x416BC2`, `0x416C49` and `0x416D55`. The Netmarble login test at `0x416B91` takes precedence over extended local login. | `CSocket::ProcessLogin`, `ProcessLogout` and `ProcessRelogin` |
| System `0x08` | Greys Clear Login at `0x401581` and skips the local login cache start and stop at `0x415E33` and `0x415E66`. | `CAuthConfig::Open` and `CLogin::Start`/`Stop` |
| System `0x08` | Selects Netmarble login and the NMLogin account table for account listing, block and free at `0x416B91`, `0x416889`, `0x41906C` and `0x41923C`. | `CSocket::ProcessLogin`, `GetAllAccount` and `SetAccountBlocked` |
| System `0x08` | Gates Netmarble socket start and stop at `0x412B2E` and `0x412BF3`. | `CNMSocket::Start`/`Stop` |
| System `0x80` | Routes successful Netmarble replies to Billing at `0x41302E`. | `CNMSocket::ProcessPeerFrame` |
| System `0x88` | Requires both bits for Billing socket start and stop at `0x403C2E` and `0x403D03`, the pending-login timer start at `0x403AA3`, and the Billing notification during ordinary logout at `0x4183FA`. | `CBillingSocket::Start`/`Stop`, `CBillingLogin::Start` and the ordinary logout path in `Server.cpp` |
| System `0x88` | Requires both bits for `CBillingLogin::Stop` at `0x403AD6`. Its only direct caller is the pending-login object destructor at `0x4039BC`. | Locked map clear in the static Billing timer destructor. See [process-exit cleanup](../reverse/BILLING_EXPIRY_EVIDENCE.md#process-exit-cleanup). |

The rebuilt loopback fixture changes the mask between explicit start and stop calls and checks connection acceptance and peer closure under `0x80`, `0x08` and `0x88`. See [intentional Stop](PEER_DIAGNOSTICS_COMPAT.md#intentional-stop).

## Remaining Parity Work

- Native runtime comparison for peer start and stop gates and Billing pending-login destructor cleanup.
- Native runtime comparison for missing, empty, malformed and valid files.
- During the packed-reference capture, Win32 `GetAdaptersInfo` returned `ERROR_BUFFER_OVERFLOW` (111) and required 7,680 bytes. The original rebuild rejected startup after supplying 2,560 bytes. The packed PE supplies 2,560 bytes and its caller discards the configuration result. The current rebuild retries enumeration and applies the recovered key rule. A full-application golden for the active IDA behavior needs its matching runtime executable. See [workspace PE startup evidence](../reverse/PACKED_STARTUP_EVIDENCE.md).
- The rebuilt Debug and Release [startup fixture](../../tests/parity/verify-startup-logging.ps1) verifies exact CRLF and record order for missing files, duplicate keys, malformed assignments, and EOF inside a nested list. It confirms the first title remains active and valid settings after errors appear in the caption and Clear Login item. Native runtime golden comparison remains open.
