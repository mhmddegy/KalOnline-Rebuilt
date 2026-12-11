#pragma once
#include "mainsvrt/world/PlayerModifiers.h"
#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace mainsvrt {
namespace skill_reset {
constexpr std::size_t slotCount=84;
constexpr std::uint16_t bulkScroll=661,primaryScroll=362,alternateScroll=502;
}
enum class SkillResetPassive {
    None,KnightPhysical,ArcherPhysical,ArcherHit,Resting,AbsoluteAndPercent31,
    Fixed80Internal31,Fixed20Internal31,Mage12,Mage13,Mage14,
    ArcherBlocking,KnightBlocking,Vitality
};
// Typed raw callback channels; property31 and Mage auxiliary consumers retain
// their recovered identity rather than invented game feature names.
struct SkillResetPassiveProjection {
    PlayerModifierExternalChannels external;
    std::int32_t blocking=0,restingRank=0;
    std::array<std::int32_t,3> mageChannels{};
};
bool ProjectSkillResetPassive(SkillResetPassive passive,std::int32_t rank,std::uint8_t characterClass,
    std::int32_t savedHealth,SkillResetPassiveProjection& result) noexcept;
void AddSkillResetProjection(PlayerModifierExternalChannels& target,const PlayerModifierExternalChannels& delta,bool add) noexcept;
void AddSkillResetProjection(SkillResetPassiveProjection& target,const SkillResetPassiveProjection& delta,bool add) noexcept;
struct CharacterProfile;
class CSkillDefinitions;
SkillResetPassiveProjection ProjectRegisteredSkillPassives(const CharacterProfile& profile) noexcept;
struct SkillResetPrototype {
    std::uint8_t characterClass=0,index=0;
    SkillResetPassive passive=SkillResetPassive::None;
    std::array<std::uint8_t,2> dependents{};
    std::uint8_t dependentCount=0;
    bool specialtyFourDependency=false,mageCore=false;
};
// Recovered152 registrations, not the config prerequisite relation.
const SkillResetPrototype* FindSkillResetPrototype(std::uint8_t characterClass,std::uint8_t index) noexcept;
struct SkillResetSlot {bool present=false;std::int32_t rank=0,redistribute=0;};
struct SkillResetState {
    std::uint8_t characterClass=0;
    std::uint32_t specialty=0;
    std::int32_t level=0,points=0;
    std::array<SkillResetSlot,skill_reset::slotCount> slots{};
    bool mageCorePrototype=true;
};
SkillResetState CaptureSkillResetState(const CharacterProfile& profile,const CSkillDefinitions& definitions);
enum class SkillResetKind {Bulk,Individual,SpecialtyChange};
enum class SkillResetStatus {Ready,Quiet,UnsupportedClass,UnsupportedSpecialtyFour,MissingMageCore,UnsupportedPrototype};
enum class SkillResetEventKind {
    PassiveUpdate,Points,AssignRank,ResetNotice,PersistReset,GrantNotice,PersistLearn,
    AutomaticLearn,AutomaticUpgrade,OccupationLevelDiagnostic
};
struct SkillResetEvent {
    SkillResetEventKind kind=SkillResetEventKind::ResetNotice;
    std::uint8_t index=0;
    SkillResetPassive passive=SkillResetPassive::None;
    std::int32_t oldRank=0,rank=0,points=0;
    bool present=false,forced=false,initialApply=false;
};
struct SkillResetPlan {
    SkillResetStatus status=SkillResetStatus::Quiet;
    // AutomaticLearn/Upgrade are ordered commands for the existing progression
    // owner. This state is after explicit resets, before those commands execute.
    SkillResetState explicitState;
    std::vector<SkillResetEvent> events;
};
std::int32_t SkillResetBaseline(std::uint8_t characterClass,std::uint8_t index) noexcept;
bool CanRequestIndividualSkillReset(const SkillResetState& state,std::uint8_t index) noexcept;
SkillResetPlan PlanSkillReset(const SkillResetState& state,SkillResetKind kind,std::uint8_t index=0);
SkillResetPlan PlanQuestOccupation(const SkillResetState& state);
SkillResetPlan PlanQuestRedistribution(const SkillResetState& state);
} // namespace mainsvrt
