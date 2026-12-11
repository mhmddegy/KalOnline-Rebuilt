# Event sponsor registration

Main Original `MainServer - 3.exe` has SHA-256 `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4` and image base `0x400000`. Read-only IDA instructions and independent PE section mappings agree for the ranges below.

Entered C2S68 at `0x4545F4` scans a mode byte. Mode3 at `0x464B6C` is quiet unless Event bit3 is active and signed level is at least 5. Signed UID below 439941 produces S2C68 `bbb {43,7,0}` at `0x464BA4`. The route then reads a lowercase `s` with a 17-byte scanner window at `0x464BC4` and validates the token through `0x497B80`. A missing, malformed, or invalid name produces `{43,6,0}`. The validator traverses alphanumeric ASCII and `_<>` plus the Original's lead-byte pairs. It is shared with the existing friend lookup.

`0x450890` looks up the registered loaded character by exact name and retains it during the call. The requesting character's own object produces `{43,8,0}`. For another loaded character, `0x464C55` sends Auth opcode11 `bddd {3,requesterRuntimeId,requesterUID,sponsorUID}`. An absent name sends Data opcode38 `dbs {requesterRuntimeId,3,name}` at `0x464C87`. No gameplay fee, timer, or local persistence is present in this Main route.

D2M8 at `0x40D090` and A2M7 at `0x401933` both scan requester runtime ID and event code, resolve the retained registered owner and call `0x465120`. For event3, that owner scans two bytes, stage and result. Stage zero reads a further UID. A result other than 9 returns the raw result in `{43,result,0}`. Result9 compares the looked-up UID with the requester's current UID. A match returns `{43,8,0}`; a different UID is forwarded to Auth11 in the same layout as a loaded sponsor. The `PUSH [lookup UID]` at `0x4651B6` supplies the last argument missing in cached pseudocode. A nonzero stage returns the supplied result byte directly without a UID. The rebuilt AuthSvrT uses stage1 and result4, 5 or 9 for previously registered, invalid sponsor and success. The rebuilt DataSvrT uses stage0 and result6 or 9 with the UID DWORD. The supported transport accepts those two directional shapes and retires outstanding actor correlations with the ordinary registry.

Sibling Data38 now binds the name parameter; Main retains its bounded original name validation and additionally excludes quote bytes from the Data fallback. Quote handling and the untouched event5 peer consumer remain unresolved. The guarded Main fixture uses synthetic Auth/Data peers, normal client entry, eligible and ineligible actors, a registered sponsor, offline lookup miss/self/success and Auth results. Actual service comparisons remain pending.

| Address | Bytes | SHA-256 |
| --- | ---: | --- |
| `0x4545F4` | 85 | `AEF08624F8A8B874D4E6D3A9374139BBC5B46E4C53CFC7EC92D21BFA890BF5C8` |
| `0x464B6C` | 296 | `BFC0028C1FD5C0CE52B6E391A9704A6C1DEA56809CB808A2383D1C7B71402E0A` |
| `0x497B80` | 151 | `ECECD56B57F92F12B264D6386668CCDFFB4A38903B4B77B6F228112AC31FAAC1` |
| `0x450890` | 121 | `893A01B58AFA9981063FD3A9C1D6AFBF0535A4E0594FF0D793503DF428BEC8B5` |
| `0x465120` | 298 | `75FF5D43849A08F2804A172BA35C4D4A9B05863C605D302E815FB7046C8441F7` |
| `0x401916` | 107 | `596176C63317027951564FA47DE3D27CFECF21A0B66DA50BE2A7F3BBBFFC5DF4` |
| `0x40D075` | 88 | `F9835595161ADC4FEFEF65E68326AD368A98ADB1A101B458E1B61F4F79921C97` |


Four bounded Original/Debug/Release process profiles pass; [proof](../reverse/sponsor-event-runtime/README.md). Quote fallback remains open.

Four rebuilt Main/Data pairings now pass the offline Data38 to Auth11 registration and duplicate flow on disposable SQL with exact accounting and foreign-row checks. [Evidence](../reverse/sponsor-event-composed-sql/README.md). Data38 binding is delivered in the sibling; the quote policy remains a deliberate scope difference. Original composed SQL and actual-client behavior remain open.
