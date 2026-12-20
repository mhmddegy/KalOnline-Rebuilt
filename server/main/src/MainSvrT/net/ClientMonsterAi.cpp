#include "mainsvrt/world/PlayerBlocking.h"
#include "ClientConnection.h"
#include "mainsvrt/world/PlayerDeath.h"

#include "mainsvrt/net/WaitLoop.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include "mainsvrt/protocol/CombatPackets.h"
#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/NormalAttack.h"

#include <algorithm>
#include <cstdint>
#include <new>

namespace mainsvrt {
void CClientListener::ClearMonsterTarget(Monster& monster)
{
    // Removing one owner leaves its previous damage in the total.
    monster.hostility.erase(monster.targetWorldId);
    monster.targetWorldId = 0;
    monster.targetContribution = 0;
    monster.aiState = MonsterAiState::Roam;
    monster.chasePath.clear();
    monster.nextChasePoint = 0;
}

void CClientListener::SelectMonsterTarget(Monster& monster, std::uint32_t worldId)
{
    monster.targetWorldId = worldId;
    if (monster.sealBoss && worldId) {
        monster.sealBossEngaged = true;
        monster.sealBossLastActivity = tickSource_();
    }
    monster.aiState = MonsterAiState::Attack;
    monster.nextMovement = 0;
}

bool CClientListener::RecordMonsterHostility(Monster& monster, std::uint32_t worldId, std::uint32_t damage)
{
    if (monster.sealBoss && damage) {
        monster.sealBossEngaged = true;
        monster.sealBossLastActivity = tickSource_();
    }
    if (!damage) {
        if (!monster.targetWorldId) {
            SelectMonsterTarget(monster, worldId);
        }
        return true;
    }

    try {
        auto& contribution = monster.hostility[worldId];
        contribution += damage;
        monster.totalDamage += damage;
        if (monster.targetWorldId == worldId) {
            monster.targetContribution = contribution;
        } else if (!monster.targetWorldId || contribution > monster.targetContribution) {
            SelectMonsterTarget(monster, worldId);
            monster.targetContribution = contribution;
        }
        return true;
    } catch (const std::bad_alloc&) {
        return false;
    }
}

bool CClientListener::ScheduleMonsterAi(DWORD delay)
{
    try {
        const auto generation = monsterGeneration_;
        return waitLoop_->Schedule(delay, [this, generation] { OnMonsterAiTimer(generation); });
    } catch (const std::bad_alloc&) {
        return false;
    }
}

void CClientListener::OnMonsterAiTimer(std::uint64_t generation)
{
    const auto started = GetTickCount64();
    const std::lock_guard<std::mutex> lock(mutex_);
    if (!waitLoop_ || generation != monsterGeneration_) {
        return;
    }

    world_.VisitMonsters([this](Monster& monster) { UpdateMonsterAi(monster); });
    const auto elapsed = GetTickCount64() - started;
    const auto remaining = elapsed < monsterAiInterval ? monsterAiInterval - static_cast<DWORD>(elapsed) : 0;
    if (!ScheduleMonsterAi(remaining)) {
        log_.Add(CLog::Error, "Could not schedule monster AI.");
    }
}

bool CClientListener::IsNormalMonsterTarget(const Connection& client)
{
    const auto& profile = client.loadedCharacter;
    return !client.finishAfterWrite && profile && profile->CanAttack();
}

void CClientListener::UpdateMonsterAi(Monster& monster)
{
    if (monster.sealBoss && monster.sealBossSkillRuntime.Active()) {
        if (!monster.currentHp) return;
        const auto index = monster.sealBossSkillRuntime.Selected();
        // Other virtual skill executors remain unresolved. Do not emit a fabricated result.
        if (index != seal_boss_skill::area0 && index != seal_boss_skill::area1 &&
            index != seal_boss_skill::summon && index != seal_boss_skill::ground && index != seal_boss_skill::teleport &&
            index != seal_boss_skill::absorption && index != seal_boss_skill::physicalReaction &&
            index != seal_boss_skill::magicReaction && index != seal_boss_skill::ascension &&
            index != seal_boss_skill::overrun) return;
        const auto* skill = skillDefinitions_.Find(-2, index);
        if (!skill) return;
        const auto now = tickSource_();
        using Step = CSealBossSkillRuntime::Step;
        const auto step = monster.sealBossSkillRuntime.Advance(now, monster.nextAction,
            static_cast<std::uint32_t>(skill->delay[0]));
        if (step == Step::Prepare) {
            const auto target = FindWorldCharacter(monster.targetWorldId);
            const auto targetId = target && IsNormalMonsterTarget(*target) ? target->worldCharacterId : monster.id;
            const auto packet = protocol::EncodeSkillPreparation(monster.id, static_cast<std::uint8_t>(index), targetId);
            BroadcastWorldSightPacket(monster.x, monster.y, packet.data(), static_cast<DWORD>(packet.size()));
        } else if (step == Step::None && index == seal_boss_skill::ascension &&
                   monster.sealBossSkillRuntime.Preparing()) {
            if (monster.AdvanceSealAscension(now))
                ExecuteSealBossAreaSkill(monster, nullptr, index,
                                         static_cast<std::uint8_t>(monster.sealBossSkillRuntime.Rank()), true);
        } else if (step == Step::Execute) {
            const auto rank = static_cast<std::uint8_t>(monster.sealBossSkillRuntime.Rank());
            const auto selected = FindWorldCharacter(monster.targetWorldId);
            if ((index == seal_boss_skill::teleport || index == seal_boss_skill::overrun ||
                 index == seal_boss_skill::physicalReaction || index == seal_boss_skill::magicReaction) &&
                (!selected || !IsNormalMonsterTarget(*selected) ||
                               selected->loadedCharacter->properties.map != monster.map)) {
                monster.sealBossSkillRuntime.Cancel();
                return;
            }
            if (index == seal_boss_skill::physicalReaction || index == seal_boss_skill::magicReaction) {
                monster.nextAction = now + static_cast<std::uint32_t>(skill->delay[2]);
                monster.nextMovement = monster.nextAction;
                monster.sealBossSkillRuntime.Finish(now, static_cast<std::uint32_t>(skill->delay[1]));
                if (monster.AttachSealReactiveEffect(index, now)) {
                    const auto state = protocol::EncodeMonsterMagicState(monster.id, monster.MagicState());
                    BroadcastWorldSightPacket(monster.x, monster.y, state.data(), static_cast<DWORD>(state.size()));
                }
                const auto result = protocol::EncodeSupportSkillResult(static_cast<std::uint8_t>(index), monster.id,
                                                                        selected->worldCharacterId, rank);
                BroadcastWorldSightPacket(monster.x, monster.y, result.data(), static_cast<DWORD>(result.size()));
                return;
            }
            if (index == seal_boss_skill::area0 || index == seal_boss_skill::area1 || index == seal_boss_skill::ground ||
                index == seal_boss_skill::ascension || index == seal_boss_skill::overrun) {
                if (ExecuteSealBossAreaSkill(monster, selected.get(), index, rank)) {
                    monster.nextAction = now + static_cast<std::uint32_t>(skill->delay[2]);
                    if (index == seal_boss_skill::ascension) {
                        monster.sealBossState |= 0x10000u;
                        monster.sealBossSkillRuntime.Cancel();
                    } else {
                        monster.nextMovement = monster.nextAction;
                        monster.sealBossSkillRuntime.Finish(now, static_cast<std::uint32_t>(skill->delay[1]));
                    }
                } else {
                    monster.sealBossSkillRuntime.Cancel();
                }
                return;
            }
            if (index == seal_boss_skill::absorption) {
                const auto victimId = world_.FindMonsterInTileRings(monster.x, monster.y, 5, [&](std::uint32_t id) {
                    const auto* candidate = world_.FindMonster(id);
                    return candidate && candidate->map == monster.map && candidate->currentHp &&
                           !candidate->IsCorpse() && candidate->definitionIndex == skill->transformationSpecies;
                });
                auto* victim = world_.FindMonster(victimId);
                const auto* victimDefinition = victim ? monsterDefinitions_.Find(victim->definitionIndex) : nullptr;
                const auto* bossDefinition = monsterDefinitions_.Find(monster.definitionIndex);
                if (!victim || !victimDefinition || !bossDefinition || monster.level < 1 || monster.level > 100 ||
                    victim->level < 1 || victim->level > 100) {
                    monster.sealBossSkillRuntime.Cancel();
                    return;
                }
                monster.nextAction = now + static_cast<std::uint32_t>(skill->delay[2]);
                monster.nextMovement = monster.nextAction;
                monster.sealBossSkillRuntime.Finish(now, static_cast<std::uint32_t>(skill->delay[1]));
                monster.currentHp = static_cast<std::uint32_t>((std::min)(std::uint64_t{monster.maximumHp},
                    std::uint64_t{monster.currentHp} + monster.maximumHp / 20u));
                const auto health = protocol::EncodeMonsterHealth(monster.id, monster.currentHp);
                BroadcastWorldSightPacket(monster.x, monster.y, health.data(), static_cast<DWORD>(health.size()));
                const auto result = protocol::EncodeSupportSkillResult(static_cast<std::uint8_t>(index), monster.id, victimId, rank);
                BroadcastWorldSightPacket(monster.x, monster.y, result.data(), static_cast<DWORD>(result.size()));
                NormalAttackInput input{now, now, 1, monster.level, victim->level, 0, 0, 0, 0,
                    bossDefinition->attackType == 1 ? victimDefinition->rangedDefense : victimDefinition->meleeDefense,
                    victimDefinition->absorption, victim->currentHp};
                input.attackerIsMonster = true;
                input.targetIsMonster = true;
                NormalAttackResult damage{};
                if (!ResolveMonsterDirectDamage(input, 65535, [this] { return random_.Next(); }, damage)) return;
                if (damage.hpLoss) {
                    if (victim->freezeActive) {
                        victim->freezeActive = false;
                        const auto state = protocol::EncodeMonsterMagicState(victim->id, victim->MagicState());
                        BroadcastWorldSightPacket(victim->x, victim->y, state.data(), static_cast<DWORD>(state.size()));
                    }
                    // 48BC3C..47 passes one DWORD for all three damage outputs;
                    // 43E950 reads the primary write back as secondary input.
                    const auto applied = ApplySealBossAliasedDamage(victim->currentHp, damage.hpLoss);
                    victim->currentHp = applied.remainingHp;
                    victim->recoveryDeadline = now + 20000u;
                    if (!victim->currentHp) HandleMonsterDefeat(nullptr, *victim, victimDefinition, damage.fatal);
                }
                return;
            }
            const auto targetId = index == seal_boss_skill::teleport ? selected->worldCharacterId : monster.id;
            const auto packet = protocol::EncodeSupportSkillResult(static_cast<std::uint8_t>(index), monster.id, targetId, rank);
            BroadcastWorldSightPacket(monster.x, monster.y, packet.data(), static_cast<DWORD>(packet.size()));
            if (index == seal_boss_skill::summon) {
                const auto packed = skill->packedValue2;
                if (monster.sealSummons) {
                    monster.sealSummons->Add(skill->transformationSpecies, static_cast<std::int32_t>(packed) >> 16,
                        static_cast<std::int32_t>((packed >> 8) & 0xffu), static_cast<std::int32_t>(packed & 0xffu),
                        static_cast<std::int32_t>(monster.x), static_cast<std::int32_t>(monster.y));
                }
            } else {
                const auto center = ChooseSealBossTeleportCenter(random_.Next());
                const auto& position = selected->loadedCharacter->properties;
                std::vector<std::uint32_t> recipients;
                world_.VisitPlayersInTileSquare(position.x, position.y, 2, [&](std::uint32_t id) {
                    const auto recipient = FindWorldCharacter(id);
                    if (recipient && recipient->loadedCharacter && recipient->loadedCharacter->properties.map == monster.map)
                        recipients.push_back(id);
                });
                for (const auto id : recipients) {
                    const auto xDraw = random_.Next();
                    const auto yDraw = random_.Next();
                    const auto destination = ChooseSealBossTeleportPoint(center, xDraw, yDraw);
                    const auto recipient = FindWorldCharacter(id);
                    if (recipient && IsNormalMonsterTarget(*recipient) &&
                        !QueueTravelOffer(*recipient, {"", static_cast<std::uint8_t>(monster.map), destination.x, destination.y, 30000}))
                        Retire(*recipient);
                }
            }
            monster.nextAction = now + static_cast<std::uint32_t>(skill->delay[2]);
            monster.nextMovement = monster.nextAction;
            monster.sealBossSkillRuntime.Finish(now, static_cast<std::uint32_t>(skill->delay[1]));
        }
        return;
    }
    if (!IsRealMonsterRace(monster.race) || !monster.currentHp) {
        return;
    }
    const auto victim = FindWorldCharacter(monster.targetWorldId);
    if (monster.targetWorldId && (!victim || !IsNormalMonsterTarget(*victim))) {
        ClearMonsterTarget(monster);
    }
    if (monster.stunActive) return;
    if (monster.freezeActive && monster.aiState != MonsterAiState::Attack) return;

    const auto* definition = monsterDefinitions_.Find(monster.definitionIndex);
    if (!definition) {
        return;
    }
    const auto now = tickSource_();
    if (monster.ai4Skill.Enabled()) monster.ai4Skill.Select(now);
    if (monster.ai3Skill.Active()) {
        const auto* skill = skillDefinitions_.Find(-2, monster.ai3Skill.Index());
        if (!skill) { monster.ai3Skill.Cancel(); return; }
        using Step = CMonsterAi3Runtime::Step;
        const auto step = monster.ai3Skill.Advance(now, monster.nextAction, static_cast<std::uint32_t>(skill->delay[0]));
        if (step == Step::Prepare) {
            const auto packet = protocol::EncodeSkillPreparation(monster.id, static_cast<std::uint8_t>(monster.ai3Skill.Index()),
                monster.targetWorldId ? monster.targetWorldId : monster.id);
            BroadcastWorldSightPacket(monster.x, monster.y, packet.data(), static_cast<DWORD>(packet.size()));
        } else if (step == Step::Execute) {
            ExecuteMonsterAi3Skill(monster, now);
        }
        return;
    }
    if (monster.aiState == MonsterAiState::Roam) {
        if (now >= monster.nextMovement) {
            MoveRoamingMonster(monster, *definition, now);
        }
        return;
    }
    const bool chasing = monster.aiState == MonsterAiState::Chase;
    if (now < (chasing ? monster.nextMovement : monster.nextAction)) {
        return;
    }
    const auto& position = victim->loadedCharacter->properties;
    const auto dx = std::int64_t{position.x} - monster.x;
    const auto dy = std::int64_t{position.y} - monster.y;
    if (monster.map != position.map || !WithinMonsterRadius(dx, dy, definition->pursuitRange)) {
        ClearMonsterTarget(monster);
        return;
    }
    const bool inRange = WithinMonsterRadius(dx, dy, definition->attackRange);
    if (chasing) {
        if (inRange) {
            monster.aiState = MonsterAiState::Attack;
        } else {
            MoveChasingMonster(monster, position, *definition, now);
        }
    } else if (!inRange) {
        monster.aiState = MonsterAiState::Chase;
        monster.chasePath.clear();
        monster.nextChasePoint = 0;
    } else if (monster.ai4Skill.Enabled()) {
        const auto* skill = skillDefinitions_.Find(-2, monster.ai4Skill.Index());
        if (!skill && monster.ai4Skill.Index() != monster_ai4::physical37) return;
        using Step = CMonsterAi4Skill::Step;
        const auto preparation = skill ? static_cast<std::uint32_t>(skill->delay[0]) : 0u;
        const auto step = monster.ai4Skill.Advance(now, monster.nextAction, preparation);
        if (step == Step::Prepare) {
            const auto packet = protocol::EncodeSkillPreparation(monster.id, static_cast<std::uint8_t>(monster.ai4Skill.Index()), victim->worldCharacterId);
            BroadcastWorldSightPacket(monster.x, monster.y, packet.data(), static_cast<DWORD>(packet.size()));
        } else if (step == Step::Execute) {
            if (!ExecuteMonsterAi4Skill(monster, *victim, now)) Retire(*victim);
        }
    } else if (definition->attackType == 0 && definition->attackSpeed >= 0) {
        SwingMonsterMelee(monster, *victim, *definition, now, dx, dy);
    }
}

bool CClientListener::ExecuteSealBossAreaSkill(Monster& boss, Connection* target, int skill, std::uint8_t rank, bool pulse)
{
    const auto* definition = monsterDefinitions_.Find(boss.definitionIndex);
    const bool overrun = skill == seal_boss_skill::overrun;
    const bool ascension = skill == seal_boss_skill::ascension;
    if (!definition || (overrun && (!target || !target->loadedCharacter))) return false;
    const auto targetX = overrun ? target->loadedCharacter->properties.x : boss.x;
    const auto targetY = overrun ? target->loadedCharacter->properties.y : boss.y;
    const bool ground = skill == seal_boss_skill::ground;
    const unsigned radius = overrun ? 20u : ascension ? (boss.sealAscensionFinalPhase ? 40u : 10u) :
                            ground ? 26u : skill == seal_boss_skill::area0 ? 7u : 9u;
    std::vector<std::uint32_t> recipients;
    world_.VisitPlayersInTileSquare(targetX, targetY, radius, [&](std::uint32_t id) {
        const auto victim = FindWorldCharacter(id);
        if (victim && victim->loadedCharacter && victim->loadedCharacter->properties.map == boss.map)
            recipients.push_back(id);
    });
    // Only skill 13 has an observed PK victim. Paired PvP and other PK paths still need their own death handling.
    for (const auto id : recipients) {
        const auto victim = FindWorldCharacter(id);
        if (!victim || !IsNormalMonsterTarget(*victim)) continue;
        const auto& profile = *victim->loadedCharacter;
        if ((profile.magicState & 0x10000000u) ||
            (ground && (profile.extendedMagicState & 0x20000u)) ||
            (profile.GeneralState() & character_state::pairedPvp) ||
            ((profile.GeneralState() & character_state::playerKilling) && (!overrun || victim.get() != target))) {
            log_.Add(CLog::Error, "Seal boss area skill target has an unresolved protection or PvP state. (pid:%d)",
                     static_cast<int>(victim->characterId));
            return false;
        }
    }
    if (overrun) {
        const auto dx = std::int64_t{targetX} - boss.x;
        const auto dy = std::int64_t{targetY} - boss.y;
        if (dx || dy) boss.direction = PackNormalizedDirection(dx, dy);
    }
    for (const auto id : recipients) {
        const auto victim = FindWorldCharacter(id);
        if (!victim || !IsNormalMonsterTarget(*victim)) continue;
        auto& profile = *victim->loadedCharacter;
        auto& properties = profile.properties;
        MonsterMagicDamageInput input{};
        input.attackerLevel = boss.level;
        input.targetLevel = properties.level;
        input.resistance = profile.ElementalResistance(overrun || (ascension && boss.sealAscensionFinalPhase) ? 4 : 0);
        input.skillPower = overrun ? 3000 + static_cast<std::int32_t>(random_.Next() % 1001u) : ascension ?
            RollSealBossAscensionPower(boss.sealAscensionFinalPhase, boss.level, definition->strength,
                                       definition->intelligence, definition->wisdom, definition->minimumMagic,
                                       definition->maximumMagic, [this] { return random_.Next(); }) : ground ?
            SealBossGroundPower(boss.level, definition->strength) :
            RollSealBossAreaPower(skill, boss.level, definition->intelligence, definition->wisdom,
                                  definition->minimumMagic, definition->maximumMagic, [this] { return random_.Next(); });
        input.targetHp = properties.currentHp;
        input.targetMagicState = profile.magicState;
        input.targetExtendedState = profile.extendedMagicState;
        input.bypassFatalAdjustment = (profile.magicState & 0x01000000u) != 0;
        auto result = PrepareMonsterMagicDamage(input);
        if (!result.positiveDamage) continue;
        bool queued = ClearFreezeOnDamage(*victim);
        if (definition->attackType == 1 && (profile.magicState & protocol::protectRangeMagicMask)) {
            queued = RemoveGroupTwoBuff(*victim, protocol::StateMarkerType::ProtectRange) && queued;
            if (!queued) Retire(*victim);
            continue;
        }
        if ((profile.extendedMagicState & protocol::protectionCharges58Mask) && random_.Next() % 100u < 10u) {
            queued = ConsumeProtection58(*victim) && queued;
            if (!queued) Retire(*victim);
            continue;
        }
        victim->lastDamageTick = GetTickCount();
        FinishMonsterMagicDamage(input, [this] { return random_.Next(); }, result);
        if (result.hpLoss) {
            properties.currentHp -= result.hpLoss;
            if (!properties.currentHp) {
                CancelTrade(*victim, false);
                profile.generalState &= ~std::uint32_t{0x8004};
                profile.knockedOut = true;
                ApplyPaidDeathBuffs(profile, true);
                queued = RemovePaidDeathBuffs(*victim) && queued;
                queued = RemoveGroupTwoBuffs(*victim) && queued;
                if (GeneralState(*victim) & character_state::privateShop)
                    queued = SetPrivateShopOpen(*victim, 0) && queued;
                queued = EndCocoonTransformation(*victim) && queued;
                const auto death = protocol::EncodeActorAction(victim->worldCharacterId, protocol::main_to_client::ActorAction::Death);
                queued = BroadcastPlayerSightPacket(*victim, death.data(), static_cast<DWORD>(death.size()),
                                                   properties.x, properties.y) && queued;
                victim->revivalDeadline = tickSource_() + protocol::knockoutMarkerInitialSeconds * 1000u;
                victim->nextAttackAt = tickSource_() + protocol::knockoutMarkerInitialSeconds * 1000u;
                boss.hostility.erase(victim->worldCharacterId);
            } else {
                queued = SetResting(*victim, 0) && queued;
            }
            queued = QueuePartyMemberHealth(*victim, profile.MaximumHp()) && queued;
            const auto form = overrun ? protocol::main_to_client::skill_effect::Form::SealBossOverrun :
                ascension ? (boss.sealAscensionFinalPhase ? protocol::main_to_client::skill_effect::Form::SealBossAscensionFinal :
                                                          protocol::main_to_client::skill_effect::Form::SealBossAscension) :
                ground ? protocol::main_to_client::skill_effect::Form::SealBossGround :
                skill == seal_boss_skill::area0 ? protocol::main_to_client::skill_effect::Form::SealBossArea0 :
                                                  protocol::main_to_client::skill_effect::Form::SealBossArea1;
            const auto damage = protocol::EncodeAreaSkillDamage(static_cast<std::uint8_t>(skill), boss.id, victim->worldCharacterId,
                static_cast<std::uint16_t>(result.hpLoss), 0, form);
            BroadcastWorldSightPacket(boss.x, boss.y, damage.data(), static_cast<DWORD>(damage.size()));
            // 48B590 attaches effect7 even after lethal damage; player admission
            // does not require the victim to remain able to attack.
            if (ground && profile.AttachStun(tickSource_(), 12000)) {
                const auto state = protocol::EncodePlayerMagicState(victim->worldCharacterId, profile.magicState);
                queued = BroadcastPlayerSightPacket(*victim, state.data(), static_cast<DWORD>(state.size()),
                                                   properties.x, properties.y) && queued;
            }
        }
        if (!queued) Retire(*victim);
    }
    if (!pulse) {
        const auto result = protocol::EncodeSupportSkillResult(static_cast<std::uint8_t>(skill), boss.id,
                                                                overrun ? target->worldCharacterId : boss.id, rank);
        BroadcastWorldSightPacket(boss.x, boss.y, result.data(), static_cast<DWORD>(result.size()));
    }
    return true;
}

void CClientListener::SwingMonsterMelee(Monster& monster, Connection& victim,
                                        const CMonsterDefinitions::Definition& definition, std::uint32_t now,
                                        std::int64_t dx, std::int64_t dy)
{
    constexpr std::uint32_t zeroSpeedInterval = 0x7fffffff;
    const auto interval = definition.attackSpeed ? static_cast<std::uint32_t>(definition.attackSpeed) : zeroSpeedInterval;
    monster.nextAction = monster.nextMovement = now + interval;
    if (dx || dy) {
        monster.direction = PackNormalizedDirection(dx, dy);
    }

    auto& profile = *victim.loadedCharacter;
    auto& properties = profile.properties;
    const auto strength = definition.strength;
    const auto dexterity = definition.dexterity;
    const auto hit = definition.hit + dexterity / 8 + 15 * strength / 54;
    const auto minimum = definition.minimumAttack + (dexterity - 5) / 11 + (11 * strength - 80) / 30 +
        7 * monster.level / 10 + 1;
    const auto maximum = definition.maximumAttack + 18 * dexterity / 77 + (8 * strength - 25) / 15 + monster.level;

    // Monster melee gates the swing with its own deadline and uses the complete attack roll.
    const NormalAttackInput input{now, now, 1, monster.level, properties.level, hit, profile.PhysicalAttack().dodge,
                                  minimum, maximum, profile.PhysicalDefense(definition.attackType), profile.PhysicalAbsorption(), properties.currentHp,
                                  0, profile.extendedMagicState, true};
    MonsterPlayerSwing swing{};
    const bool blocked = ResolvePlayerBlocking(MonsterBlockingInput(profile, monster.level, definition.attackType),
                                               [this] { return random_.Next(); });
    if (!blocked && !PrepareMonsterPlayerSwing(input, [this] { return random_.Next(); }, swing)) {
        return;
    }

    bool deathQueued = true;
    bool partyQueued = true;
    if (swing.positiveDamage) {
        deathQueued = ClearFreezeOnDamage(victim) && deathQueued;
        if (definition.attackType == 1 && (profile.magicState & protocol::protectRangeMagicMask)) {
            deathQueued = RemoveGroupTwoBuff(victim, protocol::StateMarkerType::ProtectRange) && deathQueued;
        } else if ((profile.extendedMagicState & protocol::protectionCharges58Mask) && random_.Next() % 100u < 10u) {
            deathQueued = ConsumeProtection58(victim) && deathQueued;
        } else {
            FinishMonsterPlayerSwing(input, [this] { return random_.Next(); }, swing);
        }
    }
    const auto& result = swing.result;
    if (result.hpLoss) {
        victim.lastDamageTick = GetTickCount();
        properties.currentHp -= result.hpLoss;
        if (!properties.currentHp) {
            CancelTrade(victim, false);
            profile.generalState &= ~std::uint32_t{0x8004};
            profile.knockedOut = true;
            ApplyPaidDeathBuffs(profile,true);
            deathQueued = RemovePaidDeathBuffs(victim) && deathQueued;
            deathQueued = RemoveGroupTwoBuffs(victim) && deathQueued;
            if (GeneralState(victim) & character_state::privateShop) {
                deathQueued = SetPrivateShopOpen(victim, 0) && deathQueued;
            }
            deathQueued = EndCocoonTransformation(victim) && deathQueued;
            const auto death = protocol::EncodeActorAction(victim.worldCharacterId, protocol::main_to_client::ActorAction::Death);
            deathQueued = BroadcastPlayerSightPacket(victim, death.data(), static_cast<DWORD>(death.size()),
                                                      properties.x, properties.y) && deathQueued;
            victim.revivalDeadline = tickSource_() + protocol::knockoutMarkerInitialSeconds * 1000u;
            victim.nextAttackAt = tickSource_() + protocol::knockoutMarkerInitialSeconds * 1000u;
            monster.hostility.erase(victim.worldCharacterId);
            monster.targetContribution = 0;
        }
        partyQueued = QueuePartyMemberHealth(victim, profile.MaximumHp());
    }
    using protocol::main_to_client::AttackResultFlag;
    const auto flags = blocked ? AttackResultFlag::Block : result.hpLoss ? AttackResultFlag::Damage : AttackResultFlag::None;
    const auto attack = protocol::EncodeAttackResult(monster.id, victim.worldCharacterId,
                                                     static_cast<std::uint16_t>(result.hpLoss), 0, flags);
    const bool attackQueued = BroadcastPlayerSightPacket(victim, attack.data(), static_cast<DWORD>(attack.size()),
                                                         monster.x, monster.y);
    if (!deathQueued || !partyQueued || !attackQueued) {
        Retire(victim);
    }
}

} // namespace mainsvrt
