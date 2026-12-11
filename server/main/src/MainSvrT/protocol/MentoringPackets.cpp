#include "mainsvrt/protocol/MentoringPackets.h"

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <algorithm>
#include <cstring>
#include <utility>

namespace mainsvrt {
namespace protocol {
namespace {

constexpr std::uint8_t mentoringAuthSubtype = 5;
constexpr std::uint8_t mentoringResultGroup = 43;
constexpr std::uint8_t mentoringRosterReply = 1;
constexpr std::uint8_t directPromptSelector = 1;
constexpr std::uint8_t alternatePromptFlag = 4;

} // namespace

void InsertMentoringRelation(std::vector<MentoringRelation>& rows, MentoringRelation relation)
{
    const auto pos = std::lower_bound(rows.begin(), rows.end(), relation.type,
        [](const MentoringRelation& row, std::uint8_t type) { return row.type < type; });
    rows.insert(pos, std::move(relation));
}

bool DecodeMentoringRelations(const std::uint8_t*& cursor, const std::uint8_t* end,
                              std::vector<MentoringRelation>& rows)
{
    if (cursor == end) return false;
    const auto count = *cursor++;
    for (unsigned i = 0; i < count; ++i) {
        if (cursor == end) return false;
        MentoringRelation relation;
        relation.type = *cursor++;
        const auto* terminator = std::find(cursor, end, std::uint8_t{0});
        if (terminator == end || static_cast<std::size_t>(terminator - cursor) >= mentoringNameCapacity ||
            static_cast<std::size_t>(end - terminator) < 11) return false;
        relation.name.assign(reinterpret_cast<const char*>(cursor), reinterpret_cast<const char*>(terminator));
        cursor = terminator + 1;
        relation.characterId = ReadU32(cursor); cursor += 4;
        relation.accountId = ReadU32(cursor); cursor += 4;
        relation.characterClass = *cursor++;
        relation.level = *cursor++;
        InsertMentoringRelation(rows, std::move(relation));
    }
    return true;
}

std::vector<std::uint8_t> EncodeMentoringRoster(const std::vector<MentoringRelation>& rows)
{
    std::vector<std::uint8_t> result{0, 0, main_to_client::mentoring, mentoringRosterReply,
                                     static_cast<std::uint8_t>(rows.size())};
    for (const auto& row : rows) {
        result.push_back(row.type);
        const auto pos = result.size(); result.resize(pos + 4);
        WriteU32(result.data() + pos, row.characterId);
        result.insert(result.end(), row.name.begin(), row.name.end()); result.push_back(0);
        result.push_back(row.online ? 1 : 0); result.push_back(row.characterClass); result.push_back(row.level);
    }
    WriteU16(result.data(), static_cast<std::uint16_t>(result.size()));
    return result;
}

std::vector<std::uint8_t> EncodeMentoringAdd(std::uint32_t ownerId, const MentoringRelation& relation)
{
    if (relation.name.size() >= mentoringNameCapacity) return {};
    std::vector<std::uint8_t> result(3 + 4 + 1 + 4 + 4 + 1, 0);
    result[2] = main_to_db::mentoring;
    WriteU32(result.data() + 3, ownerId);
    WriteU32(result.data() + 8, relation.characterId);
    WriteU32(result.data() + 12, relation.accountId);
    result[16] = relation.type;
    result.insert(result.end(), relation.name.begin(), relation.name.end()); result.push_back(0);
    result.push_back(relation.characterClass); result.push_back(relation.level);
    WriteU16(result.data(), static_cast<std::uint16_t>(result.size()));
    return result;
}

std::array<std::uint8_t, 12> EncodeMentoringBalance(std::uint32_t ownerId, std::uint32_t delta)
{
    std::array<std::uint8_t, 12> result{{12, 0, main_to_db::mentoring}};
    WriteU32(result.data() + 3, ownerId);
    result[7] = mentoring_wire::balanceMode;
    WriteU32(result.data() + 8, delta);
    return result;
}

std::vector<std::uint8_t> EncodeMentoringNamedResult(std::uint8_t code, std::uint8_t value, const std::string& name)
{
    if (name.size() >= mentoringNameCapacity) return {};
    std::vector<std::uint8_t> result{0, 0, main_to_client::messageWithValue, mentoringResultGroup, code, value};
    result.insert(result.end(), name.begin(), name.end()); result.push_back(0);
    WriteU16(result.data(), static_cast<std::uint16_t>(result.size()));
    return result;
}

bool DecodeMentoringRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, MentoringRequest& request)
{
    if (!data || !size) return false;
    MentoringRequest decoded;
    decoded.mode = static_cast<MentoringMode>(CClientHandshake::DecodeByte(row, data[0]));
    switch (decoded.mode) {
    case MentoringMode::Invite: {
        const auto limit = (std::min)(size - 1, decoded.name.size());
        std::array<char, mentoringNameCapacity> name{};
        for (std::size_t i = 0; i < limit; ++i) {
            const auto character = CClientHandshake::DecodeByte(row, data[1 + i]);
            if (!character) {
                decoded.name = name;
                break;
            }
            name[i] = static_cast<char>(character);
        }
        break;
    }
    case MentoringMode::Answer:
        if (size < 6) return false;
        decoded.actorId = CClientHandshake::DecodeDword(row, data + 1);
        decoded.accepted = CClientHandshake::DecodeByte(row, data[5]);
        break;
    case MentoringMode::Consent:
        if (size < 6) return false;
        decoded.accepted = CClientHandshake::DecodeByte(row, data[1]);
        decoded.actorId = CClientHandshake::DecodeDword(row, data + 2);
        break;
    case MentoringMode::Roster:
        break;
    case MentoringMode::Prompt:
        if (size < 7 || CClientHandshake::DecodeByte(row, data[1]) != directPromptSelector) return false;
        decoded.alternatePrompt = (CClientHandshake::DecodeByte(row, data[2]) & alternatePromptFlag) != 0;
        decoded.actorId = CClientHandshake::DecodeDword(row, data + 3);
        break;
    default:
        return false;
    }
    request = decoded;
    return true;
}

std::array<std::uint8_t, 17> EncodeMentoringAuthRequest(MentoringAuthAction action, std::uint32_t requesterId,
    std::uint32_t requesterAccount, std::uint32_t otherActorId)
{
    std::array<std::uint8_t, 17> frame{17, 0, main_to_auth::event, mentoringAuthSubtype};
    auto* output = WriteU32(frame.data() + 4, requesterId);
    output = WriteU32(output, requesterAccount);
    *output++ = static_cast<std::uint8_t>(action);
    WriteU32(output, otherActorId);
    return frame;
}

std::array<std::uint8_t, 6> EncodeMentoringResult(MentoringResult result)
{
    return {6, 0, main_to_client::messageWithValue, mentoringResultGroup, static_cast<std::uint8_t>(result), 0};
}

std::array<std::uint8_t, 5> EncodeEmptyMentoringRoster()
{
    return {5, 0, main_to_client::mentoring, mentoringRosterReply, 0};
}

MentoringPromptFrame EncodeMentoringPrompt(bool alternate, std::uint32_t requesterId, const std::string& name)
{
    MentoringPromptFrame frame;
    if (name.size() >= mentoringNameCapacity) return frame;
    frame.size = static_cast<std::uint16_t>(8 + name.size() + 1);
    auto* output = WriteU16(frame.bytes.data(), frame.size);
    *output++ = main_to_client::mentoring;
    *output++ = alternate ? 2 : 0;
    output = WriteU32(output, requesterId);
    std::copy(name.begin(), name.end(), output);
    return frame;
}

} // namespace protocol
} // namespace mainsvrt
