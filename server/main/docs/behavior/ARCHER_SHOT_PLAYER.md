# Archer Shot against players

The loaded class2/index3 Shot path uses original player eligibility, blocking, physical defense and neutral lifecycle alongside Shot's independent timing, hit, damage and MP formulas. [Static evidence](../reverse/PLAYER_SHOT_PREREQUISITES.md).

Guarded Original/Debug/Release two-client comparisons passed a rank2 neutral case: the unflagged cast aborts, then a flagged attacker prepares and hits for127, spends22 MP and saves the resulting state. Both clients' result packets and retirement saves are checked. [Proof](../reverse/archer-shot-player-runtime/README.md). The accepted comparison had a first-attempt hit in each image; an earlier Original run recorded a valid miss, but matching-original miss parity is not claimed.

Actual SQL, varied defenses and ranks, block and miss comparisons, lethal/PK-victim penalties, richer duel/guild-war policies, nonneutral effects, timing and failures remain open.

Protect Range's Original and corrected Release comparisons observed the distinct fatal Shot branch. The class-two Shot `+0x1C` virtual adds ten to the caster's fatal chance. Player damage takes half the reduced attack as the fatal-power base before adding the resulting damage. In the earlier neutral knight-target profile, the observer accepts exact ordinary loss 127 with flags 1 or fatal loss 158 with flags 3. `-ObserveArcherShotPlayerSemantic` permits independently validated differences in natural rolls while retaining the actual branch bytes in the trace. The corrected regression passed all three images with 51 identical records and ordinary loss127 in each. [Fatal evidence and regression](../reverse/protect-range-runtime/README.md)
