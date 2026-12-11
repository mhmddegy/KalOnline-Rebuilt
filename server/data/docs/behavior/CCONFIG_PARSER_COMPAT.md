# CConfig Parser Compatibility

Source evidence:

- `CConfig::GetToken` at `0x401180`
- `CConfig::Find` at `0x4015f0`
- `CConfig::GetValue` at `0x401690`
- `CConfig::GetList` at `0x4017b0`
- `CConfig::Open` at `0x401920`
- `CConfig::Get`, `GetInt`, `GetBool`, and `GetTimeStamp` at `0x401ce0`, `0x401d90`, `0x401e70`, and `0x401f10`

## Recovered Parser Rules

- Files are opened in binary mode (`"rb"`).
- The first parsed line number is `1`.
- Whitespace skipped between tokens: space, tab, and carriage return.
- Newline increments the line counter and is returned as a token.
- Comments start with semicolon (`;`) and consume through newline.
- `#` is not a comment character in the original token helper.
- Bare symbols start with alphanumeric or `-`, and continue with alphanumeric characters only.
- Double-quoted and single-quoted strings are supported.
- Doubled quote characters inside matching quoted strings emit one literal quote.
- Token punctuation: `=`, `,`, `:`, `(`, and `)`.
- Top-level format is `key = value`.
- Value can be a bare symbol, quoted string, or parenthesized nested list.
- Duplicate keys are rejected; the first value remains active.
- `Find`/`Get` key lookup is case-insensitive.
- `GetBool` returns true only for `1`, `yes`, or `true`, case-insensitively; empty/missing values return the caller default.
- `GetTimeStamp` reads the PE header `TimeDateStamp` from the running module.

## Logging Evidence

Original `CConfig::Open` emits:

- `'%s' File open failed at CConfig::Open`
- `Duplicate key %s(%d) at CConfig::Open`
- `Invalid format %s(%d) at CConfig::Open`

The rebuild routes these messages to debug output and stderr until the original `LOG_ERR` file routing is recovered.

## Remaining Verification

- [ ] Golden-trace exact `LOG_ERR` file routing and formatting for parser errors.
- [x] Confirm exact list separator handling for comma/colon tokens with malformed `SubNet` data: `GetList` does not skip them as separators; they become invalid list tokens.
- [x] Rebuild `SubNet` as the original `vector<IPAddrMask>` sink instead of retaining only normalized list text.
