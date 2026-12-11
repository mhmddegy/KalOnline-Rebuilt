#include "mainsvrt/world/GuildRegistry.h"
#include "mainsvrt/protocol/GuildPackets.h"
#include "mainsvrt/net/ClientHandshake.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace {
using namespace mainsvrt;
using Bytes=std::vector<std::uint8_t>;
bool Check(bool value,const char* message)
{
    if (!value) std::fprintf(stderr,"Guild invitation: %s\n",message);
    return value;
}
GuildMemberSnapshot Member(std::uint32_t id,const char* name,std::uint8_t rank)
{
    GuildMemberSnapshot member;member.playerId=id;member.name=name;member.rank=rank;member.connectTell=1;
    return member;
}
GuildSnapshot Fixture()
{
    GuildSnapshot guild;guild.id=8371;guild.name="FixtureGuild";guild.date=123;
    guild.titles={{"Leader","Deputy","Cent","Ten","Member","Temp"}};
    guild.permissions={{1,2,4,8,16}};guild.members={Member(8371,"GuildEntryA",1)};
    return guild;
}
bool AdmissionAndCapacity()
{
    for (std::uint8_t rank=0;rank<=7;++rank) {
        auto fixture=Fixture();fixture.members[0].rank=rank;
        GuildRegistry registry;
        if (registry.Install(fixture).status!=GuildInstallStatus::Installed) return false;
        const auto context=registry.InspectInvitation(8371,8371);
        const bool expected=rank==1 || rank==2; //Permission bit0, not PID==GID or combat role.
        if (!Check(context.guildFound && context.memberFound && context.permitted==expected &&
            !context.capacityReached && !context.inviterSessionId && context.guildName=="FixtureGuild",
            "rank1 always permits; ranks2..6 read permissionbit0, other ranks deny")) return false;
    }
    auto fixture=Fixture();
    for (std::uint32_t i=0;i<9;++i) fixture.members.push_back(Member(9000+i,"Temp",6));
    fixture.members.push_back(Member(9999,"Regular",5));
    GuildRegistry nine;
    if (nine.Install(fixture).status!=GuildInstallStatus::Installed ||
        nine.Associate(8371,8371,101,2).status!=GuildAssociationStatus::Associated) return false;
    if (!Check(!nine.InspectInvitation(8371,8371).capacityReached &&
        nine.InspectInvitation(8371,8371).inviterSessionId==101,
        "capacity counts only rank6, including offline members")) return false;
    fixture.members.push_back(Member(9010,"Temp",6));
    GuildRegistry ten;
    if (ten.Install(fixture).status!=GuildInstallStatus::Installed) return false;
    if (!Check(ten.InspectInvitation(8371,8371).capacityReached &&
        !ten.InspectInvitation(999,8371).guildFound && !ten.InspectInvitation(8371,42).memberFound,
        "ten temporary members is full; missing guild and member are distinct")) return false;
    const auto added=ten.AddInvitedMember(8371,123,102,"Added",2,0);
    return Check(added.status==GuildMemberAddStatus::Added && ten.InspectInvitation(8371,8371).capacityReached,
        "Data reply insertion has no invented repeat capacity check or request token");
}
bool AddLiveLeaveAndCache()
{
    GuildRegistry registry;
    if (registry.Install(Fixture()).status!=GuildInstallStatus::Installed ||
        registry.Associate(8371,8371,101,2).status!=GuildAssociationStatus::Associated) return false;
    const auto added=registry.AddInvitedMember(8371,8372,102,"GuildJoinB",2,65535);
    if (!Check(added.status==GuildMemberAddStatus::Added &&
        added.association.status==GuildAssociationStatus::Associated &&
        added.association.presentation.guildId==8371 && added.association.presentation.memberRank==6 &&
        added.association.presentation.title=="Temp" && added.association.presentation.metadata==123 &&
        !added.association.presentation.showNames && added.association.connectTell &&
        added.recipients==std::vector<std::uint32_t>({101,102}) &&
        added.association.info.members.size()==2 && added.association.info.members[1].rank==6 &&
        added.association.info.members[1].onlineLevel==2 && !added.association.info.contribution &&
        !registry.IdleDeadline(8371),
        "rank6 live association keeps guild/combat roles separate and broadcasts30 to joiner+leader")) return false;
    if (!Check(registry.AddInvitedMember(8371,8372,103,"Other",3,0).status==GuildMemberAddStatus::DuplicateMember &&
        registry.AddInvitedMember(9999,44,104,"Other",3,0).status==GuildMemberAddStatus::MissingGuild,
        "duplicate reply and missing guild do not replace live member")) return false;
    const auto firstLeave=registry.Leave(8371,8371,101,100);
    const auto secondLeave=registry.Leave(8371,8372,102,200);
    if (!Check(firstLeave.left && firstLeave.recipients==std::vector<std::uint32_t>{102} && secondLeave.left &&
        registry.IdleDeadline(8371)==600200 && !registry.SelectLoad(8371,300).loadId,
        "ordinary logout retains membership and cached selection refreshes idle deadline")) return false;
    const auto reload=registry.Associate(8371,8372,103,2);
    return Check(reload.status==GuildAssociationStatus::Associated && reload.info.members.size()==2 &&
        reload.info.members[0].onlineLevel==0 && reload.info.members[1].onlineLevel==2 &&
        reload.info.members[1].rank==6 && reload.joinRecipients.empty() && !registry.IdleDeadline(8371),
        "actual cached association retains offline master and online temporary member");
}
bool RecipientOrderingAndConnectTell()
{
    auto fixture=Fixture();fixture.members[0].connectTell=0;
    fixture.members.push_back(Member(20,"Other",5));fixture.members[1].connectTell=0;
    GuildRegistry registry;
    if (registry.Install(fixture).status!=GuildInstallStatus::Installed ||
        registry.Associate(8371,8371,101,2).status!=GuildAssociationStatus::Associated ||
        registry.Associate(8371,20,120,3).status!=GuildAssociationStatus::Associated) return false;
    const auto result=registry.AddInvitedMember(8371,0x80000001u,130,"New",4,7);
    return Check(result.status==GuildMemberAddStatus::Added &&
        result.recipients==std::vector<std::uint32_t>({130,120,101}) &&
        result.association.info.members.front().playerId==0x80000001u &&
        result.association.info.members[1].onlineLevel==0 && result.association.info.members[2].onlineLevel==0,
        "signed-PID order broadcasts30 to all online owners independently of ConnectTell presentation");
}
bool LiteralPacketsAndDecoders()
{
    using namespace mainsvrt::protocol;
    const Bytes acknowledgment{16,0,94,0,27,'G','u','i','l','d','J','o','i','n','B',0};
    const Bytes invitation{25,0,94,14,0xb3,0x20,0,0,0xb3,0x20,0,0,'F','i','x','t','u','r','e','G','u','i','l','d',0};
    const Bytes declined{16,0,94,0,28,'G','u','i','l','d','J','o','i','n','B',0};
    const Bytes added{17,0,94,0,30,'G','u','i','l','d','J','o','i','n','B',0,2};
    const Bytes databaseError{11,0,94,0,6,'A',0,0xfe,0xff,0xff,0xff};
    if (!Check(EncodeGuildInvitationAcknowledgment("GuildJoinB")==acknowledgment &&
        EncodeGuildInvitation(8371,8371,"FixtureGuild")==invitation &&
        EncodeGuildInvitationDeclined("GuildJoinB")==declined &&
        EncodeGuildMemberAdded("GuildJoinB",2)==added &&
        EncodeGuildInvitationDatabaseError("A",-2)==databaseError &&
        EncodeGuildInvitationTargetBlocked()==Bytes({4,0,95,11}) &&
        EncodeGuildInvitationRequest(19,8372,8371)==std::array<std::uint8_t,15>{{15,0,40,19,0,0,0,0xb4,0x20,0,0,0xb3,0x20,0,0}} &&
        EncodeGuildMemberWrite(8371,8372)==std::array<std::uint8_t,11>{{11,0,43,0xb3,0x20,0,0,0xb4,0x20,0,0}},
        "literal Original14/27/28/30, full errorDWORD, target95/11, Data40 and43")) return false;
    std::array<std::uint8_t,9> encoded{{0xb3,0x20,0,0,0xb4,0x20,0,0,255}};
    for (auto& value:encoded) value=CClientHandshake::EncodeByte(7,value);
    GuildInvitationAnswer answer;answer.guildId=11;answer.inviterId=12;answer.accepted=0;
    if (!Check(!DecodeGuildInvitationAnswer(7,encoded.data(),8,answer) && answer.guildId==11 &&
        DecodeGuildInvitationAnswer(7,encoded.data(),encoded.size(),answer) &&
        answer.guildId==8371 && answer.inviterId==8372 && answer.accepted==255,
        "row-encoded ddb answer, nonzero byte consent and atomic truncated decoder")) return false;
    const std::uint8_t reply[]{15,0,10,19,0,0,0,0xb3,0x20,0,0,0xfe,0xff,0xff,0xff};
    GuildInvitationReply decoded;decoded.actorId=77;
    return Check(!DecodeGuildInvitationReply(reply,14,decoded) && decoded.actorId==77 &&
        DecodeGuildInvitationReply(reply,sizeof reply,decoded) && decoded.actorId==19 &&
        decoded.guildId==8371 && decoded.error==-2,
        "Data10 resolves runtimeID and retains all signed errorDWORD bits");
}
bool CommandToken()
{
    using namespace mainsvrt::protocol;
    const std::string input="/ginvite GuildJoinB";
    std::string target="unchanged";
    const auto parse=[&](const std::string& text,const std::string& configured) {
        return DecodeGuildMemberCommand(reinterpret_cast<const std::uint8_t*>(text.data()),text.size(),configured,target);
    };
    if (!Check(parse(input,"/ginvite") && target=="GuildJoinB" &&
        !parse(input,"ginvite") && !parse(input,"/GINVITE") &&
        parse("/ginvite  B","/ginvite") && target==" B" &&
        parse("/ginvite","/ginvite") && target.empty(),
        "configured903 compares exact first ASCII-space token, keeps slash and raw remaining suffix")) return false;
    return Check(!parse("/y B","/y") && !parse("/s B","/s") &&
        !parse("ginvite B","ginvite") && !parse(input,"/ginvite GuildJoinB"),
        "earlier shout/yell literal routes and slash entry remain owned by normal chat dispatcher");
}
}

bool RunGuildInvitationTests()
{
    return AdmissionAndCapacity() && AddLiveLeaveAndCache() && RecipientOrderingAndConnectTell() &&
        LiteralPacketsAndDecoders() && CommandToken();
}
