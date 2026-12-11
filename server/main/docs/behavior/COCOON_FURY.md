# Cocoon Fury

The matching Clean Repack Main executable and current IDB agree over the ranges below. The input SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. See the [transformation prerequisites](../reverse/transformation-prerequisites/CONTRACT.md) for the client dispatcher, adjacent slot ownership and broader effect factory.

## Original contract

- Entered C2S84 reads one decoded slot BYTE at `0x4533D9`. Slot69 retains no additional request fields. The container at `0x47FC90` requires the equipped egg reference and General `0x200`, then compares the skill template's signed species at `+0x38` and signed minimum tier at `+0x0C` to the encoded form. The constructor at `0x48F640` installs `0x4BF708`; the player clone starts at rank zero.
- The supplied class -1 skill69 config specifies species0, tier3 and Rage4800. The common setter writes Rage at `0x47F123` and value1 at `0x47F008`. The registration owner at `0x47F1E0` copies those parsed fields to clone `+0x44` and `+0x38` at `0x47F32D` and `0x47F375`. `0x48AE00` requires active HP/General/magic state through `0x40B280`, occupied equipment bit0 through `0x427BE0`, and sufficient signed Rage. Failed admission is quiet.
- `0x48B0FD` calls `0x402610` with the three complete arguments type23, seconds15 and zero. The case at `0x402F38` supplies group2, milliseconds, ordinary magic mask `0x02000000` and no property modifier to `0x406420`. Attachment goes through player virtual `+0xB4` at `0x48B114`, then `0x48AF90` subtracts configured Rage through property35 and S2C69 `bd` reports the new DWORD. S2C63 sight output at `0x48B156` follows as `bddbb` {69, actor, actor, 0, 0}. The delay fields do not restrict this executor.
- The ordered effect container at `0x40B3D0` applies magic through `0x408DA0` and S2C71 `dI` with the complete ordinary magic state. A duplicate follows `0x408F60` to `0x402580` because group2 does not carry mask4. It leaves the first deadline intact and sends neither another state notice nor a second effect. The successful skill executor still pays and announces the duplicate. `0x406990` uses signed DWORD deadline minus current tick to expire; `0x408E70` removes the bit through the player's magic callback. C2S82 explicit form exit leaves the timer running. No Data25 persistence is emitted by effect23.
- Physical hit resolver `0x43DA0C` tests the magic bit and returns success before the ordinary hit roll. Existing block checks, damage arithmetic, fatal draw and attack intervals still apply.

## Acceptance

The guarded `-VerifyCocoonFury` comparison passed nine Original, Debug and Release runs. It covers an authored class -1 slot69 definition, equipped tier3 success and duplicate behavior, equipped tier2 and unarmed tier3 refusals, independent Rage drainage and the effect's first-cast expiry after explicit form exit. Both Win32 builds were warning-free, and each native suite passed 46 test groups. Native cases verify the skipped hit RNG draw and retained ranged protection. The subsequent Fatal Blow fixture also compares three ordinary monster hits under Fury across all three images. Other attacks, death/mixed-effect cases, further slots and species, unsupported gear and actual SQL remain open.
[Fury runtime proof](../reverse/cocoon-fury-runtime/README.md), [Fatal Blow comparison](../reverse/cocoon-fatal-blow-runtime/README.md).

## Matching PE ranges

Each line gives the virtual address, compared length and SHA-256 of the identical file-backed range.

```text
0x4533d9 84 6ae72bdc2ed563ac136e2d85f281fffe37db4a30fa90b9d7eba7ec0994ceb02f
0x47fc90 207 04f274c910758ab8645e045f570ffc71617db0b6155f72ce63084fcf51e4721a
0x48f640 31 e505b7b60212e912422a26ae454cf95421c0e72a5bdf34ac72da5395f9edb8f4
0x4bf708 60 ce52a39c260ad02f309a7c9a2d434c472676e5cda7e34d6715f6a03797dc04fd
0x48ae00 77 107660d337c7aa45708db90cd4189697b1db7601fba77d066f620db2c2c7acec
0x48b0e0 132 f01c8f935588238d6f7bef0cdc9731c8d373f59afd7ccf3b7939ac654f73cf48
0x48af90 39 49901bb8c71f58a50524d1a854caa978a2be76212c1928bd0debad7bc1f24944
0x402f38 109 1528f86737df8af3169ba7f82153bcf7dbc0e5bacae1a6dd80acd25c09404eb1
0x406420 101 20d8868c40cc3eaf6ea05815076e41c6d8918680856cf4f4d817389b4543d633
0x4b491c 28 ffc37e64535073709c83c61cc4cf70ba10b3628643bf81408318991c98ab9092
0x405ca0 77 9a8ba13376bb35ac9607ee829d090534b1c9c5ca12beb9086da5e2c575bc1d5f
0x408da0 110 ba38529a633be07d7ea0fdddb65d38bc6cfd38afd24e9561ffecd10cc9fb23c3
0x408e70 110 c0e5da727dac548312832d7a9671e60c84f1599c54ddd81d5388518737629470
0x408f60 341 a16f9025133465c669f46064ccd2c1e0319fe9be295f07f769a3e894bceebfdd
0x406990 34 e2e7217029d9649598321de3e4d0642b3d5ad4742d030aaa56074327301c1727
0x46b390 141 96398a019cd9c3931c2fa90d2d995382790394423f298ef687d8ff748c13cddc
0x43da00 338 50aebc5b54d14165804c9ab266749af93331b96e830208e33ee5c6886ca6e6c9
0x47eef0 606 c2dc12bfad284b41a9c386d25ca01c059c9e05ae663a9bbe996cddd9b9ceb070
0x40b3d0 140 c23c0ae9371337a56e8331b44f99deaf8102d06aaad97d61fda3bf48049e93f6
0x40b5f0 100 28ee707487df48435ef6ae8e8750a42144c1588132b95523590d959cf2a118e4
0x480d40 64 b01cf81cb760f23ba8f12896dcb376642dec051e2f9226b0e630341edc98b3ae
```
