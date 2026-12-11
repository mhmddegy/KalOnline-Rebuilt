#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/NormalAttack.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/LittleEndian.h"

#include <cstdio>

namespace {
bool Check(bool value, const char* description)
{
    if (!value) std::fprintf(stderr, "Knight physical passive: %s\n", description);
    return value;
}
}

bool RunKnightPhysicalPassiveTests()
{
    using namespace mainsvrt;
    CharacterProfile player;
    player.properties.level = 2;
    player.properties.strength = 60;
    player.properties.dexterity = 5;
    player.weapon.hit = 1000;
    player.weapon.minimumAttack = -1;
    player.weapon.maximumAttack = -13;
    auto stats = player.PhysicalAttack();
    if (!Check(stats.hit == 1016 && stats.minimumAttack == 20 && stats.maximumAttack == 20,
               "unchanged neutral sword without learned slot")) return false;
    player.skills = {{2, 0}};
    stats = player.PhysicalAttack();
    if (!Check(stats.hit == 1016 && stats.minimumAttack == 21 && stats.maximumAttack == 21,
               "original present-rank0 equipped values differ from absence")) return false;
    player.skills = {{2, 4}, {3, 1}, {2, 2}};
    stats = player.PhysicalAttack();
    const auto bare = player.UnequippedPhysicalAttack();
    if (!Check(stats.hit == 1017 && stats.minimumAttack == 22 && stats.maximumAttack == 22 &&
               bare.hit == 17 && bare.minimumAttack == 23 && bare.maximumAttack == 35,
               "original duplicate-last rank2 affects equipment and unequipped load notices once")) return false;

    // Exercise the ordinary combat consumer with the stats produced by the loaded
    // profile, so a UI-only reconstruction cannot pass this acceptance.
    const NormalAttackInput attack{1000, 0, 1000, 2, 2, stats.hit, 0,
        stats.minimumAttack, stats.maximumAttack, 0, 0, 100};
    NormalAttackResult result{};
    unsigned draws = 0;
    const auto random = [&] { return draws++ ? 99u : 0u; };
    if (!Check(ResolveNormalAttack(attack, random, result) && result.hpLoss == 22 &&
               result.nextAction == 2000 && draws == 2,
               "normal physical hit consumes the passive's fixed22 and preserves draw/clock ownership")) return false;
    player.skills = {{2, 255}};
    const auto snapshot = protocol::EncodeCharacterPropertySnapshot(player);
    if (!Check(protocol::ReadU16(snapshot.data() + 21) == 1143 &&
               protocol::ReadU16(snapshot.data() + 36) == 148 &&
               protocol::ReadU16(snapshot.data() + 38) == 148,
               "original persisted rank255 property words retain full byte rank")) return false;
    player.characterClass = 1;
    stats = player.PhysicalAttack();
    if (!Check(stats.hit == 1016 && stats.minimumAttack == 20 && stats.maximumAttack == 20,
               "another class's index2 is not this passive")) return false;
    // Class 0 and 2 share the original index-12 template and three rank gates.
    for (const int cls : {0, 2}) {
        if (!Check(CSkillDefinitions::ProgressionFor(cls,12,false) == CSkillDefinitions::Progression::Generic &&
                   CSkillDefinitions::ProgressionFor(cls,12,true) == CSkillDefinitions::Progression::FatalPassive,
                   "fatal passive learn and specialized upgrade rules")) return false;
    }
    const int ranks[] = {1, 4, 5, 9, 10, 14};
    const int levels[] = {11, 14, 34, 38, 47, 51};
    for (unsigned i=0; i<6; ++i) {
        if (!Check(!CSkillDefinitions::MeetsFatalPassiveUpgradeLevel(levels[i]-1,ranks[i]) &&
                   CSkillDefinitions::MeetsFatalPassiveUpgradeLevel(levels[i],ranks[i]),
                   "fatal passive strict level boundaries")) return false;
    }
    if (!Check(!CSkillDefinitions::MeetsFatalPassiveUpgradeLevel(255,0) &&
               !CSkillDefinitions::MeetsFatalPassiveUpgradeLevel(255,15),
               "fatal passive rejects ranks outside original gate")) return false;
    player.characterClass = 0;
    player.skills = {{12, 12}};
    if (!Check(player.SkillInternal31(false)==12 && player.SkillInternal31(true)==10,
               "fatal passive projects full power and capped probability into combat")) return false;
    NormalAttackInput fatalAttack{1000, 0, 1000, 11, 11, 1000, 0, 100, 100, 0, 0, 1000};
    fatalAttack.forcedHit = true;
    fatalAttack.fatalChance = player.SkillInternal31(true);
    fatalAttack.fatalPower = player.SkillInternal31(false);
    NormalAttackResult fatalResult{};
    if (!Check(ResolveNormalAttack(fatalAttack, [] { return 0u; }, fatalResult) &&
               fatalResult.fatal && fatalResult.hpLoss > 100,
               "learned fatal channels affect normal attack damage")) return false;
    return Check(CSkillDefinitions::ProgressionFor(0,2,false) == CSkillDefinitions::Progression::Generic &&
                 CSkillDefinitions::ProgressionFor(0,2,true) == CSkillDefinitions::Progression::Generic &&
                 CSkillDefinitions::SpendsPoint(0,2,1,1) && CSkillDefinitions::SpendsPoint(0,2,1,2),
                 "normal generic level/max gates and paid learn/upgrade remain owned by progression");
}
