# Active skill execution roots

The active IDB and the Clean Repack original `MainServer - 3.exe` agree in the captured ranges. Its SHA-256 is `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`. Learned class-zero Thunder through C2S16 is implemented and verified within its recorded neutral-monster scope. C2S43 and other executions remain static recovery. [Thunder verification](THUNDER.md) · [Persisted ranks](CHARACTER_SKILLS.md) · [Learning and upgrades](SKILL_PROGRESSION.md)

## Entered dispatch

The decoded C2S16 case begins at `0x453353` in the opcode-minus-11 jump table. It requires `(clientState & 9) == 8`, reads one skill-index byte, then passes the remaining request to `CPlayerSkill::Execute` at `0x47FBB0`. If general-state entry protection `0x2000` is set, `0x453385–0x4533B5` clears that bit and resets the attack clock at `player+0x5A8` to the current DWORD tick before dispatch.

`0x47FBB0` accepts an index below 84, resolves the current learned slot at `playerSkill + 8 + 4*index`, and calls its virtual `+0x04` only when the slot exists. The remaining body is interpreted by that concrete skill. It does not itself debit points or emit a generic result.

C2S43 is a separate entered request at `0x45328E`. It reads `bd {skillIndex, value}`, clears the same entry protection and resets the attack clock, then accepts indices below 93 at `0x4532FB`. The preparatory helper `0x480390` returns true immediately for indices 64 and above. Below 64 it resolves a learned slot and calls virtual `+0x40`. On success the dispatch broadcasts S2C61 `dbbd {runtimeId,5,skillIndex,value}` at `0x453346`. These distinct bounds and hooks must remain separate. The name and permitted interpretation of `value` still need per-skill recovery.

## First attack skill lead

The existing class-zero factory identifies skill 3 as `CThunder`. Its vtable at `0x4BC690` uses execution `0x481750`, generic target gate `0x480E80`, MP debit `0x481040`, and damage `0x482000`. The attack-value hook `0x48DDF0` adds eight times the skill rank to its input attack value. Definition registration and copied rank semantics are recorded in the progression contract.

Execution reads `bd {targetKind,targetRuntimeId}`. Kind 0 looks up a player through `0x450810`; kind 1 looks up a monster through `0x43A240`. Unsupported kinds resolve no target. The shared eligibility gate checks normal actor state, matching map, a player-state exclusion, equipped slot zero, enough MP and the player's target-eligibility virtual. The neutral ordinary-monster route has no distance check. Player targets and additional state branches remain open. [Recovered gates](THUNDER.md#request-and-clocks)

A successful gate computes a paced interval through `0x480F20`, updates the player's attack clock from its attack speed, turns toward the target, tests block, performs the skill damage virtual and invokes target defense when damage is unsuccessful. The MP debit hook runs after that damage attempt, including the blocked route. The common result at `0x481924` is S2C63 `bddbbwwb {skillIndex,attackerId,targetId,1,rank,primaryLoss,secondaryLoss,flags}`. It is 19 bytes including the header. The accepted damage, fatal and block flags occupy bits 0, 1 and 2. The attacker's position is the common broadcast origin.

Thunder's MP-cost hook `0x48DF00` returns its copied base MP field at offset `0x24` plus rank. Its interval hook `0x481F10` returns the copied field at offset `0x2C` plus the player's attack speed. The loader stores the sum of the first two `delay` fields there. The hit adjustment hook `0x48DE10` returns `rank / 2`. The original and both standalone builds verified an 11-MP cost for configured MP10 and learned rank one.

When target resolution or eligibility fails, the skill can send S2C61 `db {attackerId,0}` if its stored field at offset `0x28` is nonzero. A temporary target reference spans execution and is released at `0x481962`. The paced interval helper stores `now + fullInterval` and returns either the full interval or the shorter interval remaining after the prior deadline. Its ratio participates in the damage calculation. The raw damage virtual is captured with its actual vtable calls because decompiler argument types are incomplete; it must not be replaced with an assumed fixed multiplier.

## Behead and remaining work

Skill1 uses `CBehead` at vtable `0x4BC490` in classes0/1/2. Execution `0x4813A0` checks the target's retained corpse state. On success it restores one tenth of maximum HP and MP, turns toward the target, broadcasts S2C63 `bddbb`, sends target action10 through S2C61 and retires the corpse. The race-zero AI1/2 death path retains the actor for ten seconds. A learned knight's consumption and natural expiry match Original, Debug and Release in the bounded fixture. [Behead](BEHEAD.md)

The completed Thunder slice covers learned-slot dispatch, configured timing and MP, neutral physical damage, common result order and durable MP/experience. Other skill classes, casting preparation, passive effects and nonneutral buffs remain assigned gaps. Additional runtime cases are still required for nonneutral block/fatal/secondary effects and PvP.

[Raw capture](../reverse/active-skill-dispatch-evidence.json) includes all dispatch instructions, vtable slots and the related decompilation. Fifteen half-open ranges match the original PE, including `0x45328E–0x4533DE`, `0x47FBB0–0x47FBF3`, `0x480390–0x4803D8`, both vtables and the captured execution and property functions. Reference game skill data was read without mutation and remains outside Git.
