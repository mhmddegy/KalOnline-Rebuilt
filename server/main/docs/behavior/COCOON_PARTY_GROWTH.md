# Party cocoon growth

The matching executable and active IDB agree over all ranges below. The original SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`.

- After monster death, `0x43EC20` takes the party branch when the EXP settlement selected a party owner and retains that registry entry. `0x44F000` compares the monster level against the party's current cached maximum level at `+0x18` via `0x44FD40`. A category below3 returns without growth.
- The party lock protects the stored slot vector at `+0x20`. It walks current membership in roster order, selects active characters via `0x40B280`, then applies `0x448870 <=640` around the monster's point. The range is the maximum of absolute X and Y deltas, including exactly640. This callback does not compare map or require an individual EXP share. Selection snapshots the actual eligible member references.
- `0x44F0BD` pushes each selected member onto a retained list through `0x4023F0`. After releasing the party lock the loop pops that list, applying growth in reverse roster order. The callback at `0x44F0FA` passes mode0 into each member's existing worn-egg update. An eligible nonattacker grows the same way as the attacker, subject to their own equipped egg, experience and level.
- The grade, projection and Data20 mode1 rules are the same as for solo growth. An experience-only update sends private S2C92 and keeps Data20 for normal save. A successful grade change sends each owner's modified properties and full S2C92. The shared Data stream exposes the order of the individual mode1 writes.
[Cocoon growth](COCOON_GROWTH.md), [party EXP ownership](PARTY_EXPERIENCE.md).

## Acceptance

The guarded comparison matches 134 records across Original, Debug and Release for distance640 and641. At640 both members grow to grade2 with remainder0, with immediate Data20 mode1 in reverse roster order. At641 only the attacker grows and the second member retires with its original grade1 EXP7679. Both builds were clean and both native suites passed 46 groups. Other eligibility and party ownership cases, failure paths and composed SQL remain open.
[Runtime proof](../reverse/cocoon-party-growth-runtime/README.md).

## Matching PE ranges

Virtual address, compared length and identical range SHA-256:

```text
0x43ec20 158 a9f1dea0fac46a0f96ff59d759025a0acd281c7aecc385c3c7a04da85f6cf165
0x44f000 264 d3a4bbfe1d604bf5d4171c18d24a67e9a22819b11eda7454c2b7d65f642bfd89
0x44fd40 139 56c9a3defaaa702faac6f15e591ace259dbbd0d3bfc13fb9909969b7499b765d
0x448870 81 ce086bbd23ed4d6f712368b5fee5e4ea92803907990d08af28087f8b66c97e01
0x430c20 31 e691e9b8fbd5d64cb4b266e3e0ffe2c5702abc8fec102178a18f14d0cd19d292
0x445b40 31 78787b1c4fe04ae0b1fa636b1522727069a49e43a74c6e810b291c54034b531d
0x420030 42 862a73de093da13c75349c3150a8fb276ebc0a0c379feeeb1b484794d714f6f9
0x420760 26 877f3533531d33599a6723e36f623ac5a4834178fd1d6542c030010a5d6420a8
0x4023f0 51 1a155ed4153f6b2dd7750295152c263930505bab83f5cb34952ee4f12a38a787
0x40b280 99 2b45a178ba71ccee90bda53e99c0efbd8ad9a6e7bb80fdfb4683aa64b0e009f2
0x4ba71c 4 9de13527cdd420b37e4b2cff7d014bac644764c209e337fc44c283721469ff9a
0x44d9d0 325 0d35994ec13ffae8005efd66177f70c7efba63fd9a0a338f7ed80518aef261e7
```
