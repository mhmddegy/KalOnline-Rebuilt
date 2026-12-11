#pragma once

#include "mainsvrt/world/GuildRegistry.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace mainsvrt {
namespace protocol {
namespace client_to_main { namespace guild_message {
enum class ReadMode : std::uint8_t { Permissions=7,Status=8 };
constexpr std::int32_t invitationLanguage=903;
constexpr std::int32_t removalLanguage=904;
constexpr std::int32_t appointmentLanguage=905;
constexpr std::int32_t dissolutionLanguage=906;
constexpr std::int32_t titleChangeLanguage=907;
constexpr std::int32_t connectTellEnableLanguage=908;
constexpr std::int32_t connectTellDisableLanguage=909;
constexpr std::int32_t todayMessageReadLanguage=910;
constexpr std::int32_t allianceProposalLanguage=918;
constexpr int firstRankTitleLanguage=912;
constexpr std::uint8_t contributeThresholdTenth = 10;
enum class MutationMode : std::uint8_t {
    BeginCreation=1,CreationConsent=3,CreationName=5,Secession=10,TodayMessage=11,Experience=12,
    RankPermissions=13,InvitationAnswer=15,Dissolution=16,AllianceAnswer=18
};
}}
namespace main_to_client { namespace guild_message {
enum class Mode : std::uint8_t {
    Event=0,CreationPrompt=2,CreationNamePrompt=4,Info=6,Permissions=7,Status=8,Presentation=9,Invitation=14,
    Alliance=17
};
enum class Event : std::uint8_t {
    Joined=2,Left=3,TodayMessage=5,InvitationDatabaseError=6,CreationAdmitted=14,CreationConsent=17,Created=21,
    InvitationAcknowledged=27,InvitationDeclined=28,MemberAdded=30,Appointed=42,TitleChanged=46,RankPermissionsChanged=47,
    ConnectTellUnchanged=49,ConnectTellChanged=50,ExperienceContributed=52,AllianceOffered=62,
    AllianceAcknowledged=63,AllianceJoined=65,AllianceDeclined=66,AllianceExpired=67
};
enum class Error : std::uint8_t {
    NoGuild=1,MemberNameMissing=4,CreationLevel=7,CreationFunds=8,CreationContribution=9,
    CreationPartyLeader=11,CreationPartySize=12,CreationAlreadyInGuild=13,CreationMemberMissing=15,
    CreationAlreadyConsented=16,CreationInvalidName=18,CreationDuplicateName=19,CreationConsentPending=20,
    NotLeader=22,InvitationNotPermitted=NotLeader,InvitationCapacity=23,
    InvitationTargetMissing=24,InvitationTargetHasGuild=25,InvitationAlreadyInGuild=29,
    MasterCannotSecede=31,RemovalLeaderProtected=34,AppointmentLeaderProtected=37,AppointmentRoleCapacity=38,AppointmentReserved=39,
    AppointmentRegularCapacity=40,AppointmentUnchangedRank=41,InvalidTitle=45,NoExperience=51,
    GuildExperienceFull=53,UnknownRank=55,
    InvalidTodayMessage=56,AllianceGuildLevel=57,AllianceFounder=58,AllianceDuration=59,
    AllianceTargetMissing=60,AllianceTargetAllied=61,AllianceCapacity=64,
    InvitationWarRestricted=94,DissolutionCastleRestricted=107
};
enum class MembershipEvent : std::uint8_t {
    MemberSeceded=32,Seceded=33,MemberRemoved=35,Removed=36,GuildDissolved=43,DissolutionCompleted=44
};
enum class PresentationChange : std::uint8_t { Cleared=0,LevelChanged=1 };
}}

namespace main_to_client { namespace guild_interaction {
constexpr std::uint8_t invitationTargetBlocked=11;
}}

struct GuildInvitationAnswer {
    std::uint32_t guildId=0,inviterId=0;
    std::uint8_t accepted=0;
};
struct GuildAllianceCommand {
    std::string guildName;
    std::int32_t period=0;
};
struct GuildAllianceAnswer {
    std::uint32_t issuerId=0,expiration=0;
    bool accepted=false;
};
bool DecodeGuildAllianceCommand(const std::uint8_t* text,std::size_t size,const std::string& configured,
    GuildAllianceCommand& command);
bool DecodeGuildAllianceAnswer(std::uint8_t row,const std::uint8_t* data,std::size_t size,GuildAllianceAnswer& answer);
struct GuildTitleCommand {
    std::string selector;
    std::string title;
};
bool DecodeGuildTitleCommand(const std::uint8_t* text, std::size_t size,
    const std::string& configured, GuildTitleCommand& command);
struct GuildAppointmentCommand {
    std::string targetName;
    std::string selector;
};
bool DecodeGuildAppointmentCommand(const std::uint8_t* text, std::size_t size,
    const std::string& configured, GuildAppointmentCommand& command);
bool IsValidGuildTitle(const std::string& title, int country);
struct GuildInvitationReply {
    std::uint32_t actorId=0,guildId=0;
    std::int32_t error=0;
};
struct GuildCreationCooldownReply {
    std::uint32_t actorId=0,offenderId=0;
    std::int32_t deadline=0;
};
struct GuildCreationNameReply {
    std::uint32_t actorId=0;
    std::uint8_t result=0;
    std::string name;
};
bool DecodeGuildCreationCooldownReply(const std::uint8_t* frame,std::size_t size,GuildCreationCooldownReply& reply);
bool DecodeGuildCreationNameReply(const std::uint8_t* frame,std::size_t size,GuildCreationNameReply& reply);
std::string DecodeGuildCreationName(std::uint8_t row,const std::uint8_t* data,std::size_t size);
bool IsValidGuildCreationName(const std::string& name,int country);
bool DecodeGuildMemberCommand(const std::uint8_t* text,std::size_t size,
    const std::string& configured,std::string& target);
bool IsGuildCommand(const std::uint8_t* text,std::size_t size,const std::string& configured);
bool DecodeGuildInvitationAnswer(std::uint8_t row,const std::uint8_t* data,std::size_t size,
    GuildInvitationAnswer& result);
bool DecodeGuildInvitationReply(const std::uint8_t* frame,std::size_t size,GuildInvitationReply& result);
bool DecodeGuildTodayMessage(std::uint8_t row, const std::uint8_t* data, std::size_t size, std::string& message);
bool IsValidGuildTodayMessage(const std::string& message, int country);
bool DecodeGuildRankPermissions(std::uint8_t row, const std::uint8_t* data, std::size_t size,
    std::array<std::int32_t,5>& permissions);

enum class GuildDecodeStatus { Complete,Malformed,UnsupportedCastle };
// Atomic cursor/result on failure. The caller passes the cursor after buff rows
// and checks that the returned cursor is the actual end of its load payload.
// Storage-bound malformed rejections are not matching-Original crash parity.
GuildDecodeStatus DecodeGuildTrailer(const std::uint8_t*& cursor,const std::uint8_t* end,
    GuildLoadTrailer& result,GuildLoadSource source=GuildLoadSource::Character);

using GuildPacket=std::vector<std::uint8_t>;
GuildPacket EncodeGuildAlliance(const GuildAllianceSnapshot& alliance);
GuildPacket EncodeGuildAllianceOffer(std::uint32_t issuerId,const std::string& guildName,std::uint32_t expiration);
GuildPacket EncodeGuildAllianceAcknowledgment(const std::string& guildName);
GuildPacket EncodeGuildAllianceDeclined(const std::string& guildName);
GuildPacket EncodeGuildAllianceJoined(const std::string& issuerName,const GuildAllianceDescriptor& member,
    std::uint32_t expiration);
std::array<std::uint8_t,5> EncodeGuildAllianceExpired();
std::array<std::uint8_t,11> EncodeGuildAllianceCreate(std::uint32_t allianceId,std::uint32_t expiration);
std::array<std::uint8_t,12> EncodeGuildAllianceJoin(std::uint32_t allianceId,std::uint32_t guildId,std::uint8_t slot);
std::array<std::uint8_t,7> EncodeGuildAllianceDelete(std::uint32_t allianceId);
GuildPacket EncodeGuildCreationPrompt(main_to_client::guild_message::Mode mode);
GuildPacket EncodeGuildCreationAdmitted();
GuildPacket EncodeGuildCreationConsent(const std::string& name,std::uint8_t consent);
GuildPacket EncodeGuildCreated(const std::string& name);
GuildPacket EncodeGuildCreationCooldown(std::uint32_t actorId,const std::vector<std::uint32_t>& partyRoster);
GuildPacket EncodeGuildCreationNameRequest(std::uint32_t actorId,const std::string& name);
GuildPacket EncodeGuildCreationWrite(std::uint32_t guildId,const std::string& name);
GuildPacket EncodeGuildInvitationAcknowledgment(const std::string& name);
GuildPacket EncodeGuildInvitation(std::uint32_t guildId,std::uint32_t inviterId,const std::string& guildName);
GuildPacket EncodeGuildInvitationDeclined(const std::string& name);
GuildPacket EncodeGuildMemberAdded(const std::string& name,std::uint8_t level);
GuildPacket EncodeGuildInvitationDatabaseError(const std::string& name,std::int32_t error);
GuildPacket EncodeGuildInvitationTargetBlocked();
std::array<std::uint8_t,15> EncodeGuildInvitationRequest(std::uint32_t actorId,std::uint32_t playerId,std::uint32_t guildId);
std::array<std::uint8_t,11> EncodeGuildMemberWrite(std::uint32_t guildId,std::uint32_t playerId);
GuildPacket EncodeGuildInfo(const GuildInfo& info);
GuildPacket EncodeGuildStatus(const GuildInfo& info);
GuildPacket EncodeGuildPermissions(const std::array<std::int32_t,5>& permissions);
std::array<std::uint8_t,5> EncodeGuildRankPermissionsChanged();
std::array<std::uint8_t,27> EncodeGuildRankPermissionsWrite(std::uint32_t guildId,
    const std::array<std::int32_t,5>& permissions);
std::array<std::uint8_t,9> EncodeGuildExperienceContributed(std::uint32_t amount);
std::array<std::uint8_t,15> EncodeGuildExperienceWrite(std::uint32_t guildId, std::uint32_t playerId, std::uint32_t amount);
GuildPacket EncodeGuildError(main_to_client::guild_message::Error error);
GuildPacket EncodeGuildAppointmentNotice(const std::string& name, std::uint8_t rank);
std::array<std::uint8_t,9> EncodeGuildAppointmentReservation(std::uint32_t date);
std::array<std::uint8_t,12> EncodeGuildAppointmentWrite(std::uint32_t playerId,std::uint8_t rank,std::uint32_t date);
GuildPacket EncodeGuildTodayMessage(const std::string& message);
std::array<std::uint8_t,5> EncodeGuildConnectTellResult(bool changed);
using GuildTitleNotice = std::array<std::uint8_t, 7 + guild_limits::title>;
using GuildTitleWrite = std::array<std::uint8_t, 9 + guild_limits::title>;
std::size_t EncodeGuildTitleNotice(std::uint8_t rank, const std::string& title, GuildTitleNotice& frame);
std::size_t EncodeGuildTitleWrite(std::uint32_t guildId, std::uint8_t rank, const std::string& title, GuildTitleWrite& frame);
using GuildTodayMessageWrite = std::array<std::uint8_t, 8 + guild_limits::todayMessage>;
std::size_t EncodeGuildTodayMessageWrite(std::uint32_t guildId, const std::string& message, GuildTodayMessageWrite& frame);
GuildPacket EncodeGuildJoined(const std::string& name,std::uint8_t level);
GuildPacket EncodeGuildLeft(const std::string& name);
GuildPacket EncodeGuildSecessionResult();
GuildPacket EncodeGuildMemberSeceded(const std::string& name);
GuildPacket EncodeGuildMemberRemoved(const std::string& name);
GuildPacket EncodeGuildRemovalResult();
std::array<std::uint8_t,5> EncodeGuildDissolutionEvent(bool completed);
GuildPacket EncodeGuildPresentation(std::uint32_t actorId,const GuildPresentation& presentation,
    main_to_client::guild_message::PresentationChange change);
std::array<std::uint8_t,11> EncodeGuildSecessionWrite(std::uint32_t playerId,std::uint32_t deadline);
std::array<std::uint8_t,11> EncodeGuildDissolutionWrite(std::uint32_t leaderId,std::uint32_t deadline);

} // namespace protocol
} // namespace mainsvrt
