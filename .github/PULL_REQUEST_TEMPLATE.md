## Summary
Describe what this PR changes and which component(s) it touches (`server/auth`, `server/data`, `server/main`, `client/engine`, `docs`).

## Related Issue / Roadmap Item
Closes #

## Verification Checklist
- [ ] `.\build.ps1 -Component All -Configuration Both -RunTests` passes with 0 errors (or specify component built)
- [ ] Updated `.vcxproj` and `.vcxproj.filters` together if files were added/removed
- [ ] Kept `.cpp` basenames unique within `MainSvrT`
- [ ] Preserved CP949/original bytes in `client/engine` (if touched)
- [ ] No binaries (`.exe`, `.dll`, `.pdb`), secrets, local configs, or proprietary `.pk`/DB assets staged
- [ ] Clearly noted what was tested (unit test / SQL fixture / live client) and any remaining gaps
