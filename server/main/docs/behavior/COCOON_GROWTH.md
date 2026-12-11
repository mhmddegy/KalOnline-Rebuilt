# Cocoon growth

The active Clean Repack Main IDB and runtime original agree over the ranges below. Original SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`.

- The worn egg update at `0x42F030` checks owner PID, Info1 and signed grade below100. Rejected visits reset its counter. The player retains the equipped egg under the inventory lock at `0x452310`; the ordinary recovery callback at `0x452BF4` passes mode1. This increments the per-egg DWORD counter and, on 180 visits, subtracts180 and adds10 to the DWORD experience. Manual removal resets the visit counter.
- Ordinary monster death `0x442360` settles EXP ownership, drop and the S2C61 death before the outer damage owner invokes `0x43EC20`. Its solo branch resolves the selected experience owner, checks the unchanged relative-level gate `0x44FD40 >=3`, then calls the worn egg callback with mode0. This adds one experience for actor level≤20, otherwise `(level−11)/10+1`. It does not increment the passive counter. The original party branch at `0x44F000` applies separate active/member/distance rules and is outside this slice.
- Both sources use unsigned DWORD addition and the 100-entry threshold table at `0x4D5CA8`. At or above threshold, grade can rise only if player level exceeds the old grade. Otherwise the gain is rolled back and the update is quiet. Successful grade change subtracts that threshold, advances one grade and applies each crossed ordinary attribute divisor in index order. It then emits Data20 `dddbb` {IID, PID, remaining experience, grade, 1}. At other non-quiet progress updates there is no immediate Data20. Both kinds use private S2C92 with the complete cocoon client row through `0x427430` and the egg serializer. Ordinary removal/retirement continue using Data20 flag0.

## Acceptance

Original, Debug and Release match 83 records across two guarded solo-monster profiles. The grade31 progress-only case publishes EXP1237 by S2C92 and saves it at retirement. The grade-change case crosses from grade31 to32 with remainder0, the two ordered attribute updates, immediate Data20 mode1 and the complete S2C92. Both builds were warning-free and both native suites passed 46 groups, including the passive visit count and grade boundaries. Natural multi-minute recovery, other species and composed SQL remain open.
[Solo runtime proof](../reverse/cocoon-growth-runtime/README.md), [party cocoon growth](COCOON_PARTY_GROWTH.md).

## Matching PE ranges

Virtual address, compared length and identical range SHA-256:

```text
0x42f030 461 1282bb65e302392b770d134065a591fce2b3368915cd34db03642e0252dab84a
0x452310 75 3435de75dc87c3a6d9a72f4bbbef379179924b41f7537411d554194ad445f5ef
0x452be2 41 043eaee5999a8076a18cc98d0bca582b558418b39ec32491010ecbf820607ce2
0x42f2c0 60 2c7dd99e730bb497db086b252b7d4d64a21059e23d190667b0eb3d7670cb024d
0x42e640 128 030260e62233ed8eb7fe339685bb8e87b9da10ca43fbb91590ff84a8481c0499
0x42ebd0 90 5884e970e169b90c950102cf556118966a507e3a36b1fb8b44b7a20e9c9504dc
0x427430 111 4b9ebff88e4bcde04316db0771e8da7c207d1ad95415aa80a778b64bc20ee23a
0x43ec20 158 a9f1dea0fac46a0f96ff59d759025a0acd281c7aecc385c3c7a04da85f6cf165
0x43ecc0 1229 580eec7977731fffa165d45627967556839e52ae453ef4114efc5259e3e7ce52
0x442360 172 3339f4008605acc6991e0e68b1bd8c969877c3936c6a93b76bcaf08c6f26e544
0x44f000 264 d3a4bbfe1d604bf5d4171c18d24a67e9a22819b11eda7454c2b7d65f642bfd89
0x44fd40 139 56c9a3defaaa702faac6f15e591ace259dbbd0d3bfc13fb9909969b7499b765d
0x4ba71c 4 9de13527cdd420b37e4b2cff7d014bac644764c209e337fc44c283721469ff9a
0x4d5ca8 400 4490c350caec8a0a52199e2b649aa6ed864757d2ff83927e13c56424a4debde1
0x4d6090 44 8d9c1d2e3cd5c978793a36ed3283f4ba4bdd77ab0ff2ddff153a876d7d11763d
```
