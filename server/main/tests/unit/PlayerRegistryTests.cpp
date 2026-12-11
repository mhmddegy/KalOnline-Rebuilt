#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/PlayerRegistry.h"

#include <memory>
#include <vector>

bool RunPlayerRegistryTests()
{
    mainsvrt::CPlayerRegistry registry;
    auto first = std::make_shared<mainsvrt::CharacterProfile>();
    first->name = "SameExternalIdentity";
    first->properties.level = 2;
    std::weak_ptr<mainsvrt::CharacterProfile> firstLifetime = first;
    registry.Register(first);
    first.reset();
    if (firstLifetime.expired() || registry.Size() != 1) return false;
    std::vector<int> levels;
    registry.Visit([&](const mainsvrt::CharacterProfile& profile) { levels.push_back(profile.properties.level); });
    if (levels != std::vector<int>{2}) return false;

    auto retained = firstLifetime.lock();
    retained->properties.level = 3;
    registry.MarkDeleted(*retained);
    registry.MarkDeleted(*retained); // Repeated logical deletion must not duplicate/release the node.
    auto replacement = std::make_shared<mainsvrt::CharacterProfile>();
    replacement->name = retained->name;
    replacement->properties.level = 4;
    std::weak_ptr<mainsvrt::CharacterProfile> replacementLifetime = replacement;
    registry.Register(replacement);
    replacement.reset();
    retained.reset();
    levels.clear();
    registry.Visit([&](const mainsvrt::CharacterProfile& profile) { levels.push_back(profile.properties.level); });
    if (levels != std::vector<int>({3,4}) || registry.Size() != 2 || firstLifetime.expired()) return false;
    registry.RemoveDeleted();
    if (!firstLifetime.expired() || replacementLifetime.expired() || registry.Size() != 1) return false;
    auto caller = replacementLifetime.lock();
    auto pending = std::make_shared<mainsvrt::CharacterProfile>();
    std::weak_ptr<mainsvrt::CharacterProfile> pendingLifetime = pending;
    registry.Register(pending);
    registry.MarkDeleted(*pending);
    pending.reset();
    registry.RemoveDeleted();
    if (!pendingLifetime.expired() || replacementLifetime.expired() || registry.Size() != 1) return false;
    registry.Clear();
    if (registry.Size() || replacementLifetime.expired()) return false;
    caller.reset();
    return replacementLifetime.expired();
}
