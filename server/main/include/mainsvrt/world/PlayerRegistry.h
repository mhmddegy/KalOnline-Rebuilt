#pragma once

#include <cstddef>
#include <functional>
#include <list>
#include <memory>

namespace mainsvrt {
struct CharacterProfile;

// The caller serializes registry operations with player load/delete/census operations.
// Registry residency is distinct from name/PID lookup and spatial membership.
class CPlayerRegistry {
public:
    void Register(const std::shared_ptr<CharacterProfile>& profile);
    void MarkDeleted(CharacterProfile& profile) noexcept;
    void Visit(const std::function<void(const CharacterProfile&)>& visitor);
    void VisitMutable(const std::function<void(CharacterProfile&)>& visitor);
    void RemoveDeleted();
    void Clear() noexcept;
    std::size_t Size() const noexcept;

private:
    void ActivatePending() noexcept;
    std::list<std::shared_ptr<CharacterProfile>> pending_;
    std::list<std::shared_ptr<CharacterProfile>> active_;
};
} // namespace mainsvrt
