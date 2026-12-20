#pragma once

#include "mainsvrt/protocol/CombatPackets.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace mainsvrt {
namespace protocol {

namespace active_skill {
constexpr std::uint8_t running = 0;
constexpr std::uint8_t behead = 1;
constexpr std::uint8_t wild = 10; // Knight Wild Accuracy and archer Wild Strength.
}

struct ActiveSkillRequest {
    std::uint8_t index;
    client_to_main::AttackTargetKind targetKind;
    std::uint32_t targetId;
};

struct PrepareSkillRequest {
    std::uint8_t index;
    std::uint32_t value;
};

namespace main_to_client {
namespace skill_preparation {
enum class Action : std::uint8_t { Prepare = 5 };
}
namespace skill_result {
enum class Form : std::uint8_t { Support = 0, Damage = 1 };
}
namespace skill_effect {
enum class Form : std::uint8_t { TempestAreaDamage = 0, IceAreaDamage = 1, AreaDamage = 2, PoisonDamage = 3, PartyHealing = 4, PartyPlusHealing = 10, PartyInstanceHealing = 11,
                                 SealBossArea0 = 14, SealBossArea1 = 15, SealBossGround = 15,
                                 SealBossAscension = 17, SealBossAscensionFinal = 18, SealBossOverrun = 22,
                                 MonsterAi3Skill18 = 23, MonsterAi3Skill19 = 24, MonsterAi3Skill20 = 25 };
}
}

bool DecodeActiveSkillRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                               ActiveSkillRequest& request);
bool DecodeRunSkillMode(std::uint8_t row, const std::uint8_t* data, std::size_t size, bool& enabled);
bool DecodePrepareSkillRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                                PrepareSkillRequest& request);
std::array<std::uint8_t, 13> EncodeSkillPreparation(std::uint32_t actor, std::uint8_t index, std::uint32_t value);
std::array<std::uint8_t, 19> EncodeSkillAttackResult(std::uint8_t index, std::uint32_t attackerId,
    std::uint32_t targetId, std::int32_t rank, std::uint16_t hpLoss, std::uint16_t secondaryDamage,
    main_to_client::AttackResultFlag flags);
std::array<std::uint8_t, 14> EncodeSupportSkillResult(std::uint8_t index, std::uint32_t caster,
    std::uint32_t target, std::uint8_t rank);
std::array<std::uint8_t, 17> EncodeAreaSkillDamage(std::uint8_t index, std::uint32_t caster,
    std::uint32_t target, std::uint16_t amount, std::uint16_t secondary, main_to_client::skill_effect::Form form);
std::array<std::uint8_t, 17> EncodePartyHealingEffect(std::uint8_t index, std::uint32_t caster,
    std::uint32_t target, std::uint16_t amount);

} // namespace protocol
} // namespace mainsvrt
