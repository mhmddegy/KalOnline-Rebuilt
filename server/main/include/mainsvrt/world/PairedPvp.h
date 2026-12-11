#pragma once

#include <cstdint>
#include <memory>

namespace mainsvrt {
struct CharacterProfile;

// Original +5E8h/+5ECh/+5F0h. A participant owns its partner independently
// of socket/lookup/registry residency; explicit one-sided unlink breaks the cycle.
struct PairedPvpState {
    std::uint32_t identifier = 0;
    std::shared_ptr<CharacterProfile> partner;
    std::uint32_t partnerActorId = 0;
    std::uint32_t visits = 0;
    bool terminating = false; // Internal reentrancy guard; no wire state.
};

struct PairedPvpParticipant {
    std::uint32_t actorId = 0;
    std::uint32_t general = 0;
    std::uint32_t transient = 0;
    bool canAttack = false;
    bool trading = false;
    bool hasPartner = false;
    std::int32_t x = 0;
    std::int32_t y = 0;
};

enum class PairedPvpAdmission { Self, SenderUnavailable, TargetUnavailable, TooFar, Ready };
PairedPvpAdmission EvaluatePairedPvp(const PairedPvpParticipant& sender, const PairedPvpParticipant& target);

enum class PairedPvpVisit { Quiet, PeerGone, Countdown, Started, Expired };
PairedPvpVisit AdvancePairedPvp(std::uint32_t actorId, std::uint32_t partnerActorId,
    std::uint32_t identifier, std::uint32_t partnerIdentifier, bool partnerCanAttack,
    std::uint32_t& visits);

void LinkPairedPvp(const std::shared_ptr<CharacterProfile>& answerer, std::uint32_t answererId,
    const std::shared_ptr<CharacterProfile>& requester, std::uint32_t requesterId, std::uint32_t identifier);
void UnlinkPairedPvp(CharacterProfile& player);
//451530: recorded player partner suppresses Killed/PK penalties via transient16.
bool MarkPairedPvpDefeat(CharacterProfile& victim, const CharacterProfile& attacker);
bool IsRecordedPairedOpponent(const CharacterProfile& player, const CharacterProfile& other) noexcept;
bool HasMatchingPairedPvp(const CharacterProfile& player, const CharacterProfile& other) noexcept;
} // namespace mainsvrt
