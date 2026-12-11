# Security Policy

## Reporting a Vulnerability

If you discover a security issue (such as remote crashes, authentication bypasses, SQL injection, buffer overflows, or packet-parsing vulnerabilities) in `AuthSvrT`, `DBSvrT`, `MainSvrT`, or `Game Engine`:

- **Please do not open a public GitHub issue** with exploit details or reproduction payloads.
- Instead, report it privately through GitHub Security Advisories:
  `https://github.com/mhmddegy/KalOnline-Rebuilt/security/advisories/new`

## Testing Safely

- Always test against **disposable local databases** and loopback (`127.0.0.1`) addresses.
- Never run experimental or fuzzing tests against live/production player databases.
- Never commit `AuthConfig.txt`, `DBConfig.txt`, `MainConfig.txt`, credentials, or database backups to any branch or pull request.
