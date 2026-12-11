#include "mainsvrt/world/PartyExperience.h"
#include "mainsvrt/world/CharacterExperience.h"
#include "mainsvrt/protocol/PartyPackets.h"
#include "mainsvrt/protocol/LittleEndian.h"

#include <cstdio>
#include <limits>

bool RunPartyExperienceTests()
{
    if (!mainsvrt::IsInPartyMonsterRange(1000, 1000, 1640, 360) ||
        !mainsvrt::IsInPartyMonsterRange(1640, 360, 1000, 1000) ||
        mainsvrt::IsInPartyMonsterRange(1000, 1000, 1641, 360) ||
        mainsvrt::IsInPartyMonsterRange(1000, 1000, 1640, 359)) return false;
    using namespace mainsvrt;
    if (ApplySoloMonsterExperienceBonuses(30,false,0)!=30 ||
        ApplySoloMonsterExperienceBonuses(30,false,2)!=39 ||
        ApplySoloMonsterExperienceBonuses(30,true,2)!=69 ||
        ApplySoloMonsterExperienceBonuses(30,false,3)!=39 ||
        ApplySoloMonsterExperienceBonuses(30,false,0x8000000002ULL)!=42 ||
        ApplySoloMonsterExperienceBonuses(1,false,2)!=1) return false;
    const PartyExperienceMember pair[]={{2,true,0},{2,true,0}};
    const auto ordinary=DistributePartyExperience(50,2,pair,2,false);
    if(ordinary.shares[0]!=27||ordinary.shares[1]!=27||ordinary.total!=54||ordinary.awards[0]!=27)return false;
    const PartyExperienceMember unequal[]={{2,true,0},{4,true,0}};
    const auto weighted=DistributePartyExperience(60,4,unequal,2,false);
    if(weighted.shares[0]!=22||weighted.shares[1]!=44||weighted.total!=66)return false;
    const PartyExperienceMember gap[]={{2,true,0},{25,true,0}};
    const auto reduced=DistributePartyExperience(300,25,gap,2,false);
    if(reduced.shares[0]!=6||reduced.shares[1]!=277||reduced.total!=283)return false;
    const PartyExperienceMember overGap[]={{2,true,0},{31,true,0}};
    const auto excluded=DistributePartyExperience(300,31,overGap,2,false);
    if(excluded.shares[0]||excluded.shares[1]!=281||excluded.total!=281)return false;
    const PartyExperienceMember one[]={{2,true,0},{25,false,0}};
    if(DistributePartyExperience(50,25,one,2,false).shares[0]!=15||
       AdjustPartyMonsterExperience(50,2,25)!=0)return false;
    const PartyExperienceMember bonus[]={{2,true,0x8000000002ULL},{2,true,0}};
    const auto boosted=DistributePartyExperience(50,2,bonus,2,true);
    if(boosted.awards[0]!=64||boosted.awards[1]!=54||boosted.total!=54)return false;
    const PartyExperienceMember solo[]={{2,true,0}};
    if(DistributePartyExperience((std::numeric_limits<std::int32_t>::max)(),2,solo,1,true).awards[0]!=2147483646||
       MonsterExperienceShare(2147483647,1,1)!=(std::numeric_limits<std::int32_t>::min)()||
       MonsterExperienceShare(50,0xffffffffu,0xffffffffu)!=50||
       DistributePartyExperience(-1,2,solo,1,false).total!=-1)return false;
    const auto packet=protocol::EncodePartyMemberLevel(0x12345678u,0x89abcdefu);
    if(packet[0]!=12||packet[2]!=85||protocol::ReadU32(packet.data()+3)!=0x12345678u||
       packet[7]!=protocol::main_to_client::party::memberProperty::level||
       protocol::ReadU32(packet.data()+8)!=0x89abcdefu)return false;
    std::puts("PASS party EXP weights, eligibility, signed arithmetic and full-DWORD level codec");
    return true;
}
