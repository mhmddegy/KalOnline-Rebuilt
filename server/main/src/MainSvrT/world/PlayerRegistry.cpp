#include "mainsvrt/world/PlayerRegistry.h"
#include "mainsvrt/world/CharacterProfile.h"

#include <cassert>

namespace mainsvrt {
void CPlayerRegistry::Register(const std::shared_ptr<CharacterProfile>& profile)
{
    assert(profile && !profile->deleting);
    pending_.push_back(profile);
}

void CPlayerRegistry::MarkDeleted(CharacterProfile& profile) noexcept
{
    profile.deleting = true;
}

void CPlayerRegistry::ActivatePending() noexcept
{
    // Original438C40 splices pending into the tail without acquiring new references.
    active_.splice(active_.end(), pending_);
}

void CPlayerRegistry::Visit(const std::function<void(const CharacterProfile&)>& visitor)
{
    ActivatePending();
    for (const auto& profile : active_) visitor(*profile);
}

void CPlayerRegistry::VisitMutable(const std::function<void(CharacterProfile&)>& visitor)
{
    ActivatePending();
    for (const auto& profile : active_) visitor(*profile);
}

void CPlayerRegistry::RemoveDeleted()
{
    ActivatePending();
    active_.remove_if([](const std::shared_ptr<CharacterProfile>& profile) { return profile->deleting; });
}

void CPlayerRegistry::Clear() noexcept
{
    active_.clear();
    pending_.clear();
}

std::size_t CPlayerRegistry::Size() const noexcept
{
    return active_.size() + pending_.size();
}
} // namespace mainsvrt
