# Unit Tests

Planned coverage:

- `CConfig` parser edge cases.
- Packet reader/writer layout and bounds handling.
- `CIOBuffer` allocation and resizing.
- SQL formatting behavior around `CDB::Execute*`.

The first implementation milestone keeps tests documented here until the app project is stable enough to add a dedicated test project.

There is currently no dedicated Data unit-test executable/solution target. Focused native verification runs the real Win32 Data application against disposable SQL Server catalogs and loopback peers (see `server/main/tests/unit/Invoke-DataSessionTests.ps1`). Do not describe those runs as a nonexistent unit suite.
