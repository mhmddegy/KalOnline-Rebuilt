# Knight Enrage and shared taunt targets

The active Clean Repack IDB and matching `MainServer - 3.exe` agree across the fifteen ranges below. Its SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The supplied class0/index8 skill definition uses MP24, maximum rank 3, minimum level 41, specialty 1 and Mock rank5 as its prerequisite. The supplied asset remains outside Git.

## Cast and output

Factory call `0x4AEBC7` constructs `0x48DF20` and registers class0/index8 at `0x4AEBE7`. The Enrage vtable `0x4BC7A0` shares the Mock eligibility and execution slots `0x4827E0` and `0x482830`, and preparation slot `+0x40` returns true through `0x406970`. Its power getter `0x48DF40` computes `800 + 200*rank`. Its mana getter `0x48DF60` computes `configured MP + 4*rank`. The original common arithmetic keeps the DWORD result. Mock's corresponding formulas are `50 + 150*rank` and `configured MP + rank`. [Mock](KNIGHT_MOCK.md)

The learned C2S16 request is `bbd {skillIndex,targetKind,runtimeId}`. Kind1 resolves a monster. The target and caster must be normal, on the same map, with caster General `0x200` clear, slot-zero weapon and enough current MP. The ordinary target permission virtual `0x46AE50` applies the recovered magic and terrain gates. The subsequent monster type predicate rejects any player or unsupported target. Failed casts are quiet. The complete generic execution does not read the configured delay, turn the caster, or damage the monster. It subtracts MP and sends private S2C69 `bw {8,currentMp}` before caster sight S2C63 `bddbb {8,casterId,targetId,0,rank}`.

## Monster effect ownership

Raw execution `0x4828C4–0x4828DE` passes the caster, full threat and base adjustment zero to target virtual `+0xD4`. Race0 AI1/2 vtable `0x4B7F88` and race1 AI1/2 vtable `0x4B91D8` resolve that slot to `0x43D210`. This updates the retained player's cumulative and total contribution and changes target when the new contribution is strictly larger. It consumes the existing Protect percent channel when active. The ordinary old target's attack deadline remains scheduled. [Protect](KNIGHT_PROTECT.md)

Race6 inactive vtable `0x4B82A0` has a true monster type predicate and the no-op `0x4488D0` at `+0xD4`. A normal inactive actor still receives the virtual call. The caster pays MP and emits the compact result without retaliation or a contribution entry. Both Mock and Enrage follow that route in the rebuild. Other special monster factories and war terrain remain separate.

## Verification scope

The guarded `Compare-Bootstrap.ps1 -VerifyKnightEnrage -CasePattern 'running-client-knight-enrage-*'` profiles match Original, Debug and Release across 142 records. Two learned knights verify preparation, quiet invalid targets, rank2 cost32, rank1 cost28, compact results, and owned retirement. Real race0/1 AI1 actors retain and transfer their retaliation target using the different rank threats. Inactive race6 pays and announces both casts with no retaliation. Both builds are clean and native suites pass 45 groups each, including the three rank formulas, Protect composition, and prior Mock arithmetic. Legal learning, reward settlement, positive retaliation, broader monster and war policies, and actual SQL remain open. [Runtime evidence](../reverse/knight-enrage-runtime/README.md)

## Matching PE ranges

| Virtual address | Length | Range SHA-256 |
| --- | ---: | --- |
| `0x4AEBC7` | 64 | `425d02d7ed75b690d59bfc1b6202630073192c702cb6daa053a6621aeb77c275` |
| `0x48DF20` | 31 | `7d967f18a7cdc7113db99426d0b43ab4c37a540d1273679949e730f69eb4691a` |
| `0x4BC7A0` | 80 | `7e8a75f278f5d0619fde614a805f17b037409754f82fc4d1413042738121d169` |
| `0x48DF40` | 26 | `91775171b9de3dbe0dbd6bd20ec9cd9f906157e52e9d08b0327f5aa85b642b2c` |
| `0x48DF60` | 30 | `762d02e58a04a9a2a23c1fbf748e3edeedadc6dd9047e95b9b67e62984c0a18e` |
| `0x482990` | 22 | `93e8b067b93ee9c4778526ad33a3032874825871b27978cececb77239c087558` |
| `0x4827E0` | 67 | `aced9fa120bfd61450fdd5dab5a12eca239c49f38c97952340eafc620cfe88fc` |
| `0x482830` | 295 | `876346dafc82e115ae9d7deb628765a6ce79f213e63581d212d09e0642e467d3` |
| `0x480E80` | 157 | `61daef1a9b283bca34f650d1bbc125b083253d82b7ee32ce0e6dba29dbf1e88c` |
| `0x46AE50` | 153 | `0f682f583ef750b8c52c9eaadac6c5cc432be26784f9ceab022ec31df4e0eb17` |
| `0x4B805C` | 4 | `47ba1978135d71577a7b8024745e1de88b50a5d049ce17b7b4d81ba2ccfcba97` |
| `0x4B92AC` | 4 | `47ba1978135d71577a7b8024745e1de88b50a5d049ce17b7b4d81ba2ccfcba97` |
| `0x4B8374` | 4 | `626ee7c6d5156e05304e45848b72133cc449bbffd69748f17d96e3a2a8b397e0` |
| `0x4488D0` | 16 | `8732beb1c7fa1ee6b7b3862ac5ef390d05aa06f8e8a78331f4aec527c9006816` |
| `0x43D210` | 497 | `86681609b98d8794f80fb9bb88a7892d8e98f85f3429adddfe1ea5027a890845` |
