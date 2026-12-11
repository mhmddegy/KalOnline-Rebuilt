#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mainsvrt {
namespace protocol {

namespace client_to_main {
enum class AttackTargetKind : std::uint8_t { Player = 0, Monster = 1 };
}

struct AttackRequest {
    client_to_main::AttackTargetKind targetKind;
    std::uint32_t targetId;
};

namespace main_to_client {
enum class ActorAction : std::uint8_t { SkillAborted = 0, Rest = 3, Corpse = 8, Death = 9, Beheaded = 10 };
namespace player_combat {
constexpr std::uint8_t roleDecay = 14;
constexpr std::uint8_t killedByPlayerKiller = 3;
constexpr std::uint8_t defeatedPlayerKiller = 2;
constexpr std::uint8_t playerKillerDefeated = 5;
}
enum class MonsterKillFlag : std::uint8_t { Normal = 0, Fatal = 1 };

enum class AttackResultFlag : std::uint8_t {
    None = 0,
    Damage = 0x01,
    Fatal = 0x02,
    Block = 0x04,
};
}

bool DecodeAttackRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, AttackRequest& request);
std::array<std::uint8_t, 8> EncodeActorAction(std::uint32_t actorId, main_to_client::ActorAction action);
std::array<std::uint8_t, 4> EncodeCombatRoleDecay();
std::array<std::uint8_t, 4> EncodeDefeatedPlayerKiller();
std::array<std::uint8_t, 8> EncodePlayerKillerDefeated(std::uint32_t victimId);
std::vector<std::uint8_t> EncodePlayerKillerRecord(const std::string& guild, const std::string& attacker, const std::string& victim);
std::array<std::uint8_t, 8> EncodeKilledByPlayerKiller(std::uint32_t attackerId);
std::array<std::uint8_t, 9> EncodeRestStopped(std::uint32_t actorId);
std::array<std::uint8_t, 9> EncodeRestAction(std::uint32_t actorId, std::uint8_t mode);
std::array<std::uint8_t, 8> EncodeMonsterKillInfo(std::uint32_t monsterId, main_to_client::MonsterKillFlag flag);
std::array<std::uint8_t, 16> EncodeAttackResult(std::uint32_t attackerId, std::uint32_t targetId,
                                               std::uint16_t hpLoss, std::uint16_t secondaryDamage,
                                               main_to_client::AttackResultFlag flags);

} // namespace protocol
} // namespace mainsvrt
