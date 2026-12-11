# Cocoon species and appearance

The confirmed Original SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. The current read-only IDB and Original PE agree over the matching ranges below.

- Cocoon configuration stores a signed race field in the item definition at `+0x98`. The wear and growth callbacks index the complete nine-row table at `0x4D6090` by that race. Each nonzero ordinary attribute divisor contributes `grade / divisor + 1` in property order Strength, Health, Intelligence, Wisdom, Dexterity. The other columns supply movement, physical and magic percentages, two absolute defense values and the unused concrete percent-property29 call. Grade changes apply each crossed divisor using the same row.
- Loaded wear `0x42E87D` and manual wear `0x42EB5D` store `race << 4` in player `+0x458`. Removal clears the field at `0x42EC28`. This is runtime species state derived from the configured item index, independent of the stored grade and EXP. The complete persisted row and Data20 do not carry a separate species field.
- Activation `0x42F413–0x42F435` ORs the admitted tier into the low nibble before S2C61 action13. The preparation action still carries the requested tier, and explicit exit clears the previous tier bits while retaining the equipped species. The complete S2C50 view uses the packed byte at `0x45CFE3`, including when the egg is worn and the actor is untransformed.
- C2S84 admission at `0x47FD21` compares the configured signed species to the packed state's high bits and the tier to the configured minimum. Existing recovered slot executors only run after this matching template gate. Other ability slots remain individually scoped.

The rebuilt loader admits configured species0–8. Unsupported signed race values continue through the unsupported-item handling. The worn modifiers, progress callbacks and scene encoders share this species across ordinary equipment, stat reset and active form. The equipped grade31 species6 fixture matches 29 records in Original, Debug and Release for wear, idle TFlag0x60, activation0x63, ordered modifiers, species0 Fury rejection, exit and retirement. Both clean builds and both corrected native suites passed. Original coverage for other species and scenarios remains open.
[Runtime proof](../reverse/cocoon-species-runtime/README.md), [transformation prerequisites](../reverse/transformation-prerequisites/CONTRACT.md), [full matched species table](../reverse/transformation-prerequisites/COMPLETE-SPECIES-BONUS-TABLE.json).

## Matching PE ranges

Virtual address, compared length and SHA-256:

```text
0x4d6090 396 a426c671179cd48f286aa222acaf293a45731457319c336a481b0b35400812cd
0x42ea00 110 6926f28d05179d27601f87816e1cb845d04acc6d7fa5b18ccb4b1a0b6a5e0ba7
0x42ea70 110 a9df0421cf36df5e115d673f4bb3de91f0b174c37364fb7de49aa96f31a02654
0x42e820 154 9ea5e8732efcc6d86f41e7543d746bdfa36af8f1d083b786b5e76da30fb70710
0x42eae0 230 8a104515976f71f8d704cbb28b226b453c58e9833caff5203964da068cc0ccc9
0x42ebd0 217 eea07473d1bf6ad08ef55baf6cc3c69397f5fa462fd35a1f0c74212d84b83afd
0x42f300 352 d400b82514513685486f92baf1340f47d98382b337666b81e3749bcbf9dd3b08
0x42f460 300 379fc7cbbeffc50573c18e1b2124ee8aec820eedb9bca3054ed64ff9cd9c7ebd
0x45ce50 633 c37a03c392eac4c86f971e7c151a5507ea3291e4a770933c467b22c05dbe929f
0x46ba30 341 b67901066918d6793bb209d66080a3de29cf6c68416659bfeac5aa160246bcae
0x41d6d0 1301 188ee3eb20dd57cb55c275ff868559a11f2125fbb073d4465e1529879471b98e
0x47fc90 209 a3cd149b3f201ef03ebdb7bc892d396937c21cdbb0862e27721f6e60a2f44f35
0x42f030 461 1282bb65e302392b770d134065a591fce2b3368915cd34db03642e0252dab84a
```
