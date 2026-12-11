# Class-zero physical passive, skill index2

Status: bounded class0/index2 passive implemented and verified. Both full builds,74 native checks per configuration,15 original/rebuilt comparisons and all four sibling SQL pairings pass. [Primary capture](../reverse/knight-physical-passive-evidence.json) independently matches18 complete functions and two ranges against the matching Clean Repack executable. The skill is labeled by its class/index and physical effects; no unverified display name is inferred.

## Original contract

Factory range4AE9D7..4AEA26 constructs48DD10 and registers class0/key2. Constructor selects4BC4E0. Virtual+8 is4814F0; learn+3C is480E40, upgrade+2C is481000. Other classes' index2 prototypes are separate and must retain their existing scope.

On ordinary load,47F6B0 registers learned clones and later duplicate rows replace earlier ones. InitSkill47FC00 visits occupied indices0..83 in ascending order and applies their passive before the final snapshot; raw skill rows retain their original order/count. Passive4814F0 with initial application adds floor(rank/2) to signed hit atplayer+0x78 and floor(rank/2)+1 to both signed physical attacks at+0x80/+0x84. A present rank0 therefore adds1 to both attacks, while an absent slot adds nothing. Persisted rank255 adds127 hit and128 attack. This is separate from weapon modifiers and does not modify the five base-stat bytes or SQL player fields.

On upgrade,4814F0 first removes all old rank contributions directly, then adds new contributions via property virtual+0x5C. Notice order is hit9, maximum physical12, minimum physical11. All three notices are S2C69/bw even when a value is unchanged. Property459840 emits the effective getter result, narrowed to a WORD. Existing percent-modifier producers remain separately owned; neutral first coverage has zero percent modifiers.

Learn47F7A0 clones and assigns rank1, applies the passive, installs the slot, spends SU, emits the SU word then81{index,rank}, and queues Data9{PID,index,SUword}. Upgrade47F970 invokes the passive with old/new ranks before storing the new rank, spends SU, emits SU and81, then Data10{PID,index,rankbyte,SUword}. Class0/index2 always spends a point. Existing caller requires positive runtime SU. Failure of the one-way Data queue does not roll back local effects.

Configured learn requires minimum level, specialty intersection, prerequisite and an empty slot. Generic upgrade requires current rank below maximum and player level greater than minimum+currentRank-1. Preserve configured prototype defaults; do not infer permission from a skill's presence. Runtime ranks above255 on unusually configured upgrades require the existing byte-only skill model to be extended and are explicitly unresolved in this bounded slice.

## Delivery and acceptance

Implement a separate class-qualified physical-passive contribution model, reuse it in PhysicalAttack so all existing consumers see the recovered effect, enable only this prototype's generic progression, and emit exact three passive property notices before SU/skill/Data writes. Add named minimum/maximum attack property codes beside existing property numbers. Update project/filter entries together.

Native normal-entry cases must cover absent/present0, duplicate-later-wins, loaded255, class distinction, ordinary learn/upgrade, unchanged notice values, level/cap/SU/specialty/prerequisite denials, full saved properties and normal reload. Original process comparisons must validate complete skill/inventory/property/client/Data/save streams, preserve original raw rows and bind runtime IDs before normalization. Connected sibling acceptance must prove both Data9/10 effects independently before a later full save, exact audits, normal Auth/Data reload and foreign state preservation.

Live fixture reservation: UID9071/PID8152 and foreignUID9072/PID8153, fixed IIDs5560..5569 and index60075; arena23744/7168 (physical cell2), separate from trade/player-combat/shop actors. Fresh item IDs remain dynamically bound. All inputs and databases are disposable; original assets remain untouched.

Broader other-class index2 effects, other passives, reset/refund, nonneutral percent producers, ranks beyond the byte model and exact concurrent/failure semantics remain explicit subsequent work. This slice does not establish full skill or server parity.

## Original runtime captured before source

All four Original profiles pass: ordinary paid learn1/SU2 then upgrade2/SU1 with rank3 blocked by LV2; final duplicate rank2 applied once while raw row order remains; present rank0 attack+1; rank255 hit+127/attack+128. Loaded notices precede raw S2C16 and the later three weapon notices; snapshots include the final equipped contributions. The exact retirement save leaves base stats unchanged. The fixtures suppress unrelated keepalives with matched System2 configuration/greeting. [Raw traces and input scope](../reverse/knight-physical-passive-runtime.json). Actual normal-attack consumer runtime verification remains a separate acceptance entry.


## Ordinary attack consumer fixture

The maintained optional attack profile loads class0/index2 rank2 with the same fixed sword, then attacks a real race1/AI1/LV2 monster at positive32 distance. It validates the complete HP150 target announcement and both runtime actor IDs before exact private Rage2 and S2C62 damage22. A real2000ms post-hit quiet window and the complete HP149/MP157/SU3/Rage2 retirement save verify this authored lane. Natural hit-roll misses remain failed realizations of the conditional successful-hit fixture; their outcomes are never normalized.

The target authors (sight 0 0). [Primary zero-pursuit evidence](../reverse/knight-physical-passive-zero-pursuit-evidence.json) matches three complete functions against the D7 runtime PE: parser4374F4 writes the sight pair to template+124/+128, setup43CF09 copies it to runtime+544/+548, and attack43D597 checks squared distance against pursuit radius before the melee branch. At positive32 distance, pursuit0 releases the target through43D5D7/43D5E7 before retaliation. Monster race, AI, level, HP, attack range and player damage inputs retain their prior values.

[Attack runtime proof](../reverse/knight-physical-passive-attack-runtime.json) preserves the initial pursuit64 fixture and its later HP123 retirement failure as a legitimate scheduling boundary, plus the corrected immediate and delayed Original observations. Initial successful pursuit64 retirement established only the pre-retaliation scope; it did not guarantee HP149 under a longer schedule. The proof also retains the earlier startup/direction fixture failures and the live roster reserved-field correction. The parent-owned final three-image matrix is recorded separately when complete.

## Verified source delivery

KnightPhysicalPassive contains the class-qualified contribution model. CharacterProfile separates unequipped and equipped physical stats; the existing combat, stat-update, equipment and snapshot consumers share the same contribution. Skill progression uses the original generic level/max/prerequisite gates and paid point rules. ClientSkills emits69/9,12,11 before SU/81/Data9 or10; ClientCharacterLoad emits unequipped passive notices before raw16 and equipment activation. Project and filter entries are synchronized.

Both Debug/Release full solution builds pass with0warnings and PDB/MAP output. Both full native/catalog suites pass74 checks, including duplicate/rank0/rank255, class separation and actual ordinary attack-model22 with unchanged random/clock ownership. Five complete Original/Debug/Release profiles pass15 comparisons: learn, duplicate, zero, rank255 and actual attack. The actual-hit profile uses independently recovered zero-pursuit inputs and verifies complete announcement/endpoints, private Rage2 before22, two seconds quiet and exactHP149/Rage2 retirement. Other actual timing/random trajectories remain separate.

All four connected SQL pairings verify rank2/SU1 before any full save, one ordinary save, exact skill/point trigger chronology and all nine fields of four SQL/text audits per harness, unchanged weapon/foreign metadata, two Auth pairs and normal loaded-only selection reload without a second save. Decoder readbacks assert unequipped17/23/35; actual socket reload asserts equipped1017/22/22. [Exact images, source hashes, failures and scopes](../reverse/knight-physical-passive-verification.json).

The native trade control's absent-target answer now waits for its own ordinary93 ACK before another socket sends a dependent request. Native Thunder uses authored paused wait-clock generation/AI visits before seeding casts. Both are test input corrections, with positive assertions and production timers unchanged. Earlier silent trade/Thunder native failures remain preserved; their exact individual failing frames were not captured, so their causes are not retroactively labeled proved.
