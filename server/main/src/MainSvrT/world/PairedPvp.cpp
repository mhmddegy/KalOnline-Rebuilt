#include "mainsvrt/world/PairedPvp.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/PlayerDeath.h"

#include <algorithm>

namespace mainsvrt {
namespace {
std::int32_t DistanceComponent(std::int32_t first, std::int32_t second)
{
    const auto difference = static_cast<std::int32_t>(static_cast<std::uint32_t>(first) -
                                                     static_cast<std::uint32_t>(second));
    // Match DWORD subtraction/abs without signed-overflow undefined behavior.
    return difference < 0 ? static_cast<std::int32_t>(0u - static_cast<std::uint32_t>(difference)) : difference;
}
bool Unavailable(const PairedPvpParticipant& player)
{
    return !player.canAttack || (player.transient & 1u) || player.trading || (player.general & 0x90u);
}
}

PairedPvpAdmission EvaluatePairedPvp(const PairedPvpParticipant& sender, const PairedPvpParticipant& target)
{
    if (sender.actorId == target.actorId) return PairedPvpAdmission::Self;
    if (Unavailable(sender) || sender.hasPartner) return PairedPvpAdmission::SenderUnavailable;
    //4603F1/4605B1 repeat sender.hasPartner, rather than inspecting target's pointer.
    if (Unavailable(target)) return PairedPvpAdmission::TargetUnavailable;
    if ((std::max)(DistanceComponent(sender.x, target.x), DistanceComponent(sender.y, target.y)) > 160)
        return PairedPvpAdmission::TooFar;
    return PairedPvpAdmission::Ready;
}

PairedPvpVisit AdvancePairedPvp(std::uint32_t actorId, std::uint32_t partnerActorId,
    std::uint32_t identifier, std::uint32_t partnerIdentifier, bool partnerCanAttack,
    std::uint32_t& visits)
{
    if (!partnerCanAttack || identifier != partnerIdentifier) return PairedPvpVisit::PeerGone;
    if (visits >= 4) return ++visits >= 600 ? PairedPvpVisit::Expired : PairedPvpVisit::Quiet;
    //46086F is signed JGE; timer/count comparisons are unsigned.
    if (static_cast<std::int32_t>(actorId) < static_cast<std::int32_t>(partnerActorId))
        return PairedPvpVisit::Quiet;
    return ++visits >= 4 ? PairedPvpVisit::Started : PairedPvpVisit::Countdown;
}

void LinkPairedPvp(const std::shared_ptr<CharacterProfile>& answerer, std::uint32_t answererId,
    const std::shared_ptr<CharacterProfile>& requester, std::uint32_t requesterId, std::uint32_t identifier)
{
    answerer->generalState |= character_state::pairedPvp;
    answerer->pairedPvp.partner = requester;
    answerer->pairedPvp.partnerActorId = requesterId;
    requester->generalState |= character_state::pairedPvp;
    requester->pairedPvp.partner = answerer;
    requester->pairedPvp.partnerActorId = answererId;
    requester->pairedPvp.identifier = answerer->pairedPvp.identifier = identifier;
}

void UnlinkPairedPvp(CharacterProfile& player)
{
    player.pairedPvp = {};
    player.generalState &= ~character_state::pairedPvp;
}

bool MarkPairedPvpDefeat(CharacterProfile& victim, const CharacterProfile& attacker)
{
    if (!(victim.GeneralState() & character_state::pairedPvp)) return false;
    if (IsRecordedPairedOpponent(victim,attacker))
        victim.transientState |= character_transient_state::pairedPvpDefeat;
    else if (!(victim.magicState & 0x100u)) ++victim.properties.killed;
    return true;
}

bool IsRecordedPairedOpponent(const CharacterProfile& player, const CharacterProfile& other) noexcept
{
    return (player.GeneralState() & character_state::pairedPvp) && player.pairedPvp.partner.get() == &other;
}

bool HasMatchingPairedPvp(const CharacterProfile& player, const CharacterProfile& other) noexcept
{
    //46AE50 checks the two bits/identifiers, not pointers or the start counter.
    return (player.GeneralState() & character_state::pairedPvp) &&
        (other.GeneralState() & character_state::pairedPvp) &&
        player.pairedPvp.identifier == other.pairedPvp.identifier;
}
} // namespace mainsvrt
