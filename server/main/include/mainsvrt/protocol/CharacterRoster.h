#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mainsvrt {

struct DbCharacterRoster;

namespace protocol {

namespace character_creation_result {
constexpr std::uint8_t created = 1;
}

namespace character_delete_result {
constexpr std::uint8_t deleted = 1;
constexpr std::uint8_t mentoringCleanup = 2;
constexpr std::uint8_t restricted = 3;
}

namespace character_restore_result {
constexpr std::uint8_t restored = 0;
constexpr std::uint8_t notFound = 2;
}

std::uint16_t EncodeClientRoster(const DbCharacterRoster& roster, std::uint8_t authType, std::uint32_t expiration,
                                 std::uint8_t* packet, std::size_t capacity);
std::array<std::uint8_t, 8> EncodeBillingInfo(std::uint8_t authType, std::uint32_t expiration);

constexpr std::size_t characterCreationNameCapacity = 15;
constexpr std::size_t characterCreationAllocationCount = 5;
constexpr std::size_t characterCreationFieldsSize = 3 + characterCreationAllocationCount;

struct CharacterCreationRequest {
    std::array<char, characterCreationNameCapacity> name;
    std::uint8_t characterClass;
    std::array<std::uint8_t, characterCreationAllocationCount> allocations;
    std::uint8_t face;
    std::uint8_t hair;
};

enum class CharacterCreationRead { Ready, InvalidName, Truncated };

struct CharacterCreationResult {
    std::uint32_t sessionId;
    std::uint8_t outcome;
    std::uint32_t characterId;
    std::uint8_t characterClass;
};

using CharacterCreationFrame = std::array<std::uint8_t, 3 + 8 + characterCreationNameCapacity + characterCreationFieldsSize>;

CharacterCreationRead DecodeCharacterCreation(std::uint8_t row, const std::uint8_t* data, std::size_t size,
                                              int country, CharacterCreationRequest& request);
std::uint16_t EncodeCharacterCreation(std::uint32_t sessionId, std::uint32_t accountId,
                                      const CharacterCreationRequest& request, CharacterCreationFrame& packet);
bool DecodeCharacterCreationResult(const std::vector<std::uint8_t>& packet, CharacterCreationResult& result);

enum class RosterMutation { Delete, Restore };

struct RosterMutationResult {
    std::uint32_t sessionId;
    RosterMutation operation;
    std::uint8_t outcome;
};

using RosterMutationRequest = std::array<std::uint8_t, 15>;

RosterMutationRequest EncodeRosterMutation(RosterMutation operation, std::uint32_t sessionId,
                                           std::uint32_t accountId, std::uint32_t characterId);
bool DecodeRosterMutationResult(const std::vector<std::uint8_t>& frame, RosterMutationResult& result);

using DeletedCharacterIds = std::array<std::uint32_t, 5>;

bool DecodeDeletedCharacterIds(const std::uint8_t* data, std::size_t size, std::uint8_t count,
                               DeletedCharacterIds& ids);

} // namespace protocol
} // namespace mainsvrt
