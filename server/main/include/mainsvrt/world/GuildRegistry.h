#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace mainsvrt {
namespace guild_limits {
// Object storage bounds, not a claim that the Original bounds-checks strcpy.
constexpr std::size_t name=16,title=14,todayMessage=180,memberName=19,members=255;
constexpr std::uint32_t idleMilliseconds=600000;
constexpr std::size_t temporaryMembers=10;
constexpr std::size_t allianceGuilds=8,allianceFounderName=18;
}

enum class GuildLoadSource { Character, Castle };
struct GuildMemberSnapshot {
    std::uint32_t playerId=0;
    std::string name;
    std::uint16_t contribution=0;
    std::uint8_t rank=0,connectTell=0;
    std::int32_t date=0;
};
struct GuildAllianceDescriptor {
    std::uint32_t guildId=0;
    std::string guildName,founderName;
};
struct GuildAllianceSnapshot {
    std::int32_t expiration=0;
    std::vector<GuildAllianceDescriptor> guilds;
};
struct GuildSnapshot {
    std::uint32_t id=0;
    std::string name,todayMessage;
    std::array<std::string,6> titles;
    std::array<std::int32_t,5> permissions{{3,1,1,0,0}};
    std::int32_t date=0,experience=0;
    std::uint32_t allianceId=0;
    std::vector<GuildMemberSnapshot> members;
    GuildAllianceSnapshot alliance;
};
struct GuildLoadTrailer {
    std::uint32_t id=0;
    bool hasSnapshot=false;
    GuildSnapshot snapshot;
};
struct GuildMemberInfo {
    std::uint32_t playerId=0;
    std::string name;
    std::uint8_t rank=0,onlineLevel=0;
};
struct GuildInfo {
    std::uint32_t id=0;
    std::string name,todayMessage;
    std::array<std::string,6> titles;
    std::array<std::int32_t,5> permissions{};
    std::uint8_t level=1;
    std::int32_t contribution=0,experience=0,statusValue=0,date=0;
    std::vector<GuildMemberInfo> members;
};
struct GuildPresentation {
    std::uint32_t guildId=0;
    std::uint8_t level=0,memberRank=0;
    std::int32_t metadata=0;
    std::string guildName,title;
    bool showNames=false;
};
struct GuildLoadRequest {
    std::uint32_t loadId=0;
    bool allianceDetails=false;
};
enum class GuildInstallStatus { Installed,AlreadyCached,Malformed,UnsupportedCastle };
struct GuildInstallResult {
    GuildInstallStatus status=GuildInstallStatus::Malformed;
    std::vector<std::uint32_t> duplicateMemberIds;
    std::uint32_t expiredAllianceId=0;
};
struct GuildAllianceExpiration {
    std::uint32_t id=0;
    std::vector<std::uint32_t> recipients;
};
enum class GuildAllianceStatus {
    Quiet,Offered,Declined,Joined,MissingGuild,NotLeader,GuildLevel,FounderOnly,
    Duration,TargetMissing,TargetAllied,Capacity
};
struct GuildAllianceOffer {
    GuildAllianceStatus status=GuildAllianceStatus::Quiet;
    std::uint32_t targetSession=0,expiration=0;
    std::string issuerName,targetName;
};
struct GuildAllianceDecision {
    GuildAllianceStatus status=GuildAllianceStatus::Quiet;
    std::uint32_t issuerSession=0,expiration=0;
    std::uint8_t slot=0;
    bool founded=false;
    GuildAllianceDescriptor issuer,member;
    std::vector<std::uint32_t> foundingRecipients,memberRecipients,allianceRecipients;
};
enum class GuildAssociationStatus { Associated,MissingGuild,MissingMember,AlreadyOnlineUnresolved };
struct GuildAssociationResult {
    GuildAssociationStatus status=GuildAssociationStatus::MissingGuild;
    GuildPresentation presentation;
    GuildInfo info;
    std::vector<std::uint32_t> joinRecipients;
    bool connectTell=false;
};
struct GuildLeaveResult {
    bool left=false,memberMissing=false,sessionMismatch=false;
    std::string name;
    std::vector<std::uint32_t> recipients;
    bool connectTell=false;
};

struct GuildInvitationContext {
    bool guildFound=false,memberFound=false,permitted=false,capacityReached=false;
    std::uint32_t inviterSessionId=0;
    std::string guildName;
};
enum class GuildMemberAddStatus { Added,MissingGuild,DuplicateMember,InvalidInput };
struct GuildMemberAddResult {
    GuildMemberAddStatus status=GuildMemberAddStatus::MissingGuild;
    GuildAssociationResult association;
    std::vector<std::uint32_t> recipients;
};

enum class GuildSecessionStatus { Seceded,MissingGuild,MissingMember,MasterRefused,SessionMismatch };
struct GuildLevelUpdate {
    std::uint32_t sessionId=0;
    std::uint8_t level=0;
    bool showNames=false,sightChanged=false;
};
struct GuildSecessionResult {
    GuildSecessionStatus status=GuildSecessionStatus::MissingGuild;
    std::vector<std::uint32_t> recipients;
    std::vector<GuildLevelUpdate> levelUpdates;
};
enum class GuildRemovalStatus { Removed,MissingGuild,MissingMember,NotPermitted,MissingTarget,LeaderProtected };
struct GuildRemovalResult {
    GuildRemovalStatus status = GuildRemovalStatus::MissingGuild;
    std::uint32_t targetId = 0, targetSession = 0;
    bool lastLinked = false;
    std::vector<std::uint32_t> recipients;
    std::vector<GuildLevelUpdate> levelUpdates;
};
enum class GuildPermissionResult { Allowed,NoGuild,NotLeader };
enum class GuildDissolutionStatus { Dissolved,MissingGuild,MissingMember,NotLeader,CastleRestricted };
struct GuildDissolutionResult {
    GuildDissolutionStatus status = GuildDissolutionStatus::MissingGuild;
    std::vector<std::uint32_t> recipients;
};
struct GuildCreationLink {
    std::uint32_t playerId=0,sessionId=0;
    std::uint8_t level=0;
};
struct GuildPromotionResult {
    bool promoted=false;
    GuildInfo info;
    std::vector<GuildPresentation> presentations;
};
enum class GuildConnectTellStatus { Changed,Unchanged,MissingGuild,MissingMember };
struct GuildConnectTellResult {
    GuildConnectTellStatus status=GuildConnectTellStatus::MissingGuild;
    std::vector<std::uint32_t> recipients;
};
enum class GuildTodayMessageStatus { Changed, MissingGuild, MissingMember, NotPermitted, InvalidText };
struct GuildTodayMessageResult {
    GuildTodayMessageStatus status = GuildTodayMessageStatus::MissingGuild;
    std::vector<std::uint32_t> recipients;
};
enum class GuildTitleChangeStatus { Changed, MissingGuild, MissingMember, NotPermitted, UnknownRank, InvalidTitle };
struct GuildTitleChangeResult {
    GuildTitleChangeStatus status = GuildTitleChangeStatus::MissingGuild;
    std::uint8_t rank = 0;
    std::uint8_t missingLanguageMask = 0;
    bool sightUpdate = false;
    std::vector<std::uint32_t> recipients;
    std::vector<std::uint32_t> affected;
};
enum class GuildAppointmentStatus {
    Changed, MissingGuild, MissingMember, NotPermitted, MissingTarget, LeaderProtected,
    Reserved, UnknownRank, UnchangedRank, RegularCapacity, RoleCapacity
};
struct GuildAppointmentResult {
    GuildAppointmentStatus status = GuildAppointmentStatus::MissingGuild;
    std::uint32_t targetId = 0;
    std::uint32_t targetSession = 0;
    std::uint32_t date = 0;
    std::uint8_t rank = 0;
    std::uint8_t missingLanguageMask = 0;
    std::string targetName, title;
    std::vector<std::uint32_t> recipients;
    std::vector<GuildLevelUpdate> levelUpdates;
};
enum class GuildExperienceStatus { Added, MissingGuild, NoExperience, InvalidAmount, GuildFull };
struct GuildExperienceResult {
    GuildExperienceStatus status = GuildExperienceStatus::MissingGuild;
    std::uint32_t amount = 0;
    std::vector<GuildLevelUpdate> levelUpdates;
};

// Values own decoded snapshots, never player pointers. The caller serializes all
// access under its existing registry/session lock and owns live player lifetimes.
// Member rank/presentation are separate from the saved combat/general role.
class GuildRegistry {
public:
    GuildLoadRequest SelectLoad(std::uint32_t requestedId,std::uint32_t now);
    GuildInstallResult Install(const GuildSnapshot& snapshot,bool novice=false,
                               GuildLoadSource source=GuildLoadSource::Character,std::int32_t wallTime=0);
    const GuildAllianceSnapshot* GetAlliance(std::uint32_t guildId) const;
    std::vector<GuildAllianceExpiration> ExpireAlliances(std::uint32_t wallTime);
    GuildAllianceOffer ProposeAlliance(std::uint32_t guildId,std::uint32_t playerId,std::uint32_t sessionId,
        const std::string& targetName,std::int32_t period,std::int32_t wallTime,bool novice);
    GuildAllianceDecision AnswerAlliance(std::uint32_t guildId,std::uint32_t playerId,std::uint32_t sessionId,
        std::uint32_t issuerId,std::uint32_t expiration,bool accepted,std::int32_t wallTime,bool novice);
    GuildAssociationResult Associate(std::uint32_t guildId,std::uint32_t playerId,
                                     std::uint32_t sessionId,std::uint8_t level);
    GuildInvitationContext InspectInvitation(std::uint32_t guildId,std::uint32_t inviterId) const;
    GuildMemberAddResult AddInvitedMember(std::uint32_t guildId,std::uint32_t playerId,
        std::uint32_t sessionId,const std::string& name,std::uint8_t level,std::uint16_t contribution);
    GuildLeaveResult Leave(std::uint32_t guildId,std::uint32_t playerId,
                           std::uint32_t sessionId,std::uint32_t now);
    //413E30 removes membership; Leave above only detaches a logged-out player.
    GuildSecessionResult Secede(std::uint32_t guildId,std::uint32_t playerId,
                                std::uint32_t sessionId,std::uint32_t now,bool novice=false);
    GuildRemovalResult Remove(std::uint32_t guildId,std::uint32_t playerId,std::uint32_t sessionId,
                              const std::string& targetName,bool novice);
    GuildDissolutionResult Dissolve(std::uint32_t guildId,std::uint32_t playerId,std::uint32_t sessionId,
                                    bool castleRestricted,std::uint32_t now);
    GuildPromotionResult Promote(const GuildSnapshot& snapshot,const std::vector<GuildCreationLink>& links,bool novice);
    bool HasName(const std::string& name) const;
    // The Original reads a linked player's live level; its owner projects level
    // changes explicitly so const GetInfo never reaches back into session state.
    bool UpdateLevel(std::uint32_t guildId,std::uint32_t playerId,
                     std::uint32_t sessionId,std::uint8_t level);
    bool GetInfo(std::uint32_t guildId,GuildInfo& result) const;
    std::vector<std::uint32_t> ChatRecipients(std::uint32_t guildId, std::uint32_t playerId,
        std::uint32_t sessionId,bool alliance=false) const;
    bool RenameMember(std::uint32_t guildId,std::uint32_t playerId,const std::string& name);
    std::vector<std::uint32_t> RenameGuild(std::uint32_t guildId, std::uint32_t playerId, const std::string& name);
    // Caller supplies its associated guild context. The recovered permission
    // check itself is PID==GID, independently of the member's rank/combat role.
    GuildPermissionResult ReadPermissions(std::uint32_t guildId,std::uint32_t playerId,
                                          std::array<std::int32_t,5>& result) const;
    GuildPermissionResult UpdateRankPermissions(std::uint32_t guildId, std::uint32_t playerId,
        std::uint32_t sessionId, const std::array<std::int32_t,5>& permissions);
    GuildTodayMessageResult UpdateTodayMessage(std::uint32_t guildId, std::uint32_t playerId,
        std::uint32_t sessionId, const std::string& message, bool validText);
    const std::string* FindTodayMessage(std::uint32_t guildId) const;
    GuildConnectTellResult SetConnectTell(std::uint32_t guildId,std::uint32_t playerId,
        std::uint32_t sessionId,bool enabled);
    GuildTitleChangeResult UpdateTitle(std::uint32_t guildId, std::uint32_t playerId, std::uint32_t sessionId,
        const std::string& selector, const std::string& title, const std::array<const std::string*,6>& defaults);
    GuildAppointmentResult Appoint(std::uint32_t guildId, std::uint32_t playerId, std::uint32_t sessionId,
        const std::string& targetName, const std::string& selector, const std::array<const std::string*,6>& defaults,
        std::uint32_t now, bool novice);
    GuildExperienceResult ContributeExperience(std::uint32_t guildId, std::uint64_t balance, std::uint64_t threshold,
        bool tenthOfThreshold, bool novice);
    bool Contains(std::uint32_t guildId) const;
    std::uint32_t IdleDeadline(std::uint32_t guildId) const;
    //411843/411846: expire only when unsigned deadline<now, not at equality.
    std::vector<std::uint32_t> Expire(std::uint32_t now);
    void Clear();
private:
    struct SignedIdLess {
        bool operator()(std::uint32_t a,std::uint32_t b) const noexcept {
            return (a^0x80000000u)<(b^0x80000000u);
        }
    };
    struct Member {
        GuildMemberSnapshot saved;
        std::uint32_t sessionId=0;
        std::uint8_t level=0;
    };
    using Members = std::map<std::uint32_t,Member,SignedIdLess>;
    struct PendingAllianceProposal {
        std::uint32_t issuerSession=0,targetSession=0,expiration=0;
    };
    struct State {
        GuildSnapshot snapshot;
        Members members;
        std::map<std::uint32_t,PendingAllianceProposal> allianceProposals;
        std::int32_t contribution=0;
        std::uint8_t level=1;
        std::uint32_t idleDeadline=0;
        std::size_t online=0;
    };
    static void EraseMember(State& state,Members::iterator target,bool novice,std::vector<GuildLevelUpdate>& updates);
    static GuildInfo Info(const State& state);
    static std::uint32_t FindLeaderSession(const State& state);
    static void AppendMemberSessions(const State& state,std::vector<std::uint32_t>& result);
    void AppendAllianceRecipients(const GuildAllianceSnapshot& alliance,std::vector<std::uint32_t>& result) const;
    GuildAllianceDescriptor* FindAllianceDescriptor(std::uint32_t guildId);
    std::map<std::uint32_t,State,SignedIdLess> guilds_;
    std::map<std::uint32_t,GuildAllianceSnapshot,SignedIdLess> alliances_;
};

} // namespace mainsvrt
