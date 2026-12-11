#include "mainsvrt/protocol/GuildPackets.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/ChatPackets.h"
#include "mainsvrt/protocol/CharacterNames.h"
#include "mainsvrt/protocol/PacketOpcodes.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <utility>

namespace mainsvrt {
namespace protocol {
namespace {
using Mode=main_to_client::guild_message::Mode;
using Event=main_to_client::guild_message::Event;
bool TextFits(const std::string& text,std::size_t maximum)
{
    return text.size()<=maximum && text.find('\0')==std::string::npos;
}
const std::uint8_t* GuildCommandArguments(const std::uint8_t* text, std::size_t size, const std::string& configured)
{
    if (!text || !size || size > maxChatTextLength || text[0] != '/' || configured.find('\0') != std::string::npos)
        return nullptr;
    if (size >= 3 && (text[1] == 'y' || text[1] == 's') && text[2] == ' ') return nullptr;
    const auto* end = text + size;
    const auto* tokenEnd = std::find(text, end, ' ');
    const auto tokenSize = static_cast<std::size_t>(tokenEnd - text);
    if (tokenSize != configured.size() || std::memcmp(text, configured.data(), tokenSize) != 0) return nullptr;
    return tokenEnd == end ? end : tokenEnd + 1;
}
bool ReadGuildCommandPair(const std::uint8_t* text, std::size_t size, const std::string& configured,
    std::string& first, std::string& second)
{
    const auto* arguments = GuildCommandArguments(text,size,configured);
    if (!arguments) return false;
    const auto* end = text + size;
    const auto* firstEnd = std::find(arguments,end,' ');
    const auto* remaining = firstEnd == end ? end : firstEnd + 1;
    first.assign(reinterpret_cast<const char*>(arguments),firstEnd-arguments);
    second.assign(reinterpret_cast<const char*>(remaining),end-remaining);
    return true;
}
void Byte(GuildPacket& bytes,std::uint8_t value) { bytes.push_back(value); }
void Dword(GuildPacket& bytes,std::uint32_t value)
{
    const auto offset=bytes.size();bytes.resize(offset+4);WriteU32(bytes.data()+offset,value);
}
void String(GuildPacket& bytes,const std::string& value)
{
    bytes.insert(bytes.end(),value.begin(),value.end());Byte(bytes,0);
}
GuildPacket Begin(Mode mode) { return {0,0,main_to_client::guild,static_cast<std::uint8_t>(mode)}; }
GuildPacket Finish(GuildPacket bytes)
{
    if(bytes.size()>(std::numeric_limits<std::uint16_t>::max)())return {};
    WriteU16(bytes.data(),static_cast<std::uint16_t>(bytes.size()));
    return bytes;
}
class Reader {
public:
    Reader(const std::uint8_t* begin,const std::uint8_t* end):cursor(begin),end_(end){}
    bool Byte(std::uint8_t& value) {
        if(cursor==end_)return false;
        value=*cursor++;return true;
    }
    bool Dword(std::uint32_t& value) {
        if(end_-cursor<4)return false;
        value=ReadU32(cursor);cursor+=4;return true;
    }
    bool SignedDword(std::int32_t& value) {
        std::uint32_t bits=0;if(!Dword(bits))return false;
        std::memcpy(&value,&bits,sizeof(value));return true;
    }
    bool Word(std::uint16_t& value) {
        if(end_-cursor<2)return false;
        value=ReadU16(cursor);cursor+=2;return true;
    }
    bool String(std::string& value,std::size_t maximum) {
        const auto* begin=cursor;
        while(cursor!=end_ && *cursor){
            if(static_cast<std::size_t>(cursor-begin)==maximum)return false;
            ++cursor;
        }
        if(cursor==end_)return false;
        value.assign(reinterpret_cast<const char*>(begin),static_cast<std::size_t>(cursor-begin));
        ++cursor;return true;
    }
    const std::uint8_t* cursor;
private:
    const std::uint8_t* end_;
};
} // namespace

GuildDecodeStatus DecodeGuildTrailer(const std::uint8_t*& cursor,const std::uint8_t* end,
                                     GuildLoadTrailer& result,GuildLoadSource source)
{
    if(source==GuildLoadSource::Castle)return GuildDecodeStatus::UnsupportedCastle;
    if(!cursor || !end || cursor>end)return GuildDecodeStatus::Malformed;
    Reader reader(cursor,end);
    GuildLoadTrailer decoded;
    if(!reader.Dword(decoded.id))return GuildDecodeStatus::Malformed;
    if(decoded.id){
        decoded.hasSnapshot=true;
        auto& guild=decoded.snapshot;guild.id=decoded.id;
        if(!reader.String(guild.name,guild_limits::name) || !reader.SignedDword(guild.date) ||
           !reader.SignedDword(guild.experience) || !reader.String(guild.todayMessage,guild_limits::todayMessage))
            return GuildDecodeStatus::Malformed;
        for(auto& title:guild.titles)if(!reader.String(title,guild_limits::title))return GuildDecodeStatus::Malformed;
        for(auto& permission:guild.permissions)if(!reader.SignedDword(permission))return GuildDecodeStatus::Malformed;
        if(!reader.Dword(guild.allianceId))return GuildDecodeStatus::Malformed;
        std::uint8_t count=0;
        if(!reader.Byte(count))return GuildDecodeStatus::Malformed;
        guild.members.reserve(count);
        for(unsigned i=0;i<count;++i){
            GuildMemberSnapshot member;
            if(!reader.Dword(member.playerId) || !reader.String(member.name,guild_limits::memberName) ||
               !reader.Word(member.contribution) || !reader.Byte(member.rank) ||
               !reader.Byte(member.connectTell) || !reader.SignedDword(member.date))return GuildDecodeStatus::Malformed;
            guild.members.push_back(std::move(member));
        }
        std::uint8_t detail=0;
        if(!reader.Byte(detail) || detail>1 || (detail && !guild.allianceId))return GuildDecodeStatus::Malformed;
        if(detail){
            std::uint8_t descriptorCount=0;
            auto& alliance=guild.alliance;
            if(!reader.Byte(descriptorCount) || descriptorCount>guild_limits::allianceGuilds ||
               (descriptorCount && !reader.SignedDword(alliance.expiration)))return GuildDecodeStatus::Malformed;
            alliance.guilds.reserve(descriptorCount);
            for(unsigned i=0;i<descriptorCount;++i){
                GuildAllianceDescriptor descriptor;
                if(!reader.Dword(descriptor.guildId) || !reader.String(descriptor.guildName,guild_limits::name) ||
                   !reader.String(descriptor.founderName,guild_limits::allianceFounderName))return GuildDecodeStatus::Malformed;
                alliance.guilds.push_back(std::move(descriptor));
            }
        }
    }
    result=std::move(decoded);cursor=reader.cursor;
    return GuildDecodeStatus::Complete;
}

GuildPacket EncodeGuildAlliance(const GuildAllianceSnapshot& alliance)
{
    if(alliance.guilds.empty() || alliance.guilds.size()>guild_limits::allianceGuilds)return {};
    auto bytes=Begin(Mode::Alliance);
    Dword(bytes,static_cast<std::uint32_t>(alliance.expiration));
    Byte(bytes,static_cast<std::uint8_t>(alliance.guilds.size()));
    for(const auto& guild:alliance.guilds){
        if(!TextFits(guild.guildName,guild_limits::name) ||
           !TextFits(guild.founderName,guild_limits::allianceFounderName))return {};
        Dword(bytes,guild.guildId);
        String(bytes,guild.guildName);
        String(bytes,guild.founderName);
    }
    return Finish(std::move(bytes));
}

GuildPacket EncodeGuildAllianceOffer(std::uint32_t issuerId,const std::string& guildName,std::uint32_t expiration)
{
    if(!TextFits(guildName,guild_limits::name))return {};
    auto packet=Begin(Mode::Event);
    Byte(packet,static_cast<std::uint8_t>(Event::AllianceOffered));
    Dword(packet,issuerId);
    String(packet,guildName);
    Dword(packet,expiration);
    return Finish(std::move(packet));
}

GuildPacket EncodeGuildAllianceAcknowledgment(const std::string& guildName)
{
    if(!TextFits(guildName,guild_limits::name))return {};
    auto packet=Begin(Mode::Event);
    Byte(packet,static_cast<std::uint8_t>(Event::AllianceAcknowledged));
    String(packet,guildName);
    return Finish(std::move(packet));
}

GuildPacket EncodeGuildAllianceDeclined(const std::string& guildName)
{
    if(!TextFits(guildName,guild_limits::name))return {};
    auto packet=Begin(Mode::Event);
    Byte(packet,static_cast<std::uint8_t>(Event::AllianceDeclined));
    String(packet,guildName);
    return Finish(std::move(packet));
}

GuildPacket EncodeGuildAllianceJoined(const std::string& issuerName,const GuildAllianceDescriptor& member,
    std::uint32_t expiration)
{
    if(!TextFits(issuerName,guild_limits::name) || !TextFits(member.guildName,guild_limits::name) ||
       !TextFits(member.founderName,guild_limits::allianceFounderName))return {};
    auto packet=Begin(Mode::Event);
    Byte(packet,static_cast<std::uint8_t>(Event::AllianceJoined));
    String(packet,issuerName);
    Dword(packet,member.guildId);
    String(packet,member.guildName);
    String(packet,member.founderName);
    Dword(packet,expiration);
    return Finish(std::move(packet));
}

std::array<std::uint8_t,5> EncodeGuildAllianceExpired()
{
    return {5,0,main_to_client::guild,static_cast<std::uint8_t>(Mode::Event),
        static_cast<std::uint8_t>(Event::AllianceExpired)};
}

std::array<std::uint8_t,11> EncodeGuildAllianceCreate(std::uint32_t allianceId,std::uint32_t expiration)
{
    std::array<std::uint8_t,11> bytes{11,0,main_to_db::createGuildAlliance};
    WriteU32(bytes.data()+3,allianceId);
    WriteU32(bytes.data()+7,expiration);
    return bytes;
}

std::array<std::uint8_t,12> EncodeGuildAllianceJoin(std::uint32_t allianceId,std::uint32_t guildId,std::uint8_t slot)
{
    std::array<std::uint8_t,12> bytes{12,0,main_to_db::joinGuildAlliance};
    WriteU32(bytes.data()+3,allianceId);
    WriteU32(bytes.data()+7,guildId);
    bytes[11]=slot;
    return bytes;
}

std::array<std::uint8_t,7> EncodeGuildAllianceDelete(std::uint32_t allianceId)
{
    std::array<std::uint8_t,7> bytes{7,0,main_to_db::deleteGuildAlliance};
    WriteU32(bytes.data()+3,allianceId);
    return bytes;
}

bool DecodeGuildAllianceCommand(const std::uint8_t* text,std::size_t size,const std::string& configured,
    GuildAllianceCommand& command)
{
    GuildAllianceCommand decoded;
    std::string period;
    if(!ReadGuildCommandPair(text,size,configured,decoded.guildName,period))return false;
    decoded.period=static_cast<std::int32_t>(std::strtol(period.c_str(),nullptr,10));
    command=std::move(decoded);
    return true;
}

bool DecodeGuildAllianceAnswer(std::uint8_t row,const std::uint8_t* data,std::size_t size,GuildAllianceAnswer& answer)
{
    if(!data || size<9)return false;
    answer={CClientHandshake::DecodeDword(row,data),CClientHandshake::DecodeDword(row,data+4),
        CClientHandshake::DecodeByte(row,data[8])!=0};
    return true;
}

bool DecodeGuildMemberCommand(const std::uint8_t* text,std::size_t size,
    const std::string& configured,std::string& target)
{
    const auto* arguments = GuildCommandArguments(text,size,configured);
    if (!arguments) return false;
    target.assign(reinterpret_cast<const char*>(arguments),text+size-arguments);
    return true;
}
bool IsGuildCommand(const std::uint8_t* text,std::size_t size,const std::string& configured)
{
    return GuildCommandArguments(text,size,configured) != nullptr;
}
bool DecodeGuildTitleCommand(const std::uint8_t* text, std::size_t size,
    const std::string& configured, GuildTitleCommand& command)
{
    return ReadGuildCommandPair(text,size,configured,command.selector,command.title);
}
bool DecodeGuildAppointmentCommand(const std::uint8_t* text, std::size_t size,
    const std::string& configured, GuildAppointmentCommand& command)
{
    return ReadGuildCommandPair(text,size,configured,command.targetName,command.selector);
}
bool IsValidGuildTitle(const std::string& title, int country)
{
    return title.size() <= guild_limits::title && IsValidLocalizedName(title.data(),title.size(),country);
}
bool DecodeGuildInvitationAnswer(std::uint8_t row,const std::uint8_t* data,std::size_t size,
    GuildInvitationAnswer& result)
{
    if(!data || size<9)return false;
    GuildInvitationAnswer decoded;
    decoded.guildId=CClientHandshake::DecodeDword(row,data);
    decoded.inviterId=CClientHandshake::DecodeDword(row,data+4);
    decoded.accepted=CClientHandshake::DecodeByte(row,data[8]);
    result=decoded;return true;
}
bool DecodeGuildInvitationReply(const std::uint8_t* frame,std::size_t size,GuildInvitationReply& result)
{
    if(!frame || size<15 || ReadU16(frame)!=size || frame[2]!=db_to_main::guildInvitationResult)return false;
    GuildInvitationReply decoded;
    decoded.actorId=ReadU32(frame+3);decoded.guildId=ReadU32(frame+7);
    const auto bits=ReadU32(frame+11);std::memcpy(&decoded.error,&bits,sizeof(bits));
    result=decoded;return true;
}
GuildPacket EncodeGuildInvitationAcknowledgment(const std::string& name)
{
    if(!TextFits(name,guild_limits::memberName))return {};
    auto bytes=Begin(Mode::Event);Byte(bytes,static_cast<std::uint8_t>(Event::InvitationAcknowledged));String(bytes,name);
    return Finish(std::move(bytes));
}
bool DecodeGuildCreationCooldownReply(const std::uint8_t* frame,std::size_t size,GuildCreationCooldownReply& reply)
{
    if (!frame || size != 15 || ReadU16(frame) != size || frame[2] != db_to_main::guildCreationCooldown) return false;
    reply.actorId = ReadU32(frame+3);
    reply.offenderId = ReadU32(frame+7);
    const auto bits = ReadU32(frame+11);
    std::memcpy(&reply.deadline,&bits,sizeof(bits));
    return true;
}
bool DecodeGuildCreationNameReply(const std::uint8_t* frame,std::size_t size,GuildCreationNameReply& reply)
{
    if (!frame || size < 9 || ReadU16(frame) != size || frame[2] != db_to_main::guildCreationNameResult) return false;
    Reader reader(frame+8,frame+size);
    std::string name;
    if (!reader.String(name,guild_limits::name) || reader.cursor != frame+size) return false;
    reply = {ReadU32(frame+3),frame[7],std::move(name)};
    return true;
}
std::string DecodeGuildCreationName(std::uint8_t row,const std::uint8_t* data,std::size_t size)
{
    std::string name;
    const auto count = (std::min)(size,guild_limits::name + 1);
    for (std::size_t i=0; data && i<count; ++i) {
        const auto byte = CClientHandshake::DecodeByte(row,data[i]);
        if (!byte) return name;
        name.push_back(static_cast<char>(byte));
    }
    return {};
}
bool IsValidGuildCreationName(const std::string& name,int country)
{
    return TextFits(name,guild_limits::name) && IsValidLocalizedName(name.data(),name.size(),country);
}
GuildPacket EncodeGuildCreationPrompt(main_to_client::guild_message::Mode mode)
{
    return Finish(Begin(mode));
}
GuildPacket EncodeGuildCreationAdmitted()
{
    auto bytes = Begin(Mode::Event);
    Byte(bytes,static_cast<std::uint8_t>(Event::CreationAdmitted));
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildCreationConsent(const std::string& name,std::uint8_t consent)
{
    if (!TextFits(name,guild_limits::memberName)) return {};
    auto bytes = Begin(Mode::Event);
    Byte(bytes,static_cast<std::uint8_t>(Event::CreationConsent));
    String(bytes,name);
    Byte(bytes,consent);
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildCreated(const std::string& name)
{
    if (!TextFits(name,guild_limits::name)) return {};
    auto bytes = Begin(Mode::Event);
    Byte(bytes,static_cast<std::uint8_t>(Event::Created));
    String(bytes,name);
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildCreationCooldown(std::uint32_t actorId,const std::vector<std::uint32_t>& partyRoster)
{
    if (partyRoster.empty() || partyRoster.size() > 255) return {};
    GuildPacket bytes{0,0,main_to_db::guildCreationCooldown};
    Dword(bytes,actorId);
    Byte(bytes,static_cast<std::uint8_t>(partyRoster.size()));
    // 44F3D0 prepends each retained player to the list read by 412E6E.
    for (auto member = partyRoster.rbegin(); member != partyRoster.rend(); ++member) Dword(bytes,*member);
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildCreationNameRequest(std::uint32_t actorId,const std::string& name)
{
    if (!TextFits(name,guild_limits::name)) return {};
    GuildPacket bytes{0,0,main_to_db::guildCreationName};
    Dword(bytes,actorId);
    String(bytes,name);
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildCreationWrite(std::uint32_t guildId,const std::string& name)
{
    auto bytes = EncodeGuildCreationNameRequest(guildId,name);
    if (!bytes.empty()) bytes[2] = main_to_db::guildCreation;
    return bytes;
}
GuildPacket EncodeGuildInvitation(std::uint32_t guildId,std::uint32_t inviterId,const std::string& guildName)
{
    if(!TextFits(guildName,guild_limits::name))return {};
    auto bytes=Begin(Mode::Invitation);Dword(bytes,guildId);Dword(bytes,inviterId);String(bytes,guildName);
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildInvitationDeclined(const std::string& name)
{
    if(!TextFits(name,guild_limits::memberName))return {};
    auto bytes=Begin(Mode::Event);Byte(bytes,static_cast<std::uint8_t>(Event::InvitationDeclined));String(bytes,name);
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildMemberAdded(const std::string& name,std::uint8_t level)
{
    if(!TextFits(name,guild_limits::memberName))return {};
    auto bytes=Begin(Mode::Event);Byte(bytes,static_cast<std::uint8_t>(Event::MemberAdded));String(bytes,name);Byte(bytes,level);
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildInvitationDatabaseError(const std::string& name,std::int32_t error)
{
    if(!TextFits(name,guild_limits::memberName))return {};
    auto bytes=Begin(Mode::Event);Byte(bytes,static_cast<std::uint8_t>(Event::InvitationDatabaseError));String(bytes,name);Dword(bytes,static_cast<std::uint32_t>(error));
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildInvitationTargetBlocked()
{
    return {4,0,main_to_client::guildInteraction,main_to_client::guild_interaction::invitationTargetBlocked};
}
std::array<std::uint8_t,15> EncodeGuildInvitationRequest(std::uint32_t actorId,std::uint32_t playerId,std::uint32_t guildId)
{
    std::array<std::uint8_t,15> frame{{15,0,main_to_db::guildInvitation}};
    WriteU32(frame.data()+3,actorId);WriteU32(frame.data()+7,playerId);WriteU32(frame.data()+11,guildId);return frame;
}
std::array<std::uint8_t,11> EncodeGuildMemberWrite(std::uint32_t guildId,std::uint32_t playerId)
{
    std::array<std::uint8_t,11> frame{{11,0,main_to_db::guildMember}};
    WriteU32(frame.data()+3,guildId);WriteU32(frame.data()+7,playerId);return frame;
}

GuildPacket EncodeGuildInfo(const GuildInfo& info)
{
    if(info.members.size()>guild_limits::members || !TextFits(info.name,guild_limits::name))return {};
    auto bytes=Begin(Mode::Info);Dword(bytes,info.id);String(bytes,info.name);
    for(const auto& title:info.titles){if(!TextFits(title,guild_limits::title))return {};String(bytes,title);}
    Byte(bytes,static_cast<std::uint8_t>(info.members.size()));
    for(const auto& member:info.members){
        if(!TextFits(member.name,guild_limits::memberName))return {};
        String(bytes,member.name);Byte(bytes,member.rank);Byte(bytes,member.onlineLevel);
    }
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildStatus(const GuildInfo& info)
{
    auto bytes=Begin(Mode::Status);Byte(bytes,info.level);
    Dword(bytes,static_cast<std::uint32_t>(info.contribution));
    Dword(bytes,static_cast<std::uint32_t>(info.experience));
    Dword(bytes,static_cast<std::uint32_t>(info.statusValue));
    Dword(bytes,static_cast<std::uint32_t>(info.date));
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildPermissions(const std::array<std::int32_t,5>& permissions)
{
    auto bytes=Begin(Mode::Permissions);
    for(const auto value:permissions)Dword(bytes,static_cast<std::uint32_t>(value));
    return Finish(std::move(bytes));
}
bool DecodeGuildRankPermissions(std::uint8_t row, const std::uint8_t* data, std::size_t size,
    std::array<std::int32_t,5>& permissions)
{
    constexpr auto fieldSize = sizeof(std::uint32_t);
    if (!data || size < permissions.size() * fieldSize) return false;
    for (auto& permission : permissions) {
        const auto bits = CClientHandshake::DecodeDword(row, data);
        std::memcpy(&permission, &bits, sizeof(bits));
        data += fieldSize;
    }
    return true;
}

std::array<std::uint8_t,5> EncodeGuildRankPermissionsChanged()
{
    return {{5, 0, main_to_client::guild, static_cast<std::uint8_t>(Mode::Event),
        static_cast<std::uint8_t>(Event::RankPermissionsChanged)}};
}

std::array<std::uint8_t,27> EncodeGuildRankPermissionsWrite(std::uint32_t guildId,
    const std::array<std::int32_t,5>& permissions)
{
    std::array<std::uint8_t,27> frame{{27, 0, main_to_db::guildRankPermissions}};
    auto* fields = WriteU32(frame.data() + 3, guildId);
    for (const auto permission : permissions) fields = WriteU32(fields, static_cast<std::uint32_t>(permission));
    return frame;
}
std::array<std::uint8_t,9> EncodeGuildExperienceContributed(std::uint32_t amount)
{
    std::array<std::uint8_t,9> frame{{9,0,main_to_client::guild,static_cast<std::uint8_t>(Mode::Event),
        static_cast<std::uint8_t>(Event::ExperienceContributed)}};
    WriteU32(frame.data()+5,amount);
    return frame;
}
std::array<std::uint8_t,15> EncodeGuildExperienceWrite(std::uint32_t guildId, std::uint32_t playerId, std::uint32_t amount)
{
    std::array<std::uint8_t,15> frame{{15,0,main_to_db::guildExperience}};
    auto* cursor = WriteU32(frame.data()+3,guildId);
    cursor = WriteU32(cursor,playerId);
    WriteU32(cursor,amount);
    return frame;
}
GuildPacket EncodeGuildError(main_to_client::guild_message::Error error)
{
    auto bytes=Begin(Mode::Event);Byte(bytes,static_cast<std::uint8_t>(error));
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildAppointmentNotice(const std::string& name, std::uint8_t rank)
{
    if (!TextFits(name,guild_limits::memberName)) return {};
    auto bytes = Begin(Mode::Event);
    Byte(bytes,static_cast<std::uint8_t>(Event::Appointed));
    String(bytes,name);
    Byte(bytes,rank);
    return Finish(std::move(bytes));
}
std::array<std::uint8_t,9> EncodeGuildAppointmentReservation(std::uint32_t date)
{
    std::array<std::uint8_t,9> frame{{9,0,main_to_client::guild,static_cast<std::uint8_t>(Mode::Event),
        static_cast<std::uint8_t>(main_to_client::guild_message::Error::AppointmentReserved)}};
    WriteU32(frame.data()+5,date);
    return frame;
}
std::array<std::uint8_t,12> EncodeGuildAppointmentWrite(std::uint32_t playerId,std::uint8_t rank,std::uint32_t date)
{
    std::array<std::uint8_t,12> frame{{12,0,main_to_db::guildAppointment}};
    WriteU32(frame.data()+3,playerId);
    frame[7] = rank;
    WriteU32(frame.data()+8,date);
    return frame;
}
GuildPacket EncodeGuildTodayMessage(const std::string& message)
{
    if(!TextFits(message,guild_limits::todayMessage))return {};
    auto bytes=Begin(Mode::Event);Byte(bytes,static_cast<std::uint8_t>(Event::TodayMessage));String(bytes,message);
    return Finish(std::move(bytes));
}
std::array<std::uint8_t,5> EncodeGuildConnectTellResult(bool changed)
{
    const auto event=changed?Event::ConnectTellChanged:Event::ConnectTellUnchanged;
    return {5,0,main_to_client::guild,static_cast<std::uint8_t>(Mode::Event),static_cast<std::uint8_t>(event)};
}
bool DecodeGuildTodayMessage(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::string& message)
{
    if (!data) return false;
    std::string decoded;
    const auto count = (std::min)(size, guild_limits::todayMessage + 1);
    for (std::size_t i = 0; i < count; ++i) {
        const auto byte = CClientHandshake::DecodeByte(row, data[i]);
        if (!byte) {
            message = std::move(decoded);
            return true;
        }
        decoded.push_back(static_cast<char>(byte));
    }
    return false;
}

bool IsValidGuildTodayMessage(const std::string& message, int country)
{
    if (country < 0 || country > 2 || message.empty() || message.size() > guild_limits::todayMessage) return false;
    for (std::size_t i = 0; i < message.size(); ++i) {
        const auto byte = static_cast<unsigned char>(message[i]);
        if ((byte >= 'A' && byte <= 'Z') || (byte >= 'a' && byte <= 'z') ||
            (byte >= '0' && byte <= '9') || byte == ' ' || byte == '\n') continue;

        const unsigned highestLead = country == 0 ? 0xc8 : 0xf7;
        if (country == 2 || byte < 0xb0 || byte > highestLead || ++i == message.size()) return false;
        const auto trail = static_cast<unsigned char>(message[i]);
        const unsigned highestTrail = country == 1 && byte == 0xd7 ? 0xf9 : 0xfe;
        if (trail < 0xa1 || trail > highestTrail) return false;
    }
    return true;
}

std::size_t EncodeGuildTodayMessageWrite(std::uint32_t guildId, const std::string& message, GuildTodayMessageWrite& frame)
{
    if (!guildId || message.empty() || !TextFits(message, guild_limits::todayMessage)) return 0;
    const auto size = static_cast<std::uint16_t>(8 + message.size());
    WriteU16(frame.data(), size);
    frame[2] = main_to_db::guildTodayMessage;
    auto* text = WriteU32(frame.data() + 3, guildId);
    std::memcpy(text, message.c_str(), message.size() + 1);
    return size;
}
std::size_t EncodeGuildTitleNotice(std::uint8_t rank, const std::string& title, GuildTitleNotice& frame)
{
    if (!rank || rank > 6 || title.empty() || !TextFits(title,guild_limits::title)) return 0;
    const auto size = static_cast<std::uint16_t>(7 + title.size());
    WriteU16(frame.data(),size);
    frame[2] = main_to_client::guild;
    frame[3] = static_cast<std::uint8_t>(Mode::Event);
    frame[4] = static_cast<std::uint8_t>(Event::TitleChanged);
    frame[5] = rank;
    std::memcpy(frame.data()+6,title.c_str(),title.size()+1);
    return size;
}
std::size_t EncodeGuildTitleWrite(std::uint32_t guildId, std::uint8_t rank, const std::string& title, GuildTitleWrite& frame)
{
    if (!guildId || !rank || rank > 6 || title.empty() || !TextFits(title,guild_limits::title)) return 0;
    const auto size = static_cast<std::uint16_t>(9 + title.size());
    WriteU16(frame.data(),size);
    frame[2] = main_to_db::guildTitleChange;
    auto* text = WriteU32(frame.data()+3,guildId);
    *text++ = rank;
    std::memcpy(text,title.c_str(),title.size()+1);
    return size;
}
GuildPacket EncodeGuildJoined(const std::string& name,std::uint8_t level)
{
    if(!TextFits(name,guild_limits::memberName))return {};
    auto bytes=Begin(Mode::Event);Byte(bytes,static_cast<std::uint8_t>(Event::Joined));String(bytes,name);Byte(bytes,level);
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildLeft(const std::string& name)
{
    if(!TextFits(name,guild_limits::memberName))return {};
    auto bytes=Begin(Mode::Event);Byte(bytes,static_cast<std::uint8_t>(Event::Left));String(bytes,name);
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildSecessionResult()
{
    auto bytes=Begin(Mode::Event);
    Byte(bytes,static_cast<std::uint8_t>(main_to_client::guild_message::MembershipEvent::Seceded));
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildMemberSeceded(const std::string& name)
{
    if(!TextFits(name,guild_limits::memberName))return {};
    auto bytes=Begin(Mode::Event);
    Byte(bytes,static_cast<std::uint8_t>(main_to_client::guild_message::MembershipEvent::MemberSeceded));
    String(bytes,name);return Finish(std::move(bytes));
}
GuildPacket EncodeGuildMemberRemoved(const std::string& name)
{
    if (!TextFits(name,guild_limits::memberName)) return {};
    auto bytes = Begin(Mode::Event);
    Byte(bytes,static_cast<std::uint8_t>(main_to_client::guild_message::MembershipEvent::MemberRemoved));
    String(bytes,name);
    return Finish(std::move(bytes));
}
GuildPacket EncodeGuildRemovalResult()
{
    auto bytes = Begin(Mode::Event);
    Byte(bytes,static_cast<std::uint8_t>(main_to_client::guild_message::MembershipEvent::Removed));
    return Finish(std::move(bytes));
}
std::array<std::uint8_t,5> EncodeGuildDissolutionEvent(bool completed)
{
    using Membership = main_to_client::guild_message::MembershipEvent;
    const auto event = completed ? Membership::DissolutionCompleted : Membership::GuildDissolved;
    return {{5,0,main_to_client::guild,static_cast<std::uint8_t>(Mode::Event),static_cast<std::uint8_t>(event)}};
}
GuildPacket EncodeGuildPresentation(std::uint32_t actorId,const GuildPresentation& presentation,
    main_to_client::guild_message::PresentationChange change)
{
    const auto& title=presentation.title;
    const auto& name=presentation.guildName;
    if(presentation.showNames && (!TextFits(title,guild_limits::title) || !TextFits(name,guild_limits::name)))return {};
    auto bytes=Begin(Mode::Presentation);Dword(bytes,actorId);
    String(bytes,presentation.showNames?title:std::string{});
    String(bytes,presentation.showNames?name:std::string{});
    Byte(bytes,static_cast<std::uint8_t>(change));
    Dword(bytes,static_cast<std::uint32_t>(presentation.metadata));
    return Finish(std::move(bytes));
}
std::array<std::uint8_t,11> EncodeGuildSecessionWrite(std::uint32_t playerId,std::uint32_t deadline)
{
    std::array<std::uint8_t,11> frame{{11,0,main_to_db::guildSecession}};
    WriteU32(frame.data()+3,playerId);WriteU32(frame.data()+7,deadline);return frame;
}

std::array<std::uint8_t,11> EncodeGuildDissolutionWrite(std::uint32_t leaderId,std::uint32_t deadline)
{
    std::array<std::uint8_t,11> frame{{11,0,main_to_db::guildDissolution}};
    WriteU32(frame.data()+3,leaderId);
    WriteU32(frame.data()+7,deadline);
    return frame;
}

} // namespace protocol
} // namespace mainsvrt
