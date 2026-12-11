#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace mainsvrt {
namespace protocol {

enum class MentoringMode : std::uint8_t { Invite = 0, Answer = 1, Consent = 2, Roster = 4, Prompt = 5 };
enum class MentoringAuthAction : std::uint8_t { Answer = 0, Invite = 1, Cancel = 3, CharacterDeleted = 4 };
enum class MentoringResult : std::uint8_t {
    RequesterLevel = 10, CandidateLevel = 11, CandidateFull = 12, ConsentDeclined = 13, InvitationRefused = 14, ConsentRefused = 15
};

constexpr std::size_t mentoringNameCapacity = 17;
namespace mentoring_wire {
constexpr std::uint8_t insertReason = 41;
constexpr std::uint8_t balanceMode = 3;
}

struct MentoringRelation {
    std::uint8_t type = 0;
    std::string name;
    std::uint32_t characterId = 0;
    std::uint32_t accountId = 0;
    std::uint8_t characterClass = 0;
    std::uint8_t level = 0;
    bool online = false;
};

// The original orders by relationship type, inserting new rows before equals.
void InsertMentoringRelation(std::vector<MentoringRelation>& rows, MentoringRelation relation);
bool DecodeMentoringRelations(const std::uint8_t*& cursor, const std::uint8_t* end,
                              std::vector<MentoringRelation>& rows);
std::vector<std::uint8_t> EncodeMentoringRoster(const std::vector<MentoringRelation>& rows);
std::vector<std::uint8_t> EncodeMentoringAdd(std::uint32_t ownerId, const MentoringRelation& relation);
std::array<std::uint8_t, 12> EncodeMentoringBalance(std::uint32_t ownerId, std::uint32_t delta);
std::vector<std::uint8_t> EncodeMentoringNamedResult(std::uint8_t code, std::uint8_t value, const std::string& name);

struct MentoringRequest {
    MentoringMode mode = MentoringMode::Invite;
    std::uint32_t actorId = 0;
    std::uint8_t accepted = 0;
    bool alternatePrompt = false;
    std::array<char, mentoringNameCapacity> name{};
};

struct MentoringPromptFrame {
    std::array<std::uint8_t, 8 + mentoringNameCapacity> bytes{};
    std::uint16_t size = 0;
};

bool DecodeMentoringRequest(std::uint8_t row, const std::uint8_t* data, std::size_t size, MentoringRequest& request);
std::array<std::uint8_t, 17> EncodeMentoringAuthRequest(MentoringAuthAction action, std::uint32_t requesterId,
    std::uint32_t requesterAccount, std::uint32_t otherActorId);
std::array<std::uint8_t, 6> EncodeMentoringResult(MentoringResult result);
std::array<std::uint8_t, 5> EncodeEmptyMentoringRoster();
MentoringPromptFrame EncodeMentoringPrompt(bool alternate, std::uint32_t requesterId, const std::string& name);

} // namespace protocol
} // namespace mainsvrt
