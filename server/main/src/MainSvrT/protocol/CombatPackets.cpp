#include "mainsvrt/protocol/CombatPackets.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt {
namespace protocol {

std::array<std::uint8_t, 4> EncodeDefeatedPlayerKiller()
{
    return {{4, 0, main_to_client::playerCombatControl, main_to_client::player_combat::defeatedPlayerKiller}};
}

std::array<std::uint8_t, 8> EncodePlayerKillerDefeated(std::uint32_t victimId)
{
    std::array<std::uint8_t, 8> frame{8, 0, main_to_client::playerCombatControl, main_to_client::player_combat::playerKillerDefeated};
    WriteU32(frame.data() + 4, victimId);
    return frame;
}

std::vector<std::uint8_t> EncodePlayerKillerRecord(const std::string& guild, const std::string& attacker, const std::string& victim)
{
    std::vector<std::uint8_t> frame(3, 0);
    frame[2] = main_to_db::playerKillerRecord;
    for (const auto* field : {&guild, &attacker, &victim}) {
        frame.insert(frame.end(), field->begin(), field->end());
        frame.push_back(0);
    }
    WriteU16(frame.data(), static_cast<std::uint16_t>(frame.size()));
    return frame;
}

std::array<std::uint8_t, 4> EncodeCombatRoleDecay()
{
    return {{4, 0, main_to_client::playerCombatControl, main_to_client::player_combat::roleDecay}};
}

std::array<std::uint8_t, 8> EncodeKilledByPlayerKiller(std::uint32_t attackerId)
{
    std::array<std::uint8_t, 8> frame{8, 0, main_to_client::playerCombatControl,
        main_to_client::player_combat::killedByPlayerKiller};
    WriteU32(frame.data() + 4, attackerId);
    return frame;
}

std::array<std::uint8_t, 9> EncodeRestStopped(std::uint32_t actorId)
{
    return EncodeRestAction(actorId, 0);
}

std::array<std::uint8_t, 9> EncodeRestAction(std::uint32_t actorId, std::uint8_t mode)
{
    std::array<std::uint8_t, 9> frame{9, 0, main_to_client::actorAction};
    *WriteU32(frame.data() + 3, actorId) = static_cast<std::uint8_t>(main_to_client::ActorAction::Rest);
    frame[8] = mode;
    return frame;
}

bool DecodeAttackRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, AttackRequest& request)
{
    if (size < 1 + sizeof(std::uint32_t)) {
        return false;
    }
    request.targetKind = static_cast<client_to_main::AttackTargetKind>(CClientHandshake::DecodeByte(row, data[0]));
    request.targetId = CClientHandshake::DecodeDword(row, data + 1);
    return true;
}

std::array<std::uint8_t, 8> EncodeActorAction(std::uint32_t actorId, main_to_client::ActorAction action)
{
    std::array<std::uint8_t, 8> frame{8, 0, main_to_client::actorAction};
    *WriteU32(frame.data() + 3, actorId) = static_cast<std::uint8_t>(action);
    return frame;
}

std::array<std::uint8_t, 8> EncodeMonsterKillInfo(std::uint32_t monsterId, main_to_client::MonsterKillFlag flag)
{
    std::array<std::uint8_t, 8> frame{8, 0, main_to_client::monsterKillInfo};
    *WriteU32(frame.data() + 3, monsterId) = static_cast<std::uint8_t>(flag);
    return frame;
}

std::array<std::uint8_t, 16> EncodeAttackResult(std::uint32_t attackerId, std::uint32_t targetId,
                                               std::uint16_t hpLoss, std::uint16_t secondaryDamage,
                                               main_to_client::AttackResultFlag flags)
{
    std::array<std::uint8_t, 16> frame{16, 0, main_to_client::attackResult};
    auto* output = WriteU32(frame.data() + 3, attackerId);
    output = WriteU32(output, targetId);
    output = WriteU16(output, hpLoss);
    output = WriteU16(output, secondaryDamage);
    *output = static_cast<std::uint8_t>(flags);
    return frame;
}

} // namespace protocol
} // namespace mainsvrt
