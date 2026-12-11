#include "mainsvrt/protocol/ActiveSkillPackets.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

namespace mainsvrt {
namespace protocol {

bool DecodePrepareSkillRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                                PrepareSkillRequest& request)
{
    if (!data || size < 5) return false;
    request.index = CClientHandshake::DecodeByte(row, data[0]);
    request.value = CClientHandshake::DecodeDword(row, data + 1);
    return true;
}

std::array<std::uint8_t, 13> EncodeSkillPreparation(std::uint32_t actor, std::uint8_t index, std::uint32_t value)
{
    std::array<std::uint8_t, 13> frame{13, 0, main_to_client::actorAction};
    auto* output = WriteU32(frame.data() + 3, actor);
    *output++ = static_cast<std::uint8_t>(main_to_client::skill_preparation::Action::Prepare);
    *output++ = index;
    WriteU32(output, value);
    return frame;
}

bool DecodeActiveSkillRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                               ActiveSkillRequest& request)
{
    if (!data || size < 2 + sizeof(std::uint32_t)) {
        return false;
    }
    request.index = CClientHandshake::DecodeByte(row, data[0]);
    request.targetKind = static_cast<client_to_main::AttackTargetKind>(CClientHandshake::DecodeByte(row, data[1]));
    request.targetId = CClientHandshake::DecodeDword(row, data + 2);
    return true;
}

bool DecodeRunSkillMode(std::uint8_t row, const std::uint8_t* data, std::size_t size, bool& enabled)
{
    if (!data || size < 2 || CClientHandshake::DecodeByte(row, data[0]) != active_skill::running) return false;
    enabled = CClientHandshake::DecodeByte(row, data[1]) != 0;
    return true;
}

std::array<std::uint8_t, 19> EncodeSkillAttackResult(std::uint8_t index, std::uint32_t attackerId,
    std::uint32_t targetId, std::int32_t rank, std::uint16_t hpLoss, std::uint16_t secondaryDamage,
    main_to_client::AttackResultFlag flags)
{
    std::array<std::uint8_t, 19> frame{19, 0, main_to_client::skillResult, index};
    auto* output = WriteU32(frame.data() + 4, attackerId);
    output = WriteU32(output, targetId);
    *output++ = static_cast<std::uint8_t>(main_to_client::skill_result::Form::Damage);
    *output++ = static_cast<std::uint8_t>(rank);
    output = WriteU16(output, hpLoss);
    output = WriteU16(output, secondaryDamage);
    *output = static_cast<std::uint8_t>(flags);
    return frame;
}

std::array<std::uint8_t, 14> EncodeSupportSkillResult(std::uint8_t index, std::uint32_t caster,
    std::uint32_t target, std::uint8_t rank)
{
    std::array<std::uint8_t,14> frame{14,0,main_to_client::skillResult,index};
    auto* output=WriteU32(frame.data()+4,caster);
    output=WriteU32(output,target);
    *output++=static_cast<std::uint8_t>(main_to_client::skill_result::Form::Support);
    *output=rank;
    return frame;
}

std::array<std::uint8_t, 17> EncodeAreaSkillDamage(std::uint8_t index, std::uint32_t caster,
    std::uint32_t target, std::uint16_t amount, std::uint16_t secondary, main_to_client::skill_effect::Form form)
{
    std::array<std::uint8_t,17> frame{17,0,main_to_client::skillEffect,
        static_cast<std::uint8_t>(form),index};
    auto* output=WriteU32(frame.data()+5,caster);
    output=WriteU32(output,target);
    output=WriteU16(output,amount);
    WriteU16(output,secondary);
    return frame;
}

std::array<std::uint8_t, 17> EncodePartyHealingEffect(std::uint8_t index, std::uint32_t caster,
    std::uint32_t target, std::uint16_t amount)
{
    std::array<std::uint8_t,17> frame{17,0,main_to_client::skillEffect,
        static_cast<std::uint8_t>(main_to_client::skill_effect::Form::PartyHealing),index};
    auto* output=WriteU32(frame.data()+5,caster);
    output=WriteU32(output,target);
    WriteU16(output,amount);
    return frame;
}

} // namespace protocol
} // namespace mainsvrt
