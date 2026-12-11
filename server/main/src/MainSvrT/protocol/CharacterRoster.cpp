#include "mainsvrt/protocol/CharacterRoster.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/peers/ClientSessionMessages.h"
#include "mainsvrt/protocol/CharacterNames.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <algorithm>
#include <cstring>
#include <limits>

namespace mainsvrt {
namespace protocol {
namespace {

constexpr std::size_t mutationResultSize = 8;
constexpr std::size_t characterIdSize = sizeof(std::uint32_t);
constexpr std::size_t deletedNameLimit = 24;
constexpr std::size_t deletedRowSuffixSize = 3; // Level, class, and days left.
constexpr std::size_t minimumDeletedRowSize = characterIdSize + 1 + deletedRowSuffixSize;
constexpr std::uint8_t billingTypeMask = 0x30;

} // namespace

std::uint16_t EncodeClientRoster(const DbCharacterRoster& roster, std::uint8_t authType, std::uint32_t expiration,
                                 std::uint8_t* packet, std::size_t capacity)
{
    const std::size_t headerSize = roster.deleted ? 4 : 9;
    const auto limit = (std::min)(capacity, std::size_t{(std::numeric_limits<std::uint16_t>::max)()});
    if (!packet || limit < headerSize || roster.size > limit - headerSize || (roster.size && !roster.records)) {
        return 0;
    }

    const auto size = static_cast<std::uint16_t>(headerSize + roster.size);
    auto* out = WriteU16(packet, size);
    *out++ = roster.deleted ? main_to_client::deletedCharacterList : main_to_client::characterList;
    if (!roster.deleted) {
        *out++ = authType;
        out = WriteU32(out, expiration);
    }
    *out++ = roster.count;
    if (roster.size) {
        std::copy_n(roster.records, roster.size, out);
    }
    return size;
}

std::array<std::uint8_t, 8> EncodeBillingInfo(std::uint8_t authType, std::uint32_t expiration)
{
    std::array<std::uint8_t, 8> packet{8, 0, main_to_client::billingInfo,
                                       static_cast<std::uint8_t>(authType & billingTypeMask)};
    WriteU32(packet.data() + 4, expiration);
    return packet;
}

CharacterCreationRead DecodeCharacterCreation(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                                              int country, CharacterCreationRequest& request)
{
    const auto limit = (std::min)(size, request.name.size());
    for (std::size_t i = 0; i < limit; ++i) {
        const auto byte = CClientHandshake::DecodeByte(row, data[i]);
        request.name[i] = static_cast<char>(byte);
        if (byte) {
            continue;
        }
        if (!IsValidLocalizedName(request.name.data(), i, country)) {
            return CharacterCreationRead::InvalidName;
        }
        if (size - (i + 1) < characterCreationFieldsSize) {
            return CharacterCreationRead::Truncated;
        }
        const auto* fields = data + i + 1;
        request.characterClass = CClientHandshake::DecodeByte(row, *fields++);
        for (auto& allocation : request.allocations) {
            allocation = CClientHandshake::DecodeByte(row, *fields++);
        }
        request.face = CClientHandshake::DecodeByte(row, *fields++);
        request.hair = CClientHandshake::DecodeByte(row, *fields);
        return CharacterCreationRead::Ready;
    }
    return CharacterCreationRead::InvalidName;
}

std::uint16_t EncodeCharacterCreation(std::uint32_t sessionId, std::uint32_t accountId,
                                      const CharacterCreationRequest& request, CharacterCreationFrame& packet)
{
    const auto end = std::find(request.name.begin(), request.name.end(), '\0');
    if (!sessionId || !accountId || end == request.name.begin() || end == request.name.end()) {
        return 0;
    }

    const auto nameSize = static_cast<std::size_t>(end - request.name.begin()) + 1;
    const auto size = static_cast<std::uint16_t>(3 + 8 + nameSize + characterCreationFieldsSize);
    auto* out = WriteU16(packet.data(), size);
    *out++ = main_to_db::createCharacter;
    out = WriteU32(out, sessionId);
    out = std::copy_n(request.name.begin(), nameSize, out);
    out = WriteU32(out, accountId);
    *out++ = request.characterClass;
    out = std::copy(request.allocations.begin(), request.allocations.end(), out);
    *out++ = request.face;
    *out = request.hair;
    return size;
}

bool DecodeCharacterCreationResult(const std::vector<std::uint8_t>& packet, CharacterCreationResult& result)
{
    constexpr std::size_t failureSize = 8;
    constexpr std::size_t successSize = 13;
    if (packet.size() < failureSize || ReadU16(packet.data()) != packet.size() ||
        packet[2] != db_to_main::characterCreationResult) {
        return false;
    }
    const auto outcome = packet[7];
    const bool created = outcome == character_creation_result::created;
    if (packet.size() != (created ? successSize : failureSize)) {
        return false;
    }
    const auto id = created ? ReadU32(packet.data() + failureSize) : 0;
    if (created && !id) {
        return false;
    }
    result = {ReadU32(packet.data() + 3), outcome, id, created ? packet.back() : std::uint8_t{0}};
    return true;
}

RosterMutationRequest EncodeRosterMutation(RosterMutation operation, std::uint32_t sessionId,
                                           std::uint32_t accountId, std::uint32_t characterId)
{
    const bool deleting = operation == RosterMutation::Delete;
    RosterMutationRequest request{};
    auto* out = WriteU16(request.data(), static_cast<std::uint16_t>(request.size()));
    *out++ = deleting ? main_to_db::deleteCharacter : main_to_db::restoreCharacter;
    out = WriteU32(out, deleting ? characterId : sessionId);
    out = WriteU32(out, accountId);
    WriteU32(out, deleting ? sessionId : characterId);
    return request;
}

bool DecodeRosterMutationResult(const std::vector<std::uint8_t>& frame, RosterMutationResult& result)
{
    if (frame.size() != mutationResultSize || ReadU16(frame.data()) != mutationResultSize) {
        return false;
    }

    RosterMutation operation;
    switch (frame[2]) {
    case db_to_main::deleteCharacter:
        operation = RosterMutation::Delete;
        break;
    case db_to_main::restoreCharacter:
        operation = RosterMutation::Restore;
        break;
    default:
        return false;
    }
    result = {ReadU32(frame.data() + 3), operation, frame[7]};
    return true;
}

bool DecodeDeletedCharacterIds(const std::uint8_t* data, std::size_t size, std::uint8_t count,
                               DeletedCharacterIds& ids)
{
    if (count > ids.size() || (count != 0 && !data)) {
        return false;
    }

    DeletedCharacterIds decoded{};
    for (std::size_t row = 0; row < count; ++row) {
        if (size < minimumDeletedRowSize) {
            return false;
        }
        const auto characterId = ReadU32(data);
        if (characterId == 0) {
            return false;
        }

        const auto* name = data + characterIdSize;
        const auto nameSearchSize = (std::min)(size - characterIdSize - deletedRowSuffixSize, deletedNameLimit + 1);
        const auto* nameEnd = static_cast<const std::uint8_t*>(std::memchr(name, 0, nameSearchSize));
        if (!nameEnd) {
            return false;
        }
        const auto rowSize = static_cast<std::size_t>(nameEnd - data) + 1 + deletedRowSuffixSize;
        decoded[row] = characterId;
        data += rowSize;
        size -= rowSize;
    }
    if (size != 0) {
        return false;
    }
    ids = decoded;
    return true;
}

} // namespace protocol
} // namespace mainsvrt
