#include "mainsvrt/world/GuildRegistry.h"
#include "mainsvrt/protocol/GuildPackets.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/ChatPackets.h"
#include "mainsvrt/protocol/MentoringPackets.h"
#include "mainsvrt/world/CharacterExperience.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

namespace {
using namespace mainsvrt;
using namespace mainsvrt::protocol;
using Bytes=std::vector<std::uint8_t>;

bool Check(bool value,const char* description)
{
    if(!value)std::fprintf(stderr,"Guild entry model: %s\n",description);
    return value;
}
Bytes Trailer()
{
    // Independent normal Data4 trailer literal, not encoded by the decoder.
    // Member PID2 precedes PID1 deliberately; rank6 contributes no guild points.
    return {
        1,0,0,0,'G',0,123,0,0,0,0,0,0,0,'H','i',0,
        'L',0,'S',0,'C',0,'T',0,'R',0,'N',0,
        3,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,
        0,0,0,0,2,
        2,0,0,0,'B',0,7,0,6,0,5,0,0,0,
        1,0,0,0,'A',0,120,0,1,1,9,0,0,0,
        0
    };
}
bool Decode(GuildSnapshot& snapshot)
{
    const auto bytes=Trailer();const auto* cursor=bytes.data();
    GuildLoadTrailer decoded;
    if(DecodeGuildTrailer(cursor,bytes.data()+bytes.size(),decoded)!=GuildDecodeStatus::Complete ||
       cursor!=bytes.data()+bytes.size() || !decoded.hasSnapshot || decoded.id!=1)return false;
    snapshot=decoded.snapshot;return true;
}
bool LiteralTrailerAndPackets()
{
    GuildSnapshot snapshot;
    if(!Decode(snapshot))return false;
    if(!Check(snapshot.id==1 && snapshot.name=="G" && snapshot.todayMessage=="Hi" &&
        snapshot.date==123 && snapshot.experience==0 && snapshot.members.size()==2 &&
        snapshot.members[0].playerId==2 && snapshot.members[1].contribution==120 &&
        snapshot.members[1].rank==1 && snapshot.members[1].connectTell==1 &&
        snapshot.members[1].date==9,"variable trailer fields and source member order"))return false;
    GuildRegistry registry;
    if(registry.Install(snapshot).status!=GuildInstallStatus::Installed)return false;
    const auto associated=registry.Associate(1,1,101,2);
    if(!Check(associated.status==GuildAssociationStatus::Associated &&
        associated.presentation.memberRank==1 && !associated.presentation.showNames &&
        associated.presentation.metadata==123 && associated.connectTell &&
        associated.info.members[0].playerId==1 && associated.info.members[0].onlineLevel==2 &&
        associated.info.members[1].playerId==2 && associated.info.members[1].onlineLevel==0,
        "association projects rank independently and orders members by PID"))return false;
    const Bytes info{31,0,94,6,1,0,0,0,'G',0,'L',0,'S',0,'C',0,'T',0,'R',0,'N',0,
        2,'A',0,1,2,'B',0,6,0};
    const Bytes status{21,0,94,8,1,0x80,0x4f,0x12,0,0,0,0,0,0,0,0,0,123,0,0,0};
    const Bytes permissions{24,0,94,7,3,0,0,0,1,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0};
    return Check(EncodeGuildInfo(associated.info)==info && EncodeGuildStatus(associated.info)==status &&
        EncodeGuildPermissions(snapshot.permissions)==permissions &&
        EncodeGuildError(main_to_client::guild_message::Error::NoGuild)==Bytes({5,0,94,0,1}) &&
        EncodeGuildError(main_to_client::guild_message::Error::NotLeader)==Bytes({5,0,94,0,22}) &&
        EncodeGuildTodayMessage("Hi")==Bytes({8,0,94,0,5,'H','i',0}) &&
        EncodeGuildJoined("A",2)==Bytes({8,0,94,0,2,'A',0,2}) &&
        EncodeGuildLeft("A")==Bytes({7,0,94,0,3,'A',0}),
        "literal complete94 info/status/permissions/error/message/join/leave packets");
}

bool AtomicTrailerBoundaries()
{
    const auto bytes=Trailer();
    for(std::size_t size=0;size<bytes.size();++size){
        const auto* cursor=bytes.data();GuildLoadTrailer prior;prior.id=77;prior.hasSnapshot=true;prior.snapshot.name="Keep";
        if(DecodeGuildTrailer(cursor,bytes.data()+size,prior)!=GuildDecodeStatus::Malformed ||
           cursor!=bytes.data() || prior.id!=77 || prior.snapshot.name!="Keep")return Check(false,"truncated trailer changed cursor/result");
    }
    // The combat/general role lies before this cursor, outside guild ownership.
    // A nonzero role byte must not be mistaken for the guild member rank or GID.
    const Bytes cached{255,0,0,0,0,99};const auto* cursor=cached.data()+1;
    GuildLoadTrailer result;result.id=77;result.hasSnapshot=true;
    if(!Check(DecodeGuildTrailer(cursor,cached.data()+cached.size(),result)==GuildDecodeStatus::Complete &&
        cursor==cached.data()+5 && !result.id && !result.hasSnapshot && cached.front()==255 &&
        *cursor==99,"cached DWORD0 consumes four bytes only; role/suffix untouched"))return false;
    auto longName=bytes;
    longName.erase(longName.begin()+4,longName.begin()+6);
    longName.insert(longName.begin()+4,18,'X');longName[21]=0;
    cursor=longName.data();result.id=77;
    if(DecodeGuildTrailer(cursor,longName.data()+longName.size(),result)!=GuildDecodeStatus::Malformed ||
       cursor!=longName.data() || result.id!=77)return Check(false,"object-storage name bound");
    auto alliance=bytes;alliance.back()=1;cursor=alliance.data();
    if(DecodeGuildTrailer(cursor,alliance.data()+alliance.size(),result)!=GuildDecodeStatus::Malformed ||
       cursor!=alliance.data() || result.id!=77)return Check(false,"alliance detail with no saved alliance is malformed");
    cursor=bytes.data();
    return Check(DecodeGuildTrailer(cursor,bytes.data()+bytes.size(),result,GuildLoadSource::Castle)==GuildDecodeStatus::UnsupportedCastle &&
        cursor==bytes.data() && result.id==77,"castle source must be explicit unsupported");
}

bool CacheLoginAndLeave()
{
    GuildSnapshot snapshot;if(!Decode(snapshot))return false;
    GuildRegistry registry;
    const auto cold=registry.SelectLoad(1,100);
    if(!Check(cold.loadId==1 && cold.allianceDetails && !registry.SelectLoad(0,100).loadId,
        "cold request includes detail and guildless request omits it"))return false;
    if(registry.Install(snapshot).status!=GuildInstallStatus::Installed)return false;
    if(!Check(!registry.SelectLoad(1,200).loadId &&
        registry.Associate(2,1,101,2).status==GuildAssociationStatus::MissingGuild &&
        registry.Associate(1,9,101,2).status==GuildAssociationStatus::MissingMember,
        "cached load skips snapshot; absent keys/member are separate results"))return false;
    if(registry.Associate(1,1,101,2).status!=GuildAssociationStatus::Associated ||
       registry.Associate(1,2,202,3).status!=GuildAssociationStatus::Associated)return false;
    GuildInfo info;if(!registry.GetInfo(1,info))return false;
    if(!Check(info.members[0].onlineLevel==2 && info.members[1].onlineLevel==0 &&
        registry.Associate(1,1,303,4).status==GuildAssociationStatus::AlreadyOnlineUnresolved &&
        registry.Leave(1,1,999,300).sessionMismatch,"ConnectTell projection and explicit duplicate/stale session scope"))return false;
    if(!Check(registry.UpdateLevel(1,1,101,4) && !registry.UpdateLevel(1,1,999,9) &&
        registry.GetInfo(1,info) && info.members[0].onlineLevel==4,
        "live level projection belongs to the matching online session"))return false;
    std::array<std::int32_t,5> permissions{};
    if(!Check(registry.ReadPermissions(1,1,permissions)==GuildPermissionResult::Allowed &&
        permissions==snapshot.permissions && registry.ReadPermissions(1,2,permissions)==GuildPermissionResult::NotLeader &&
        registry.ReadPermissions(2,1,permissions)==GuildPermissionResult::NoGuild,
        "read-only permissions use PID==GID rather than member/combat role"))return false;
    const auto leave=registry.Leave(1,1,101,400);
    if(!Check(leave.left && leave.connectTell && leave.recipients==std::vector<std::uint32_t>{202} &&
        !registry.IdleDeadline(1),"departing sender's ConnectTell controls recipients, not recipient preference"))return false;
    const auto last=registry.Leave(1,2,202,500);
    if(!Check(last.left && last.recipients.empty() && registry.IdleDeadline(1)==600500 &&
        registry.Expire(600500).empty(),"last leave sets600000ms deadline; equality does not expire"))return false;
    registry.SelectLoad(1,600000);
    if(!Check(registry.IdleDeadline(1)==1200000 && registry.Expire(600501).empty(),
        "cached request extends an existing idle deadline"))return false;
    const auto relogin=registry.Associate(1,1,404,2);
    if(!Check(relogin.status==GuildAssociationStatus::Associated && !registry.IdleDeadline(1) &&
        registry.Expire(1200001).empty(),"relogin reuses persistent snapshot and clears expiry"))return false;
    registry.Leave(1,1,404,1300000);
    if(!Check(registry.Expire(1900000).empty() &&
        registry.Expire(1900001)==std::vector<std::uint32_t>{1} && !registry.Contains(1),
        "strict unsigned expiry removes only idle guild ownership"))return false;
    GuildRegistry wrap;
    if(wrap.Install(snapshot).status!=GuildInstallStatus::Installed ||
       wrap.Associate(1,1,101,2).status!=GuildAssociationStatus::Associated)return false;
    wrap.Leave(1,1,101,0xfffffff0u);
    return Check(wrap.IdleDeadline(1)==599984u &&
        wrap.Expire(0xfffffff1u)==std::vector<std::uint32_t>{1},
        "expiry preserves DWORD addition and literal unsigned comparison at tick wrap");
}

bool DuplicateSortAndPresentation()
{
    GuildSnapshot snapshot;if(!Decode(snapshot))return false;
    auto duplicate=snapshot.members[1];duplicate.name="Wrong";duplicate.contribution=500;
    snapshot.members.push_back(duplicate);
    GuildMemberSnapshot negative;negative.playerId=0x80000001u;negative.name="Negative";negative.rank=6;
    snapshot.members.push_back(negative);snapshot.experience=2400000;
    GuildRegistry registry;
    const auto installed=registry.Install(snapshot);
    if(!Check(installed.status==GuildInstallStatus::Installed &&
        installed.duplicateMemberIds==std::vector<std::uint32_t>{1},"first duplicate PID preserved with reportable ID"))return false;
    GuildInfo info;if(!registry.GetInfo(1,info))return false;
    if(!Check(info.members.size()==3 && info.members[0].playerId==0x80000001u &&
        info.members[1].name=="A" && info.contribution==1200000 && info.level==2,
        "signed PID sort and no duplicate/rank6 contribution"))return false;
    const auto leader=registry.Associate(1,1,101,2);
    const auto temporary=registry.Associate(1,2,202,2);
    if(!Check(leader.presentation.showNames && leader.presentation.title=="L" &&
        leader.presentation.guildName=="G" && !temporary.presentation.showNames &&
        temporary.presentation.memberRank==6 && temporary.presentation.title=="N",
        "guild level2 displays regular rank names; temporary rank hides them"))return false;
    auto replaced=snapshot;replaced.name="Replacement";
    if(!Check(registry.Install(replaced).status==GuildInstallStatus::AlreadyCached &&
        registry.GetInfo(1,info) && info.name=="G","duplicate guild snapshot cannot replace cached ownership"))return false;
    snapshot.id=2;
    return Check(registry.Install(snapshot,false,GuildLoadSource::Castle).status==GuildInstallStatus::UnsupportedCastle &&
        !registry.Contains(2),"unsupported dependencies never install partial guild state");
}

bool AllianceOwnershipAndWire()
{
    auto bytes=Trailer();
    constexpr std::size_t allianceIdOffset=4+2+4+4+3+12+20;
    bytes[allianceIdOffset]=1;
    bytes.back()=1;
    const Bytes rows{3,200,0,0,0,1,0,0,0,'G',0,'A',0,2,0,0,0,'H',0,'B',0,3,0,0,0,'I',0,'C',0};
    bytes.insert(bytes.end(),rows.begin(),rows.end());
    const auto* cursor=bytes.data();
    GuildLoadTrailer trailer;
    if(!Check(DecodeGuildTrailer(cursor,bytes.data()+bytes.size(),trailer)==GuildDecodeStatus::Complete &&
        cursor==bytes.data()+bytes.size() && trailer.snapshot.allianceId==1 &&
        trailer.snapshot.alliance.expiration==200 && trailer.snapshot.alliance.guilds.size()==3 &&
        trailer.snapshot.alliance.guilds[1].guildId==2,"separate detail/count and persisted descriptor order"))return false;
    const auto last=bytes.size()-1;
    for(std::size_t end=last-rows.size()+2;end<bytes.size();++end){
        cursor=bytes.data();GuildLoadTrailer prior;prior.id=99;
        if(!Check(DecodeGuildTrailer(cursor,bytes.data()+end,prior)==GuildDecodeStatus::Malformed &&
            cursor==bytes.data() && prior.id==99,"alliance tail rejects truncation atomically"))return false;
    }
    auto empty=Trailer();empty[allianceIdOffset]=1;empty.back()=1;empty.push_back(0);
    cursor=empty.data();GuildLoadTrailer noRows;
    if(!Check(DecodeGuildTrailer(cursor,empty.data()+empty.size(),noRows)==GuildDecodeStatus::Complete &&
        cursor==empty.data()+empty.size() && noRows.snapshot.alliance.guilds.empty(),"missing alliance row consumes two bytes"))return false;

    GuildRegistry registry;
    auto head=trailer.snapshot;
    head.members.resize(1);head.members[0]={1,"A",0,1,0,0};
    if(registry.Install(head,false,GuildLoadSource::Character,100).status!=GuildInstallStatus::Installed ||
       registry.Associate(1,1,101,2).status!=GuildAssociationStatus::Associated)return false;
    const auto expected=Bytes{33,0,94,17,200,0,0,0,3,1,0,0,0,'G',0,'A',0,3,0,0,0,'I',0,'C',0,
        2,0,0,0,'H',0,'B',0};
    const auto* alliance=registry.GetAlliance(1);
    if(!Check(alliance && EncodeGuildAlliance(*alliance)==expected && !registry.SelectLoad(1,100).loadId &&
        registry.SelectLoad(2,100).loadId==2 && !registry.SelectLoad(2,100).allianceDetails &&
        registry.SelectLoad(4,100).allianceDetails,"head-first reversed followers and independent cold alliance cache"))return false;
    auto peer=noRows.snapshot;
    peer.id=2;peer.members={{2,"B",0,1,0,0}};
    if(registry.Install(peer).status!=GuildInstallStatus::Installed || registry.GetAlliance(2)!=alliance ||
       registry.Associate(2,2,202,2).status!=GuildAssociationStatus::Associated)return false;
    auto unrelated=peer;
    unrelated.id=4;unrelated.members={{4,"D",0,1,0,0}};
    if(registry.Install(unrelated).status!=GuildInstallStatus::Installed || registry.GetAlliance(4) ||
       registry.Associate(4,4,404,2).status!=GuildAssociationStatus::Associated)return false;
    if(!Check(registry.ChatRecipients(1,1,101,true)==std::vector<std::uint32_t>{101,202} &&
        registry.ChatRecipients(1,1,101)==std::vector<std::uint32_t>{101} &&
        registry.ChatRecipients(1,1,998,true).empty() && registry.ChatRecipients(4,4,404,true).empty() &&
        registry.RenameMember(2,2,"B2") && registry.RenameGuild(2,2,"H2")==std::vector<std::uint32_t>{202} &&
        alliance->guilds.back().guildName=="H2" && alliance->guilds.back().founderName=="B2",
        "live alliance ownership, guild-only roster, and founder/guild projections"))return false;
    if(!registry.ExpireAlliances(200).empty())return false;
    const auto expired=registry.ExpireAlliances(201);
    if(!Check(expired.size()==1 && expired[0].id==1 && expired[0].recipients==std::vector<std::uint32_t>{101,202} &&
        registry.ChatRecipients(1,1,101,true).empty() && registry.ChatRecipients(1,1,101)==std::vector<std::uint32_t>{101} &&
        !registry.GetAlliance(2) && registry.SelectLoad(3,100).allianceDetails,"strict expiration removes only alliance ownership"))return false;
    GuildRegistry stale;
    const auto initial=stale.Install(head,false,GuildLoadSource::Character,200);
    if(!Check(initial.status==GuildInstallStatus::Installed && initial.expiredAllianceId==1 && !stale.GetAlliance(1) &&
        EncodeGuildAllianceDelete(1)==std::array<std::uint8_t,7>{{7,0,26,1,0,0,0}} &&
        EncodeGuildAllianceExpired()==std::array<std::uint8_t,5>{{5,0,94,0,67}},"cold equality deletes with exact wire packets"))return false;

    Bytes chat{'~','h','i',0};
    for(auto& byte:chat)byte=CClientHandshake::EncodeByte(19,byte);
    ChatMessage message;
    const Bytes expectedChat{9,0,60,'A',0,'~','h','i',0};
    if(DecodeChat(19,chat.data(),chat.size(),message)!=ChatRoute::Alliance)return false;
    const auto frame=EncodeChat("A",message);
    return Check(Bytes(frame.bytes.begin(),frame.bytes.begin()+frame.size)==expectedChat,"alliance prefix stays on S2C60 text");
}

bool ContributionAndLevelArithmetic()
{
    GuildSnapshot snapshot;if(!Decode(snapshot))return false;
    snapshot.members.resize(1);snapshot.members[0].playerId=1;snapshot.members[0].rank=1;
    snapshot.members[0].contribution=1;snapshot.experience=1;
    GuildRegistry novice;
    if(novice.Install(snapshot,true).status!=GuildInstallStatus::Installed)return false;
    GuildInfo info;if(!novice.GetInfo(1,info) || info.level!=2)return Check(false,"novice thresholds use1exp/10000points");
    snapshot.members.clear();snapshot.experience=16000000;
    for(std::uint32_t i=1;i<=4;++i){GuildMemberSnapshot member;member.playerId=i;member.name="A";member.rank=1;member.contribution=i==4?5000:65535;snapshot.members.push_back(member);}
    GuildRegistry clamp;
    if(clamp.Install(snapshot).status!=GuildInstallStatus::Installed || !clamp.GetInfo(1,info) ||
       info.contribution!=2000000000 || info.level!=4)return Check(false,"signed comparison clamps positive candidate above2b");
    snapshot.members.back().contribution=65535;
    GuildRegistry wrapping;
    if(wrapping.Install(snapshot).status!=GuildInstallStatus::Installed || !wrapping.GetInfo(1,info))return false;
    return Check(static_cast<std::uint32_t>(info.contribution)==2621400000u && info.level==1,
        "DWORD addition wraps before signed2b clamp; negative aggregate is not widened saturation");
}

bool TodayMessageOwnershipAndWire()
{
    using Status = GuildTodayMessageStatus;
    constexpr std::uint32_t guildId = 0x01020304u;
    GuildSnapshot snapshot;
    snapshot.id = guildId;
    snapshot.name = "Fixture";
    snapshot.todayMessage = "Before";
    snapshot.permissions = {{4, 0, 0, 0, 0}};
    snapshot.members = {{9, "Leader", 0, 1, 0, 0}, {1, "Editor", 0, 2, 0, 0},
        {0x80000002u, "Reader", 0, 6, 0, 0}, {17, "Offline", 0, 2, 1, 0}};
    GuildRegistry registry;
    if (registry.Install(snapshot).status != GuildInstallStatus::Installed ||
        registry.Associate(guildId, 9, 101, 2).status != GuildAssociationStatus::Associated ||
        registry.Associate(guildId, 1, 202, 2).status != GuildAssociationStatus::Associated ||
        registry.Associate(guildId, 0x80000002u, 303, 2).status != GuildAssociationStatus::Associated) return false;
    GuildInfo before;
    if (!Check(registry.UpdateTodayMessage(0, 1, 202, "New", true).status == Status::MissingGuild &&
        registry.UpdateTodayMessage(guildId, 1, 999, "New", true).status == Status::MissingMember &&
        registry.UpdateTodayMessage(guildId, 0x80000002u, 303, "", false).status == Status::NotPermitted &&
        registry.UpdateTodayMessage(guildId, 9, 101, "", false).status == Status::InvalidText &&
        registry.GetInfo(guildId, before) && before.todayMessage == "Before", "validate guild, session, rank, then text")) return false;

    const std::string message = "Duty\nNow";
    const auto changed = registry.UpdateTodayMessage(guildId, 1, 202, message, true);
    GuildInfo after;
    if (!Check(changed.status == Status::Changed && changed.recipients == std::vector<std::uint32_t>{303, 202, 101} &&
        registry.GetInfo(guildId, after) && after.todayMessage == message, "delegated permission and signed online-only recipients")) return false;
    constexpr std::uint8_t row = 11;
    const auto encode = [&](const std::string& text) {
        Bytes wire;
        for (const auto byte : text) wire.push_back(CClientHandshake::EncodeByte(row, static_cast<std::uint8_t>(byte)));
        wire.push_back(CClientHandshake::EncodeByte(row, 0));
        return wire;
    };
    const auto input = encode(message);
    std::string decoded = "Unchanged";
    if (!Check(!DecodeGuildTodayMessage(row, input.data(), input.size()-1, decoded) && decoded == "Unchanged" &&
        DecodeGuildTodayMessage(row, input.data(), input.size(), decoded) && decoded == message &&
        IsValidGuildTodayMessage(decoded, 2) && !IsValidGuildTodayMessage("A\tB", 2) &&
        IsValidGuildTodayMessage("\xb0\xa1", 0) && IsValidGuildTodayMessage("\xb0\xa1", 1) &&
        !IsValidGuildTodayMessage("\xb0\xa1", 2) && !IsValidGuildTodayMessage("\xb0", 0),
        "decode bounded terminator and validate country-specific message bytes")) return false;

    GuildTodayMessageWrite dbPacket{};
    const Bytes expectedDb{16, 0, 49, 4, 3, 2, 1, 'D', 'u', 't', 'y', '\n', 'N', 'o', 'w', 0};
    const Bytes expectedClient{14, 0, 94, 0, 5, 'D', 'u', 't', 'y', '\n', 'N', 'o', 'w', 0};
    const auto maxText = std::string(180, 'A');
    const auto maxWire = encode(maxText);
    auto oversized = encode(maxText + 'A');
    return Check(EncodeGuildTodayMessageWrite(guildId, message, dbPacket) == expectedDb.size() &&
        std::equal(expectedDb.begin(), expectedDb.end(), dbPacket.begin()) &&
        EncodeGuildTodayMessage(message) == expectedClient && DecodeGuildTodayMessage(row, maxWire.data(), maxWire.size(), decoded) &&
        decoded == maxText && IsValidGuildTodayMessage(decoded, 2) &&
        !DecodeGuildTodayMessage(row, oversized.data(), oversized.size(), decoded) && decoded == maxText &&
        EncodeGuildTodayMessageWrite(guildId, maxText, dbPacket) == dbPacket.size(), "exact client and Data frames and maximum message size");
}

bool RankPermissionOwnershipAndWire()
{
    constexpr std::uint32_t guildId = 0x11223344u;
    const std::array<std::int32_t,5> values{{0x01020304, -2, 0, 4, (std::numeric_limits<std::int32_t>::min)()}};
    const std::array<std::uint8_t,27> expectedWrite{{27, 0, 51, 0x44, 0x33, 0x22, 0x11,
        4, 3, 2, 1, 0xfe, 0xff, 0xff, 0xff, 0, 0, 0, 0, 4, 0, 0, 0, 0, 0, 0, 0x80}};
    constexpr std::uint8_t row = 11;
    Bytes request;
    for (auto byte = expectedWrite.begin() + 7; byte != expectedWrite.end(); ++byte)
        request.push_back(CClientHandshake::EncodeByte(row, *byte));
    std::array<std::int32_t,5> decoded{};
    const auto initial = decoded;
    if (!Check(!DecodeGuildRankPermissions(row, request.data(), request.size() - 1, decoded) && decoded == initial &&
        DecodeGuildRankPermissions(row, request.data(), request.size(), decoded) && decoded == values &&
        EncodeGuildRankPermissionsWrite(guildId, decoded) == expectedWrite &&
        EncodeGuildRankPermissionsChanged() == std::array<std::uint8_t,5>{{5,0,94,0,47}},
        "decode five complete masks and preserve raw bits in the exact Data51 and success frames")) return false;

    GuildSnapshot snapshot;
    snapshot.id = guildId;
    snapshot.name = "Fixture";
    snapshot.members = {{guildId, "Owner", 0, 2, 0, 0}, {22, "RankOne", 0, 1, 0, 0}};
    GuildRegistry registry;
    if (registry.Install(snapshot).status != GuildInstallStatus::Installed ||
        registry.Associate(guildId, guildId, 101, 2).status != GuildAssociationStatus::Associated ||
        registry.Associate(guildId, 22, 202, 2).status != GuildAssociationStatus::Associated) return false;

    std::array<std::int32_t,5> readback{};
    return Check(registry.UpdateRankPermissions(guildId, guildId, 999, decoded) == GuildPermissionResult::NoGuild &&
        registry.UpdateRankPermissions(guildId, 22, 202, decoded) == GuildPermissionResult::NotLeader &&
        registry.ReadPermissions(guildId, guildId, readback) == GuildPermissionResult::Allowed && readback == snapshot.permissions &&
        registry.UpdateTodayMessage(guildId, guildId, 101, "Before", true).status == GuildTodayMessageStatus::NotPermitted &&
        registry.UpdateRankPermissions(guildId, guildId, 101, decoded) == GuildPermissionResult::Allowed &&
        registry.ReadPermissions(guildId, guildId, readback) == GuildPermissionResult::Allowed && readback == values &&
        registry.UpdateTodayMessage(guildId, guildId, 101, "After", true).status == GuildTodayMessageStatus::Changed,
        "authorize by current session and persistent owner, then expose the masks to readback and daily-message permission");
}

bool GuildTitleCommandOwnershipAndWire()
{
    GuildTitleCommand command;
    const auto decode = [&](const std::string& text) {
        return DecodeGuildTitleCommand(reinterpret_cast<const std::uint8_t*>(text.data()),text.size(),"/title",command);
    };
    if (!Check(decode("/title Deputy Lead2") && command.selector == "Deputy" && command.title == "Lead2" &&
        decode("/title Deputy  Lead2") && command.title == " Lead2" && !IsValidGuildTitle(command.title,1) &&
        decode("/title") && command.selector.empty() && command.title.empty() && !decode("/Title Deputy Lead2") &&
        IsValidGuildTitle(std::string(14,'A'),2) && !IsValidGuildTitle(std::string(15,'A'),2) &&
        IsValidGuildTitle("\xd7\xf9",1) && !IsValidGuildTitle("\xd7\xfa",1) && !IsValidGuildTitle("A_B",0),
        "exact command token and spacing, title length, and localized byte validation")) return false;

    constexpr std::uint32_t guildId = 0x11223344;
    GuildSnapshot snapshot;
    snapshot.id = guildId;
    snapshot.name = "Fixture";
    snapshot.experience = 2400000;
    snapshot.titles = {{"2", "Deputy", "Cent", "Ten", "Member", "Temp"}};
    snapshot.permissions[0] = 0x10;
    snapshot.permissions[4] = 0x04;
    snapshot.members = {{guildId, "Owner", 120, 1, 1, 0}, {22, "Editor", 0, 2, 0, 0}, {33, "Reader", 0, 6, 0, 0}};
    GuildRegistry registry;
    if (registry.Install(snapshot).status != GuildInstallStatus::Installed ||
        registry.Associate(guildId,guildId,101,2).status != GuildAssociationStatus::Associated ||
        registry.Associate(guildId,22,202,2).status != GuildAssociationStatus::Associated ||
        registry.Associate(guildId,33,303,2).status != GuildAssociationStatus::Associated) return false;

    using Status = GuildTitleChangeStatus;
    const std::string rankOne = "Captain", rankTwo = "Commander";
    const std::array<const std::string*,6> defaults{{&rankOne,&rankTwo}};
    if (!Check(registry.UpdateTitle(guildId,guildId,101,"unknown","",defaults).status == Status::InvalidTitle &&
        registry.UpdateTitle(guildId,33,303,"unknown","Name",defaults).status == Status::NotPermitted &&
        registry.UpdateTodayMessage(guildId,33,303,"Message allowed",true).status == GuildTodayMessageStatus::Changed &&
        registry.UpdateTitle(guildId,guildId,999,"Deputy","Name",defaults).status == Status::MissingMember &&
        registry.UpdateTitle(guildId,guildId,101,"deputy","Name",defaults).status == Status::UnknownRank &&
        registry.UpdateTitle(guildId,guildId,101,"2","Leader",defaults).rank == 1,
        "validate session and grant before rank lookup, and resolve labels in rank order")) return false;
    const auto changed = registry.UpdateTitle(guildId,22,202,"Commander","Lead2",defaults);
    GuildInfo info;
    if (!Check(changed.status == Status::Changed && changed.rank == 2 && changed.sightUpdate &&
        changed.recipients == std::vector<std::uint32_t>({202,303,101}) &&
        changed.affected == std::vector<std::uint32_t>({202}) && registry.GetInfo(guildId,info) &&
        info.titles[0] == "Leader" && info.titles[1] == "Lead2" && info.titles[2] == "Cent",
        "delegate text permission, ordered affected recipients, and one cached rank title")) return false;

    GuildTitleNotice notice{};
    GuildTitleWrite write{};
    const Bytes expectedNotice{12,0,94,0,46,2,'L','e','a','d','2',0};
    const Bytes expectedWrite{14,0,48,0x44,0x33,0x22,0x11,2,'L','e','a','d','2',0};
    return Check(EncodeGuildTitleNotice(2,"Lead2",notice) == expectedNotice.size() &&
        std::equal(expectedNotice.begin(),expectedNotice.end(),notice.begin()) &&
        EncodeGuildTitleWrite(guildId,2,"Lead2",write) == expectedWrite.size() &&
        std::equal(expectedWrite.begin(),expectedWrite.end(),write.begin()),"literal S2C94/0/46 and Data48 frames");
}
bool GuildCreationOwnershipAndWire()
{
    constexpr std::uint32_t founder = 0x11223344, actor = 0x01020304;
    GuildSnapshot snapshot;
    snapshot.id = founder;
    snapshot.name = "Trial";
    snapshot.titles = {{"Founder","Deputy","Cent","Ten","Member","Temp"}};
    snapshot.members = {{founder,"Leader",12,1,1,0},{22,"Second",10,6,1,0}};
    const std::vector<GuildCreationLink> links{{founder,101,30},{22,202,30}};
    GuildRegistry registry;
    if (!Check(!registry.Promote(snapshot,{{founder,101,30},{99,202,30}},false).promoted &&
        !registry.Contains(founder),"invalid participant leaves no partial permanent cache")) return false;
    const auto promoted = registry.Promote(snapshot,links,false);
    if (!Check(promoted.promoted && promoted.info.members.size() == 2 &&
        promoted.info.members[0].playerId == 22 && promoted.info.members[0].onlineLevel == 30 &&
        promoted.info.level == 1 && promoted.info.contribution == 120000 && promoted.info.date == 0 &&
        promoted.presentations.size() == 2 && promoted.presentations[0].memberRank == 1 &&
        promoted.presentations[1].memberRank == 6 && registry.HasName("Trial") && !registry.HasName("trial") &&
        !registry.Promote(snapshot,links,false).promoted,
        "all associations move into one permanent, name-indexed cache with founder-only contribution")) return false;

    const Bytes expectedCooldown{16,0,39,4,3,2,1,2,22,0,0,0,0x44,0x33,0x22,0x11};
    const Bytes expectedCheck{13,0,41,4,3,2,1,'T','r','i','a','l',0};
    const Bytes expectedCreate{13,0,42,0x44,0x33,0x22,0x11,'T','r','i','a','l',0};
    const Bytes cooled{15,0,9,4,3,2,1,22,0,0,0,0xFE,0xFF,0xFF,0xFF};
    const Bytes named{14,0,11,4,3,2,1,0,'T','r','i','a','l',0};
    GuildCreationCooldownReply cooldown;
    GuildCreationNameReply name;
    return Check(EncodeGuildCreationCooldown(actor,{founder,22}) == expectedCooldown &&
        EncodeGuildCreationNameRequest(actor,"Trial") == expectedCheck &&
        EncodeGuildCreationWrite(founder,"Trial") == expectedCreate &&
        DecodeGuildCreationCooldownReply(cooled.data(),cooled.size(),cooldown) && cooldown.actorId == actor &&
        cooldown.offenderId == 22 && cooldown.deadline == -2 &&
        DecodeGuildCreationNameReply(named.data(),named.size(),name) && name.actorId == actor && name.name == "Trial" &&
        !DecodeGuildCreationNameReply(named.data(),named.size()-1,name) &&
        EncodeGuildCreationAdmitted() == Bytes({5,0,94,0,14}) &&
        EncodeGuildCreationConsent("Second",1) == Bytes({13,0,94,0,17,'S','e','c','o','n','d',0,1}) &&
        EncodeGuildCreated("Trial") == Bytes({11,0,94,0,21,'T','r','i','a','l',0}),
        "literal creation Data39/41/42, D2M9/11 and private/broadcast client fields");
}
bool GuildDissolutionOwnershipAndWire()
{
    const auto decode = [](const std::string& text) {
        return IsGuildCommand(reinterpret_cast<const std::uint8_t*>(text.data()),text.size(),"/dissolve");
    };
    if (!Check(decode("/dissolve") && decode("/dissolve ignored tail") &&
        !decode("/Dissolve") && !decode("/dissolvex"),"dissolution requires the whole alias and ignores its tail")) return false;

    using Status = GuildDissolutionStatus;
    constexpr std::uint32_t guildId = 0x11223344, now = 1000000;
    GuildSnapshot snapshot;
    snapshot.id = guildId;
    snapshot.name = "Fixture";
    snapshot.experience = 2400000;
    snapshot.permissions = {{-1,0,0,0,0}};
    snapshot.members = {{guildId,"Owner",120,1,0,0},{22,"Editor",0,2,0,0},{33,"Offline",0,6,0,0}};
    GuildRegistry registry;
    if (registry.Install(snapshot).status != GuildInstallStatus::Installed ||
        registry.Associate(guildId,guildId,101,2).status != GuildAssociationStatus::Associated ||
        registry.Associate(guildId,22,202,2).status != GuildAssociationStatus::Associated) return false;
    GuildInfo info;
    if (!Check(registry.Dissolve(0,guildId,101,false,now).status == Status::MissingGuild &&
        registry.Dissolve(guildId,guildId,99,false,now).status == Status::MissingMember &&
        registry.Dissolve(guildId,22,202,true,now).status == Status::NotLeader &&
        registry.Dissolve(guildId,guildId,101,true,now).status == Status::CastleRestricted &&
        registry.GetInfo(guildId,info) && info.members.size() == 3,
        "dissolution requires the retained leader and leaves a protected guild unchanged")) return false;
    const auto dissolved = registry.Dissolve(guildId,guildId,101,false,now);
    constexpr auto expiry = now + guild_limits::idleMilliseconds;
    if (!Check(dissolved.status == Status::Dissolved &&
        dissolved.recipients == std::vector<std::uint32_t>({202,101}) &&
        registry.GetInfo(guildId,info) && info.members.empty() && info.contribution == 1200000 &&
        registry.IdleDeadline(guildId) == expiry &&
        registry.Associate(guildId,guildId,101,2).status == GuildAssociationStatus::MissingMember &&
        registry.Expire(expiry).empty() && registry.Expire(expiry+1) == std::vector<std::uint32_t>({guildId}),
        "dissolution clears live and offline membership, retains cached aggregate, and expires after strict deadline")) return false;

    snapshot.members[0].playerId = 55;
    if (!Check(registry.Install(snapshot).status == GuildInstallStatus::Installed &&
        registry.Associate(guildId,55,101,2).status == GuildAssociationStatus::Associated &&
        registry.Dissolve(guildId,55,101,false,now).status == Status::NotLeader,
        "inconsistent leadership cannot send a dissociation for a different guild")) return false;
    return Check(EncodeGuildDissolutionEvent(false) == std::array<std::uint8_t,5>{{5,0,94,0,43}} &&
        EncodeGuildDissolutionEvent(true) == std::array<std::uint8_t,5>{{5,0,94,0,44}} &&
        EncodeGuildDissolutionWrite(guildId,0x01020304) ==
            std::array<std::uint8_t,11>{{11,0,47,0x44,0x33,0x22,0x11,4,3,2,1}},
        "literal S2C dissolution notices and Data47 leader/cooldown bytes");
}
bool GuildRemovalOwnershipAndWire()
{
    std::string targetName;
    const auto decode = [&](const std::string& text) {
        return DecodeGuildMemberCommand(reinterpret_cast<const std::uint8_t*>(text.data()),text.size(),"/remove",targetName);
    };
    if (!Check(decode("/remove Donor") && targetName == "Donor" &&
        decode("/remove  Donor") && targetName == " Donor" && decode("/remove") && targetName.empty() &&
        !decode("/Remove Donor"),"removal preserves exact alias and untrimmed target")) return false;

    using Status = GuildRemovalStatus;
    constexpr std::uint32_t guildId = 0x11223344;
    GuildSnapshot snapshot;
    snapshot.id = guildId;
    snapshot.name = "Fixture";
    snapshot.experience = 2400000;
    snapshot.permissions = {{2,0,0,0,4}};
    snapshot.members = {{guildId,"Owner",118,1,0,0},{22,"Editor",1,2,0,0},{33,"Reader",0,6,0,0},{44,"Donor",1,5,0,0}};
    GuildRegistry registry;
    if (registry.Install(snapshot).status != GuildInstallStatus::Installed ||
        registry.Associate(guildId,guildId,101,2).status != GuildAssociationStatus::Associated ||
        registry.Associate(guildId,22,202,2).status != GuildAssociationStatus::Associated ||
        registry.Associate(guildId,33,303,2).status != GuildAssociationStatus::Associated) return false;
    if (!Check(registry.Remove(guildId,33,303,"Missing",false).status == Status::NotPermitted &&
        registry.Remove(guildId,22,777,"Reader",false).status == Status::MissingMember &&
        registry.Remove(guildId,22,202,"reader",false).status == Status::MissingTarget &&
        registry.Remove(guildId,22,202,"Owner",false).status == Status::LeaderProtected,
        "removal validates active operator, permission and exact name before leader protection")) return false;
    auto offline = registry.Remove(guildId,22,202,"Donor",false);
    GuildInfo info;
    if (!Check(offline.status == Status::Removed && offline.targetId == 44 && offline.targetSession == 0 &&
        !offline.lastLinked && offline.recipients == std::vector<std::uint32_t>({202,303,101}) &&
        offline.levelUpdates.size() == 3 && offline.levelUpdates[0].sightChanged &&
        !offline.levelUpdates[1].sightChanged && !offline.levelUpdates[2].showNames &&
        registry.GetInfo(guildId,info) && info.members.size() == 3 && info.level == 1 && info.contribution == 1190000,
        "offline removal adjusts ordinary contribution and reprojects only remaining actors")) return false;
    auto online = registry.Remove(guildId,22,202,"Reader",false);
    if (!Check(online.status == Status::Removed && online.targetSession == 303 && online.levelUpdates.empty() &&
        online.recipients == std::vector<std::uint32_t>({202,303,101}) &&
        registry.ChatRecipients(guildId,33,303).empty() &&
        registry.Associate(guildId,33,333,2).status == GuildAssociationStatus::MissingMember &&
        registry.Leave(guildId,guildId,101,1).left,"linked target gets the notice, then loses guild ownership")) return false;
    const auto last = registry.Remove(guildId,22,202,"Editor",false);
    return Check(last.status == Status::Removed && last.targetSession == 202 && last.lastLinked &&
        last.recipients == std::vector<std::uint32_t>({202}) && registry.IdleDeadline(guildId) == 0 &&
        EncodeGuildMemberRemoved("Donor") == Bytes({11,0,94,0,35,'D','o','n','o','r',0}) &&
        EncodeGuildRemovalResult() == Bytes({5,0,94,0,36}) &&
        EncodeGuildSecessionWrite(44,0x01020304) == std::array<std::uint8_t,11>{{11,0,45,44,0,0,0,4,3,2,1}},
        "last linked self-removal keeps cache deadline and writes exact notice, result and Data45 bytes");
}
bool GuildAppointmentOwnershipAndWire()
{
    GuildAppointmentCommand command;
    const auto decode = [&](const std::string& text) {
        return DecodeGuildAppointmentCommand(reinterpret_cast<const std::uint8_t*>(text.data()),text.size(),"/appoint",command);
    };
    if (!Check(decode("/appoint Target Deputy Alias") && command.targetName == "Target" && command.selector == "Deputy Alias" &&
        decode("/appoint") && command.targetName.empty() && command.selector.empty() &&
        decode("/appoint  Target 5") && command.targetName.empty() && command.selector == "Target 5" &&
        !decode("/Appoint Target 5"),"appointment preserves exact token case and single ASCII separators")) return false;

    using Status = GuildAppointmentStatus;
    constexpr std::uint32_t guildId = 0x11223344;
    constexpr std::uint32_t now = 1000000;
    GuildSnapshot snapshot;
    snapshot.id = guildId;
    snapshot.name = "Fixture";
    snapshot.experience = 2400000;
    snapshot.titles = {{"Leader","Deputy","Cent","Ten","Member","Temp"}};
    snapshot.permissions = {{8,0,0,0,4}};
    snapshot.members = {{guildId,"Owner",119,1,0,0},{22,"Editor",0,2,0,0},{33,"Reader",1,6,0,0}};
    GuildRegistry registry;
    if (registry.Install(snapshot).status != GuildInstallStatus::Installed ||
        registry.Associate(guildId,guildId,101,2).status != GuildAssociationStatus::Associated ||
        registry.Associate(guildId,22,202,2).status != GuildAssociationStatus::Associated ||
        registry.Associate(guildId,33,303,2).status != GuildAssociationStatus::Associated) return false;
    const std::string alias = "Deputy Alias";
    const std::array<const std::string*,6> defaults{{nullptr,&alias}};
    const auto ownerAppoints = [&](const std::string& target, const std::string& selector, std::uint32_t at) {
        return registry.Appoint(guildId,guildId,101,target,selector,defaults,at,false);
    };
    if (!Check(registry.Appoint(guildId,33,303,"Missing","Bad",defaults,now,false).status == Status::NotPermitted &&
        registry.Appoint(guildId,guildId,999,"Reader","5",defaults,now,false).status == Status::MissingMember &&
        ownerAppoints("reader","5",now).status == Status::MissingTarget &&
        ownerAppoints("Owner","Unknown",now).status == Status::LeaderProtected &&
        ownerAppoints("Reader","Unknown",now).status == Status::UnknownRank &&
        ownerAppoints("Reader","6",now).status == Status::UnchangedRank &&
        ownerAppoints("Reader","2",now).status == Status::RoleCapacity &&
        ownerAppoints("Reader","3",now).status == Status::RoleCapacity &&
        ownerAppoints("Reader","4",now).status == Status::RoleCapacity,
        "appointment checks active author, exact target name, protected rank, and officer quotas")) return false;
    const auto demoted = registry.Appoint(guildId,22,202,"Editor","Member",defaults,now,false);
    const auto promoted = ownerAppoints("Reader",alias,now);
    GuildInfo info;
    if (!Check(demoted.status == Status::Changed && demoted.rank == 5 && demoted.targetSession == 0 &&
        demoted.date == 0 && promoted.status == Status::Changed && promoted.rank == 2 &&
        promoted.targetId == 33 && promoted.targetSession == 303 && promoted.title == "Deputy" &&
        promoted.date == now + 604800 && promoted.recipients == std::vector<std::uint32_t>({202,303,101}) &&
        promoted.levelUpdates.size() == 3 && promoted.levelUpdates[0].sightChanged &&
        promoted.levelUpdates[1].sessionId == 303 && !promoted.levelUpdates[1].sightChanged &&
        registry.GetInfo(guildId,info) && info.level == 2 && info.contribution == 1200000,
        "level 1 demotion updates saved rank, promotion adds contribution before rank sight, and guild sends use member order")) return false;
    const auto reserved = ownerAppoints("Reader","Unknown",promoted.date - 1);
    const auto release = ownerAppoints("Reader","6",promoted.date);
    if (!Check(reserved.status == Status::Reserved && reserved.date == promoted.date &&
        release.status == Status::Changed && release.date == 0 && release.targetSession == 0 &&
        registry.GetInfo(guildId,info) && info.level == 1 && info.contribution == 1190000,
        "future date takes precedence, equality permits release, and rank 6 removes contribution")) return false;

    GuildRegistry capped;
    for (std::uint32_t id = 70; id != 80; ++id)
        snapshot.members.push_back({id,"Regular" + std::to_string(id),0,5,0,0});
    if (!Check(capped.Install(snapshot).status == GuildInstallStatus::Installed &&
        capped.Associate(guildId,guildId,101,2).status == GuildAssociationStatus::Associated &&
        capped.Appoint(guildId,guildId,101,"Reader","5",defaults,now,false).status == Status::RegularCapacity &&
        capped.Appoint(guildId,guildId,101,"Editor","5",defaults,now,false).status == Status::RegularCapacity &&
        capped.Appoint(guildId,guildId,101,"Editor","6",defaults,now,false).status == Status::Changed,
        "level-one capacity applies before a regular-to-regular change, and allows rank 6")) return false;

    return Check(EncodeGuildAppointmentNotice("Reader",2) == Bytes({13,0,94,0,42,'R','e','a','d','e','r',0,2}) &&
        EncodeGuildAppointmentReservation(0x01020304) == std::array<std::uint8_t,9>{{9,0,94,0,39,4,3,2,1}} &&
        EncodeGuildAppointmentWrite(guildId,2,0x01020304) ==
            std::array<std::uint8_t,12>{{12,0,46,0x44,0x33,0x22,0x11,2,4,3,2,1}},
        "literal S2C94 appointment and date, and Data46 target/rank/date frames");
}
bool GuildExperienceContribution()
{
    constexpr std::uint32_t guildId = 0x11223344;
    constexpr std::uint32_t donorId = 0xAABBCCDDu;
    using Status = GuildExperienceStatus;
    GuildSnapshot snapshot;
    snapshot.id = guildId;
    snapshot.name = "Fixture";
    snapshot.experience = 2399998;
    snapshot.members = {{guildId,"Owner",120,1,0,0},{donorId,"Donor",0,6,0,0}};
    GuildRegistry registry;
    if (registry.Install(snapshot).status != GuildInstallStatus::Installed ||
        registry.Associate(guildId,guildId,101,2).status != GuildAssociationStatus::Associated ||
        registry.Associate(guildId,donorId,202,2).status != GuildAssociationStatus::Associated) return false;
    const auto threshold = ExperienceForNextLevel(2);
    if (!Check(registry.ContributeExperience(0,0,threshold,true,false).status == Status::MissingGuild &&
        registry.ContributeExperience(guildId,0,threshold,true,false).status == Status::NoExperience &&
        registry.ContributeExperience(guildId,1,ExperienceForNextLevel(1),true,false).status == Status::InvalidAmount &&
        registry.ContributeExperience(guildId,0x8000000000000000ull,threshold,true,false).status == Status::InvalidAmount &&
        registry.ContributeExperience(guildId,0x100000000ull,threshold,false,false).status == Status::InvalidAmount,
        "guild contribution checks association, zero balance, signed minimum and DWORD narrowing")) return false;
    std::uint64_t balance = 7;
    const auto contribution = registry.ContributeExperience(guildId,balance,threshold,true,false);
    GuildInfo info;
    if (!Check(contribution.status == Status::Added && contribution.amount == 2 &&
        contribution.levelUpdates.size() == 2 && contribution.levelUpdates[0].sessionId == 202 &&
        contribution.levelUpdates[0].level == 2 && !contribution.levelUpdates[0].showNames &&
        !contribution.levelUpdates[0].sightChanged && contribution.levelUpdates[1].sessionId == 101 &&
        contribution.levelUpdates[1].showNames && contribution.levelUpdates[1].sightChanged &&
        registry.GetInfo(guildId,info) && info.experience == 2400000 && info.level == 2,
        "ten percent of the level threshold raises the guild tier, projecting ordinary ranks only")) return false;
    const auto loss = ConsumeExperience(balance,contribution.amount);
    const auto data = EncodeGuildExperienceWrite(guildId,donorId,contribution.amount);
    const auto property = EncodeExperienceNotice(balance,std::uint64_t{0} - loss);
    const auto acknowledgment = EncodeGuildExperienceContributed(contribution.amount);
    if (!Check(data == std::array<std::uint8_t,15>{{15,0,50,0x44,0x33,0x22,0x11,0xdd,0xcc,0xbb,0xaa,2,0,0,0}} &&
        property == std::array<std::uint8_t,20>{{20,0,69,25,5,0,0,0,0,0,0,0,0xfe,0xff,0xff,0xff,0xff,0xff,0xff,0xff}} &&
        acknowledgment == std::array<std::uint8_t,9>{{9,0,94,0,52,2,0,0,0}},
        "literal guild Data50, player property25 loss and private success encodings")) return false;

    GuildRegistry capped;
    snapshot.experience = 15999999;
    if (capped.Install(snapshot).status != GuildInstallStatus::Installed) return false;
    const auto ordinaryCap = capped.ContributeExperience(guildId,5,threshold,false,false);
    if (!Check(ordinaryCap.status == Status::Added && ordinaryCap.amount == 1 &&
        capped.GetInfo(guildId,info) && info.experience == 16000000 &&
        capped.ContributeExperience(guildId,0,threshold,false,false).status == Status::NoExperience &&
        capped.ContributeExperience(guildId,5,threshold,false,false).status == Status::GuildFull,
        "ordinary cap applies only the remaining capacity and still gives zero balance precedence")) return false;

    GuildRegistry novice;
    snapshot.experience = 1;
    if (novice.Install(snapshot,true).status != GuildInstallStatus::Installed) return false;
    const auto lowBalance = novice.ContributeExperience(guildId,1,threshold,true,true);
    const auto noviceCap = novice.ContributeExperience(guildId,5,threshold,false,true);
    return Check(lowBalance.status == Status::Added && lowBalance.amount == 1 &&
        noviceCap.status == Status::Added && noviceCap.amount == 1 &&
        novice.GetInfo(guildId,info) && info.experience == 3 && info.level == 4,
        "smaller balance and novice cap debit exactly the accepted amount without positive-award doubling");
}
bool GuildChatRecipientsAndWire()
{
    constexpr std::uint8_t row = 11;
    const auto wireText = [&](const std::string& text) {
        Bytes bytes;
        for (const unsigned char byte : text) bytes.push_back(CClientHandshake::EncodeByte(row,byte));
        bytes.push_back(CClientHandshake::EncodeByte(row,0));
        return bytes;
    };
    const auto typed = wireText("$hello");
    ChatMessage message{};
    if (!Check(DecodeChat(row,typed.data(),typed.size(),message) == ChatRoute::Guild,"route a leading dollar to guild chat"))
        return false;
    const Bytes expected{16,0,60,'O','w','n','e','r',0,'$','h','e','l','l','o',0};
    const auto packet = EncodeChat("Owner",message);
    const auto longest = wireText("$" + std::string(127,'A'));
    if (!Check(packet.size == expected.size() && std::equal(expected.begin(),expected.end(),packet.bytes.begin()) &&
        DecodeChat(row,longest.data(),longest.size(),message) == ChatRoute::Guild && message.size == 128,
        "share the existing chat codec, preserve the prefix, and admit the full terminated capacity")) return false;
    const auto area = wireText("/y  A");
    const auto global = wireText("/s ");
    const auto wrongCase = wireText("/Y A");
    const auto missingSpace = wireText("/s");
    const auto wrongSeparator = wireText("/y\tA");
    if (!Check(DecodeChat(row,area.data(),area.size(),message) == ChatRoute::AreaAnnouncement && message.size == 5 &&
        DecodeChat(row,global.data(),global.size(),message) == ChatRoute::GlobalAnnouncement && message.size == 3 &&
        DecodeChat(row,wrongCase.data(),wrongCase.size(),message) == ChatRoute::Other &&
        DecodeChat(row,missingSpace.data(),missingSpace.size(),message) == ChatRoute::Other &&
        DecodeChat(row,wrongSeparator.data(),wrongSeparator.size(),message) == ChatRoute::Other,
        "dispatch only the exact lowercase paid chat prefixes and preserve an empty suffix")) return false;

    constexpr std::uint32_t guild = 700;
    constexpr std::uint32_t reader = 0x80000003u;
    GuildSnapshot snapshot;
    snapshot.id = guild;
    snapshot.name = "Fixture";
    snapshot.members = {{guild,"Owner",0,1,1,0},{reader,"Reader",0,6,0,0},{702,"Offline",0,2,1,0}};
    GuildRegistry registry;
    if (registry.Install(snapshot).status != GuildInstallStatus::Installed ||
        registry.Associate(guild,guild,101,2).status != GuildAssociationStatus::Associated ||
        registry.Associate(guild,reader,202,2).status != GuildAssociationStatus::Associated) return false;
    snapshot.id = 701;
    snapshot.members = {{701,"Foreign",0,1,1,0}};
    if (registry.Install(snapshot).status != GuildInstallStatus::Installed ||
        registry.Associate(701,701,303,2).status != GuildAssociationStatus::Associated) return false;
    if (!Check(registry.ChatRecipients(guild,guild,101) == std::vector<std::uint32_t>({202,101}) &&
        registry.ChatRecipients(guild,reader,202) == std::vector<std::uint32_t>({202,101}) &&
        registry.ChatRecipients(guild,701,303).empty() && registry.ChatRecipients(guild,guild,999).empty() &&
        registry.ChatRecipients(guild,guild,0).empty(),
        "include linked self and rank-six member in signed PID order, excluding offline, other guilds and stale sessions")) return false;
    return Check(registry.Leave(guild,reader,202,10).left &&
        registry.ChatRecipients(guild,guild,101) == std::vector<std::uint32_t>({101}) &&
        registry.ChatRecipients(guild,reader,202).empty(),"retirement removes the live chat link");
}

bool AllianceFormationOwnershipAndWire()
{
    GuildAllianceCommand command;
    const std::string text="/Form GuildB  +3 days";
    if(!Check(DecodeGuildAllianceCommand(reinterpret_cast<const std::uint8_t*>(text.data()),text.size(),"/Form",command) &&
        command.guildName=="GuildB" && command.period==3 &&
        !DecodeGuildAllianceCommand(reinterpret_cast<const std::uint8_t*>(text.data()),text.size(),"/form",command),
        "localized alliance command is case-sensitive and keeps signed period parsing"))return false;
    Bytes input{1,0,0,0,4,3,2,1,2};
    for(auto& byte:input)byte=CClientHandshake::EncodeByte(19,byte);
    GuildAllianceAnswer decoded;
    if(!Check(!DecodeGuildAllianceAnswer(19,input.data(),8,decoded) &&
        DecodeGuildAllianceAnswer(19,input.data(),input.size(),decoded) && decoded.issuerId==1 &&
        decoded.expiration==0x01020304 && decoded.accepted,"mode18 scans two DWORDs and nonzero consent"))return false;

    GuildRegistry registry;
    GuildSnapshot source;
    source.id=1;source.name="A";source.experience=16000000;source.members={{1,"a",400,1,0,0}};
    GuildSnapshot target;
    target.id=2;target.name="B";target.members={{2,"b",0,1,0,0}};
    auto later=target;later.id=3;later.name="C";later.members={{3,"c",0,1,0,0}};
    if(registry.Install(source).status!=GuildInstallStatus::Installed ||
       registry.Install(target).status!=GuildInstallStatus::Installed ||
       registry.Install(later).status!=GuildInstallStatus::Installed ||
       registry.Associate(1,1,101,2).status!=GuildAssociationStatus::Associated ||
       registry.Associate(2,2,202,2).status!=GuildAssociationStatus::Associated ||
       registry.Associate(3,3,303,2).status!=GuildAssociationStatus::Associated)return false;
    using Status=GuildAllianceStatus;
    if(!Check(registry.ProposeAlliance(2,2,202,"A",1,100,false).status==Status::GuildLevel &&
        registry.ProposeAlliance(1,1,101,"B",0,100,false).status==Status::Duration &&
        registry.ProposeAlliance(1,1,101,"b",1,100,false).status==Status::TargetMissing,
        "ordinary alliance offer gates on tier, duration and exact guild name"))return false;
    const auto offer=registry.ProposeAlliance(1,1,101,"B",1,100,false);
    if(!Check(offer.status==Status::Offered && offer.targetSession==202 && offer.expiration==86500 &&
        !registry.GetAlliance(1) && !registry.GetAlliance(2),"proposal establishes ownership while awaiting consent"))return false;
    const auto decline=registry.AnswerAlliance(2,2,202,1,offer.expiration,false,101,false);
    if(!Check(decline.status==Status::Declined && decline.issuerSession==101 && decline.member.guildName=="B" &&
        registry.AnswerAlliance(2,2,202,1,offer.expiration,true,101,false).status==Status::Quiet,
        "decline notifies both leaders and retires the pending proposal"))return false;
    const auto first=registry.ProposeAlliance(1,1,101,"B",1,200,false);
    const auto joined=registry.AnswerAlliance(2,2,202,1,first.expiration,true,201,false);
    if(!Check(joined.status==Status::Joined && joined.founded && joined.slot==1 &&
        joined.foundingRecipients==std::vector<std::uint32_t>{101} && joined.memberRecipients==std::vector<std::uint32_t>{202} &&
        joined.allianceRecipients==std::vector<std::uint32_t>{101,202} && registry.GetAlliance(1)==registry.GetAlliance(2),
        "first acceptance installs the alliance and isolates each roster audience"))return false;
    const auto stale=registry.ProposeAlliance(1,1,101,"C",99,299,false);
    if(!Check(stale.status==Status::Offered && registry.Leave(1,1,101,10).left &&
        registry.Associate(1,1,101,2).status==GuildAssociationStatus::Associated &&
        registry.AnswerAlliance(3,3,303,1,stale.expiration,true,300,false).status==Status::Quiet,
        "reusing a connection after character retirement cannot reuse the old proposal"))return false;
    const auto add=registry.ProposeAlliance(1,1,101,"C",99,300,false);
    const auto appended=registry.AnswerAlliance(3,3,303,1,add.expiration,true,301,false);
    const auto* alliance=registry.GetAlliance(3);
    if(!Check(add.status==Status::Offered && add.expiration==first.expiration && appended.status==Status::Joined &&
        !appended.founded && appended.slot==2 && appended.foundingRecipients.empty() && alliance &&
        alliance->guilds[1].guildId==3 && appended.allianceRecipients==std::vector<std::uint32_t>{101,303,202} &&
        registry.ChatRecipients(1,1,101,true)==appended.allianceRecipients,
        "ordinary append retains the founding date and activates ordered alliance chat"))return false;

    constexpr std::uint32_t wireDate=0x01020304;
    const std::array<std::uint8_t,11> create{{11,0,23,1,0,0,0,4,3,2,1}};
    const std::array<std::uint8_t,12> join{{12,0,24,1,0,0,0,2,0,0,0,1}};
    return Check(EncodeGuildAllianceCreate(1,wireDate)==create && EncodeGuildAllianceJoin(1,2,1)==join &&
        EncodeGuildAllianceOffer(1,"A",wireDate)==Bytes({15,0,94,0,62,1,0,0,0,'A',0,4,3,2,1}) &&
        EncodeGuildAllianceAcknowledgment("B")==Bytes({7,0,94,0,63,'B',0}) &&
        EncodeGuildAllianceDeclined("B")==Bytes({7,0,94,0,66,'B',0}) &&
        EncodeGuildAllianceJoined("A",{2,"B","b"},wireDate)==Bytes({19,0,94,0,65,'A',0,2,0,0,0,'B',0,'b',0,4,3,2,1}),
        "exact Main/Data formation and UI frames");
}

bool GuildPresenceOwnershipAndWire()
{
    const auto matches=[](const std::string& text,const std::string& command) {
        return IsGuildCommand(reinterpret_cast<const std::uint8_t*>(text.data()),text.size(),command);
    };
    if(!Check(matches("/On unused","/On") && matches("/Off","/Off") && matches("/Today","/Today") &&
        !matches("/ON","/On") && !matches("/Onward","/On"),"presence and daily aliases compare the exact first token"))return false;
    GuildSnapshot snapshot;
    snapshot.id=10;
    snapshot.name="Presence";
    snapshot.members={{10,"Owner",0,1,0,0},{11,"Member",0,6,0,0},{12,"Offline",0,2,1,0}};
    GuildRegistry registry;
    if(registry.Install(snapshot).status!=GuildInstallStatus::Installed ||
       registry.Associate(10,10,101,2).status!=GuildAssociationStatus::Associated ||
       registry.Associate(10,11,202,3).status!=GuildAssociationStatus::Associated)return false;
    const auto* initial=registry.FindTodayMessage(10);
    if(!Check(initial && initial->empty() && !registry.FindTodayMessage(99) &&
        EncodeGuildTodayMessage(*initial)==Bytes({6,0,94,0,5,0}),"on-demand daily read emits an empty text packet"))return false;
    if(!Check(registry.UpdateTodayMessage(10,10,101,"Current",true).status==GuildTodayMessageStatus::Changed &&
        *registry.FindTodayMessage(10)=="Current","private read accesses the changed guild buffer"))return false;

    using Status=GuildConnectTellStatus;
    const auto enabled=registry.SetConnectTell(10,11,202,true);
    const auto repeated=registry.SetConnectTell(10,11,202,true);
    if(!Check(enabled.status==Status::Changed && enabled.recipients==std::vector<std::uint32_t>{101} &&
        repeated.status==Status::Unchanged && repeated.recipients.empty() &&
        registry.SetConnectTell(10,11,999,false).status==Status::MissingMember,
        "temporary member can enable presence, with self/offline exclusion and original repeat status"))return false;
    const auto leave=registry.Leave(10,11,202,100);
    const auto resumed=registry.Associate(10,11,303,5);
    if(!Check(leave.left && leave.connectTell && leave.recipients==std::vector<std::uint32_t>{101} &&
        resumed.connectTell && resumed.info.members[1].onlineLevel==5 && resumed.joinRecipients==std::vector<std::uint32_t>{101},
        "cached presence survives detach and projects the newly observed level"))return false;
    const auto disabled=registry.SetConnectTell(10,11,303,false);
    const auto hidden=registry.Leave(10,11,303,200);
    return Check(disabled.status==Status::Changed && disabled.recipients==std::vector<std::uint32_t>{101} &&
        hidden.left && !hidden.connectTell &&
        EncodeGuildConnectTellResult(true)==std::array<std::uint8_t,5>{{5,0,94,0,50}} &&
        EncodeGuildConnectTellResult(false)==std::array<std::uint8_t,5>{{5,0,94,0,49}},
        "disabled retirement is quiet and changed/repeated acknowledgment bytes differ");
}

bool MentoringInvitationWire()
{
    constexpr std::uint8_t row = 19;
    const auto encrypted = [&](Bytes bytes) {
        for (auto& byte : bytes) byte = CClientHandshake::EncodeByte(row,byte);
        return bytes;
    };
    MentoringRequest request;
    const auto invite = encrypted({0,'G','u','i','d','e',0,255});
    const auto answer = encrypted({1,0x78,0x56,0x34,0x12,2});
    const auto prompt = encrypted({5,1,4,0x78,0x56,0x34,0x12});
    if (!Check(DecodeMentoringRequest(row,invite.data(),invite.size(),request) && std::string(request.name.data()) == "Guide" &&
        DecodeMentoringRequest(row,answer.data(),answer.size(),request) && request.mode == MentoringMode::Answer &&
        request.actorId == 0x12345678 && request.accepted &&
        DecodeMentoringRequest(row,prompt.data(),prompt.size(),request) && request.alternatePrompt &&
        request.actorId == 0x12345678 && !DecodeMentoringRequest(row,prompt.data(),prompt.size() - 1,request),
        "decode mentoring routes with complete actor IDs and bound prompt inputs")) return false;
    const auto unterminated = encrypted({0,'A'});
    if (!Check(DecodeMentoringRequest(row,unterminated.data(),unterminated.size(),request) && !request.name[0],
        "preserve the original empty name fallback")) return false;

    const std::array<std::uint8_t, 17> auth{{17,0,11,5,0x78,0x56,0x34,0x12,7,0,0,0,1,8,0,0,0}};
    const std::array<std::uint8_t, 17> deletion{{17,0,11,5,0,0,0,0,7,0,0,0,4,0,0,0,0}};
    const std::array<std::uint8_t, 5> emptyRoster{{5,0,100,1,0}};
    const std::array<std::uint8_t, 10> expectedPrompt{{10,0,100,2,0x78,0x56,0x34,0x12,'A',0}};
    const auto promptFrame = EncodeMentoringPrompt(true,0x12345678,"A");
    return Check(EncodeMentoringAuthRequest(MentoringAuthAction::Invite,0x12345678,7,8) == auth &&
        EncodeMentoringAuthRequest(MentoringAuthAction::CharacterDeleted,0,7,0) == deletion &&
        EncodeEmptyMentoringRoster() == emptyRoster && promptFrame.size == expectedPrompt.size() &&
        std::equal(expectedPrompt.begin(),expectedPrompt.end(),promptFrame.bytes.begin()),
        "encode exact invitation and retained deletion Auth frames, empty roster, and alternate prompt");
}
bool MentoringRelationshipWire()
{
    const Bytes loaded{3, 4,'B',0,2,0,0,0,12,0,0,0,1,20,
        2,'A',0,1,0,0,0,11,0,0,0,0,15,
        4,'C',0,3,0,0,0,13,0,0,0,2,30};
    const auto* cursor = loaded.data();
    std::vector<MentoringRelation> rows;
    if (!Check(DecodeMentoringRelations(cursor, loaded.data()+loaded.size(), rows) && cursor == loaded.data()+loaded.size() &&
        rows.size()==3 && rows[0].type==2 && rows[1].name=="C" && rows[2].name=="B",
        "decode and original-sort mentoring rows")) return false;
    rows[0].online = true;
    const Bytes roster{35,0,100,1,3,2,1,0,0,0,'A',0,1,0,15,
        4,3,0,0,0,'C',0,0,2,30,4,2,0,0,0,'B',0,0,1,20};
    const Bytes add{21,0,66,9,0,0,0,0,1,0,0,0,11,0,0,0,2,'A',0,0,15};
    const Bytes message{8,0,68,43,18,0,'A',0};
    const std::array<std::uint8_t,12> balance{{12,0,66,9,0,0,0,3,25,0,0,0}};
    if (!Check(EncodeMentoringBalance(9,25)==balance && EncodeMentoringRoster(rows)==roster && EncodeMentoringAdd(9,rows[0])==add &&
        EncodeMentoringNamedResult(18,0,"A")==message, "encode mentoring roster, Data66 insertion and named result")) return false;
    for (std::size_t size=0; size<loaded.size(); ++size) {
        cursor=loaded.data(); std::vector<MentoringRelation> partial;
        if (DecodeMentoringRelations(cursor, loaded.data()+size, partial)) return Check(false,"reject truncated mentoring load rows");
    }
    return true;
}
} // namespace

bool RunGuildEntryModelTests()
{
    return LiteralTrailerAndPackets() && AtomicTrailerBoundaries() && CacheLoginAndLeave() &&
        DuplicateSortAndPresentation() && ContributionAndLevelArithmetic() && TodayMessageOwnershipAndWire() &&
        RankPermissionOwnershipAndWire() && GuildTitleCommandOwnershipAndWire() && GuildRemovalOwnershipAndWire() &&
        GuildAppointmentOwnershipAndWire() && GuildDissolutionOwnershipAndWire() && GuildCreationOwnershipAndWire() &&
        GuildExperienceContribution() &&
        GuildChatRecipientsAndWire() && AllianceOwnershipAndWire() && AllianceFormationOwnershipAndWire() &&
        GuildPresenceOwnershipAndWire() && MentoringInvitationWire() && MentoringRelationshipWire();
}
