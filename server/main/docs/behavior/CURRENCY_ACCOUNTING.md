# Currency change accounting

The active Clean Repack IDB and the original Main executable match in all nine captured ranges. The input SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. These ranges supplement the Money drop contract. [PE evidence](../reverse/currency-accounting-evidence.json) · [Money pickup](MONSTER_MONEY.md)

Original `dword_4E2014` tracks signed process-wide currency change. It starts at zero and uses `InterlockedExchangeAdd`, with 32-bit wrapping arithmetic. Loading an owned wallet does not add its balance. Ground Money has no owned balance and changes this statistic only when it is successfully transferred into inventory.

| Original hook | Counter effect |
| --- | --- |
| Money insertion `0x42D9C0` | Add the entire count except reason10. This includes a first ground wallet and a fresh seller-proceeds wallet. |
| Money amount mutation `0x42DB00` | Add the nominal signed delta except reasons10,26,50,51 and positive reason15. A negative storage fee therefore reduces the statistic; a positive transfer from storage does not increase it. |
| Money deletion `0x42D920` | Subtract the remaining quantity before clearing the wallet reference and publishing removal. |

The amount hook updates the statistic before the signed stack-limit calculation. A saturated positive pickup therefore adds its nominal count even though the client total is clamped. It does not derive the statistic by subtracting successive displayed wallet totals. Existing-wallet seller proceeds and buyer settlement use reason51, so their amount updates are excluded. Normal mail postage uses its own reason and reduces the statistic.

The original status pane reads this counter at `0x496233` and formats it with signed `%d`. The rebuild exposes the same signed value to its existing status refresh. Both the fingerprinted original and the two rebuilds displayed37 after first-wallet insertion and after crediting a loaded100-unit wallet to137. The original balance contributed zero. The six process UI runs retain PNG and OCR artifacts separately from the headless packet checks. Negative spending and wrapped counter comparisons remain open.

The generated-item marker is separate. Marker1 increments the recipient's DWORD at `player+0x53C` on both a new wallet at `0x42DA05` and a merge at `0x42E59B`; marker2 uses `player+0x540`. Ownership release clears the source marker before an unowned pickup. The one-second loaded-player path calls the marker1 consumer at `0x452BFF`. Its empty-mentor branch resets a signed accumulated value of at least100 without emitting a payment. Linked mentoring and marker2 settlement require their separate evidence and runtime coverage.

The process statistic also has two reachable consumers beyond the pane: the administrative `/money` reply at `0x461EFC` and the population census at `0x450AD0`. The latter logs `$$Currency Increment : %d` and sends DB74 with seven dwords, ending with this statistic. The caller at `0x40A887` runs after sixty one-second steps and sixty minute steps, so this is an hourly census. Its complete population buckets, command privilege path, calendar timing and Data log effects remain unresolved; Money pickup itself sends only DB6 or DB8. No pickup-specific DB74 is synthesized.
