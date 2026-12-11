#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/NormalAttack.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include <cstdio>

namespace {
bool Check(bool value,const char* message){if(!value)std::fprintf(stderr,"Archer passive: %s\n",message);return value;}
}
bool RunArcherPhysicalPassiveTests(){
    using namespace mainsvrt;
    CharacterProfile player;player.characterClass=2;player.properties.level=2;player.properties.strength=60;player.properties.dexterity=5;
    player.weapon.hit=1000;player.weapon.minimumAttack=100;player.weapon.maximumAttack=87;
    auto stats=player.PhysicalAttack();
    if(!Check(stats.hit==1016&&stats.minimumAttack==121&&stats.maximumAttack==120,"neutral bow fields retain min>=max without a clamp"))return false;
    player.skills={{2,0}};stats=player.PhysicalAttack();
    if(!Check(stats.hit==1016&&stats.minimumAttack==121&&stats.maximumAttack==120,"present zero rank adds neither attack nor hit"))return false;
    player.skills={{2,1}};stats=player.PhysicalAttack();
    if(!Check(stats.hit==1016&&stats.minimumAttack==121&&stats.maximumAttack==121,"rank1 adds maximum1 and minimum0"))return false;
    player.skills={{2,4},{3,1},{2,2}};stats=player.PhysicalAttack();const auto bare=player.UnequippedPhysicalAttack();
    if(!Check(stats.hit==1016&&stats.minimumAttack==122&&stats.maximumAttack==122&&bare.minimumAttack==22&&bare.maximumAttack==35,
        "final duplicate rank2 contributes min1/max2 once, without a hit modifier"))return false;
    NormalAttackInput input{1000,0,1000,2,2,stats.hit,0,stats.minimumAttack,stats.maximumAttack,0,0,150};NormalAttackResult result{};unsigned draws=0;
    if(!Check(ResolveNormalAttack(input,[&]{return draws++?99u:0u;},result)&&result.hpLoss==122&&result.nextAction==2000&&draws==2,
        "actual ordinary fixed122 damage consumes hit and fatal draws, not a UI-only bonus"))return false;
    player.skills={{2,255}};const auto snapshot=protocol::EncodeCharacterPropertySnapshot(player);
    if(!Check(protocol::ReadU16(snapshot.data()+21)==1016&&protocol::ReadU16(snapshot.data()+36)==248&&protocol::ReadU16(snapshot.data()+38)==375,
        "loaded rank255 retains asymmetric bonuses in full property words"))return false;
    player.characterClass=1;stats=player.PhysicalAttack();
    if(!Check(stats.hit==1016&&stats.minimumAttack==121&&stats.maximumAttack==120,"class1/index2 does not borrow archer passive"))return false;
    player.characterClass=2;player.skills={{5,1}};
    if(!Check(player.PhysicalAttack().hit==1018,"concentration rank1 adds two hit"))return false;
    player.skills={{5,1},{5,3}};
    if(!Check(player.PhysicalAttack().hit==1022,"last registered concentration rank contributes once"))return false;
    if(!Check(CSkillDefinitions::ProgressionFor(2,5,false)==CSkillDefinitions::Progression::Generic&&
        CSkillDefinitions::ProgressionFor(2,5,true)==CSkillDefinitions::Progression::Generic&&
        CSkillDefinitions::SpendsPoint(2,5,1,1)&&CSkillDefinitions::SpendsPoint(2,5,1,2),
        "concentration has generic paid learning and upgrades"))return false;
    player.characterClass=0;player.skills={{2,2}};stats=player.PhysicalAttack();
    return Check(stats.hit==1017&&stats.minimumAttack==123&&stats.maximumAttack==122,"existing knight same-index passive remains distinct")&&
        Check(CSkillDefinitions::ProgressionFor(2,2,false)==CSkillDefinitions::Progression::Generic&&CSkillDefinitions::ProgressionFor(2,2,true)==CSkillDefinitions::Progression::Generic&&
            CSkillDefinitions::SpendsPoint(2,2,1,1)&&CSkillDefinitions::SpendsPoint(2,2,1,2)&&CSkillDefinitions::SpendsPoint(2,2,8,1),"configured generic progression is paid across specialties");
}
