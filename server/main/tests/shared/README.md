# Network test process policy

Windows application firewall rules identify executable paths. A new copied EXE path can trigger another firewall notification even when the working directory and packets are unchanged. Server/network execution was stopped on December1,2026 after the user reported repeated notifications. No firewall rule, profile or notification setting was changed.

`TestProcessPolicy.ps1` reads effective Windows policy and manages at most four exclusive image slots shared by repository worktrees. `Compare-Bootstrap.ps1`, `Invoke-DataSessionTests.ps1` and `Invoke-ConfigTests.ps1` lease existing private test copies instead of generating new launch paths. Separate roles provide original/Debug/Release and Main/Auth/Data isolation. Working directories and evidence directories can still be unique.

The machine-local pool is `<git-common-root>/obj/network-test-image-pool.json`, excluded from Git. Its format is:

```json
{"schema":1,"slots":[{"id":0,"roles":{"MainOriginal":"C:\\existing-private-test-copy\\MainServer - 3.exe","MainDebug":"C:\\another-existing-private-test-copy\\MainSvrT.exe","MainRelease":"C:\\third-existing-private-test-copy\\MainSvrT.exe","MainConfigDebug":"C:\\existing-config-debug-copy\\MainSvrT.ConfigTests.exe","MainConfigRelease":"C:\\existing-config-release-copy\\MainSvrT.ConfigTests.exe","DataPeer":"C:\\existing-data-copy\\DBSvrT.exe","AuthPeer":"C:\\existing-auth-copy\\AuthSvrT.ConfigTests.exe"}}]}
```

These illustrative paths must be replaced with existing disposable test-copy paths under the accepted private temp/repository `obj` roots. Canonical binaries and reference files are never slots. Roles name the current supplied source configuration; old slot basenames do not establish build identity. Every path must be distinct across all roles and slots. A missing pool or missing effective policy coverage fails before execution. There is no fallback that adds rules or launches a new path.

Before replacement and again immediately before launch, the helper requires explicit unrestricted inbound TCP and UDP Allow coverage for every active network profile, compatible effective profile policy, no matching active-profile program Block rule, and complete application/port/address/service/interface/security selectors. Policy lookup failures stop execution. This read-only check cannot prove future policy stability or establish runtime notification behavior.

An exclusive file lease prevents two cooperating worktrees from overwriting the same slot. Only the canonical shared pool is accepted, and its file remains read-leased during use. Cross-slot shared executable directories, package destination collisions and hard-linked/reparse targets are refused. Input EXE/companions are snapshotted and SHA-256 checked in the new trace's `image-inputs`; `input-images.json` identifies source, launch path and immutable snapshot. Prior private-copy bytes and metadata are backed up with exclusive creation, restored and hash-checked on release. A flushed complete recovery journal is atomically installed before the first replacement; updates preserve the previous journal. Consumers replaying a historical trace must use its immutable snapshot, since launch paths are reusable. A live process prevents replacement/restoration; an interrupted active journal requires explicit recovery before reuse. Preserve its backup files.

Other observers guard their process creation with the same preflight. Older observers that still construct fresh image paths stop at that guard until converted to leases. Direct EXE invocation bypasses the PowerShell policy: use the guarded wrappers. The controlled startup and subsequent focused guarded repair/native/SQL checks now pass; source-only tooling proof2665ba4 keeps its historical scope. Before/after window-title sampling found no matching alerts; this is not continuous desktop recording. Unconverted observers remain held. See `RESOURCES/TASK.md` and `docs/reverse/guarded-startup-runtime.json`.

Offline verification, with no servers, listeners or firewall writes:

```powershell
./tests/unit/Invoke-TestProcessPolicyTests.ps1
```
