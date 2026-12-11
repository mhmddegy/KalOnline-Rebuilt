#include "mainsvrt/world/GuildRegistry.h"
#include "mainsvrt/world/CharacterExperience.h"

#include <algorithm>
#include <cstring>
#include <utility>

namespace mainsvrt {
namespace {
std::int32_t SignedBits(std::uint32_t value)
{
    std::int32_t result;
    std::memcpy(&result,&value,sizeof(result));
    return result;
}
bool TextFits(const std::string& text,std::size_t maximum)
{
    return text.size()<=maximum && text.find('\0')==std::string::npos;
}
bool SnapshotFits(const GuildSnapshot& snapshot)
{
    if(!snapshot.id || snapshot.members.size()>guild_limits::members ||
       !TextFits(snapshot.name,guild_limits::name) ||
       !TextFits(snapshot.todayMessage,guild_limits::todayMessage))return false;
    for(const auto& title:snapshot.titles)if(!TextFits(title,guild_limits::title))return false;
    for(const auto& member:snapshot.members)if(!TextFits(member.name,guild_limits::memberName))return false;
    const auto& allies=snapshot.alliance.guilds;
    if(allies.size()>guild_limits::allianceGuilds ||
       (!allies.empty() && allies.front().guildId!=snapshot.allianceId))return false;
    for(auto entry=allies.begin();entry!=allies.end();++entry){
        if(!entry->guildId || !TextFits(entry->guildName,guild_limits::name) ||
           !TextFits(entry->founderName,guild_limits::allianceFounderName) ||
           std::any_of(allies.begin(),entry,[&](const auto& prior){return prior.guildId==entry->guildId;}))return false;
    }
    return true;
}
bool ContainsAllianceGuild(const GuildAllianceSnapshot& alliance,std::uint32_t guildId)
{
    return std::any_of(alliance.guilds.begin(),alliance.guilds.end(),
        [guildId](const auto& entry){return entry.guildId==guildId;});
}
bool HasGuildPermission(std::uint8_t rank, const std::array<std::int32_t,5>& permissions, std::uint32_t mask)
{
    return rank == 1 || (rank >= 2 && rank <= 6 && (permissions[rank - 2] & mask));
}
std::uint8_t ResolveGuildRank(const std::string& selector, const std::array<const std::string*,6>& defaults,
    const std::array<std::string,6>& titles, std::uint8_t& missingLanguageMask)
{
    for (std::size_t index = 0; index != defaults.size(); ++index) {
        const bool digitMatches = selector.size() == 1 && selector.front() == '1' + static_cast<int>(index);
        if (!digitMatches && !defaults[index]) missingLanguageMask |= static_cast<std::uint8_t>(1u << index);
        if (digitMatches || (defaults[index] ? selector == *defaults[index] : selector.empty()) ||
            selector == titles[index]) return static_cast<std::uint8_t>(index + 1);
    }
    return 0;
}
std::int32_t AddContribution(std::int32_t total,std::uint16_t value)
{
    //411Fxx adds DWORDs before its signed comparison with2000000000.
    const auto amount=static_cast<std::uint32_t>(value)*10000u;
    const auto candidate=SignedBits(static_cast<std::uint32_t>(total)+amount);
    return candidate<=2000000000 ? candidate : 2000000000;
}
std::uint8_t Tier(std::int32_t value,const std::array<std::int32_t,3>& thresholds)
{
    return static_cast<std::uint8_t>(1+(value>=thresholds[0])+(value>=thresholds[1])+(value>=thresholds[2]));
}
std::uint8_t GuildLevel(std::int32_t experience,std::int32_t contribution,bool novice)
{
    const auto exp=Tier(experience,novice?std::array<std::int32_t,3>{{1,2,3}}:
        std::array<std::int32_t,3>{{2400000,7800000,16000000}});
    const auto points=Tier(contribution,novice?std::array<std::int32_t,3>{{10000,20000,30000}}:
        std::array<std::int32_t,3>{{1200000,2600000,4000000}});
    return (std::min)(exp,points);
}
std::uint8_t UpdatedGuildLevel(std::int32_t experience,std::int32_t contribution,
                                    std::uint8_t previous,bool novice)
{
    const auto points=Tier(contribution,novice?std::array<std::int32_t,3>{{10000,20000,30000}}:
        std::array<std::int32_t,3>{{1200000,2600000,4000000}});
    const auto combined=GuildLevel(experience,contribution,novice);
    //416B20/416BF0 deliberately return the contribution tier on this branch.
    return previous>combined?points:combined;
}
unsigned GuildLevelFlags(std::uint8_t level)
{
    switch(level){case 2:return 1;case 3:return 3;case 4:return 15;default:return 0;}
}
} // namespace

GuildLoadRequest GuildRegistry::SelectLoad(std::uint32_t requestedId,std::uint32_t now)
{
    if(!requestedId)return {};
    const auto found=guilds_.find(requestedId);
    if(found==guilds_.end()){
        const auto known=std::any_of(alliances_.begin(),alliances_.end(),[requestedId](const auto& alliance){
            return ContainsAllianceGuild(alliance.second,requestedId);
        });
        return {requestedId,!known};
    }
    if(found->second.idleDeadline)found->second.idleDeadline=now+guild_limits::idleMilliseconds;
    return {};
}

GuildInstallResult GuildRegistry::Install(const GuildSnapshot& snapshot,bool novice,GuildLoadSource source,
                                          std::int32_t wallTime)
{
    GuildInstallResult result;
    if(source==GuildLoadSource::Castle){result.status=GuildInstallStatus::UnsupportedCastle;return result;}
    if(!SnapshotFits(snapshot))return result;
    if(Contains(snapshot.id)){result.status=GuildInstallStatus::AlreadyCached;return result;}
    State state;
    state.snapshot=snapshot;
    std::vector<GuildMemberSnapshot>{}.swap(state.snapshot.members);
    state.snapshot.alliance={};
    for(const auto& member:snapshot.members){
        if(!state.members.emplace(member.playerId,Member{member,0,0}).second){
            result.duplicateMemberIds.push_back(member.playerId);
            continue;
        }
        if(member.rank<6)state.contribution=AddContribution(state.contribution,member.contribution);
    }
    state.level=GuildLevel(snapshot.experience,state.contribution,novice);
    const auto allianceId=snapshot.allianceId;
    auto alliance=alliances_.find(allianceId);
    bool installedAlliance=false;
    if(alliance==alliances_.end() && !snapshot.alliance.guilds.empty()){
        if(snapshot.alliance.expiration<=wallTime)result.expiredAllianceId=allianceId;
        else{
            auto ordered=snapshot.alliance;
            // 419690 inserts every subsequent descriptor immediately behind the head.
            std::reverse(ordered.guilds.begin()+1,ordered.guilds.end());
            alliance=alliances_.emplace(allianceId,std::move(ordered)).first;
            installedAlliance=true;
        }
    }
    if(alliance==alliances_.end() || !ContainsAllianceGuild(alliance->second,snapshot.id))state.snapshot.allianceId=0;
    try {
        guilds_.emplace(snapshot.id,std::move(state));
    } catch (...) {
        if(installedAlliance)alliances_.erase(alliance);
        throw;
    }
    result.status=GuildInstallStatus::Installed;
    return result;
}

const GuildAllianceSnapshot* GuildRegistry::GetAlliance(std::uint32_t guildId) const
{
    const auto guild=guilds_.find(guildId);
    if(guild==guilds_.end() || !guild->second.snapshot.allianceId)return nullptr;
    const auto alliance=alliances_.find(guild->second.snapshot.allianceId);
    return alliance==alliances_.end()?nullptr:&alliance->second;
}

std::uint32_t GuildRegistry::FindLeaderSession(const State& state)
{
    const auto leader=std::find_if(state.members.begin(),state.members.end(),
        [](const auto& entry){return entry.second.saved.rank==1;});
    return leader==state.members.end()?0:leader->second.sessionId;
}

void GuildRegistry::AppendMemberSessions(const State& state,std::vector<std::uint32_t>& result)
{
    for(const auto& member:state.members){
        if(member.second.sessionId)result.push_back(member.second.sessionId);
    }
}

GuildAllianceOffer GuildRegistry::ProposeAlliance(std::uint32_t guildId,std::uint32_t playerId,
    std::uint32_t sessionId,const std::string& targetName,std::int32_t period,std::int32_t wallTime,bool novice)
{
    using Status=GuildAllianceStatus;
    GuildAllianceOffer result;
    const auto source=guilds_.find(guildId);
    if(source==guilds_.end() || !sessionId)return result;
    const auto& issuer=source->second;
    const auto owner=issuer.members.find(playerId);
    if(owner==issuer.members.end() || owner->second.sessionId!=sessionId)return result;
    result.status=Status::NotLeader;
    if(guildId!=playerId)return result;
    result.status=Status::GuildLevel;
    if(!(GuildLevelFlags(issuer.level)&8))return result;

    const auto* alliance=GetAlliance(guildId);
    if(issuer.snapshot.allianceId){
        result.status=Status::FounderOnly;
        if(!alliance || issuer.snapshot.allianceId!=guildId)return result;
        result.status=Status::Capacity;
        if(alliance->guilds.size()>=guild_limits::allianceGuilds)return result;
        result.expiration=static_cast<std::uint32_t>(alliance->expiration);
    }else{
        result.status=Status::Duration;
        const auto expiration=static_cast<std::int64_t>(wallTime)+static_cast<std::int64_t>(period)*(novice?3600:86400);
        if(period<1 || period>15 || expiration>INT32_MAX)return result;
        result.expiration=static_cast<std::uint32_t>(expiration);
    }

    const auto destination=std::find_if(guilds_.begin(),guilds_.end(),
        [&](const auto& guild){return guild.second.snapshot.name==targetName;});
    result.status=Status::TargetMissing;
    if(destination==guilds_.end() || destination==source)return result;
    auto& target=destination->second;
    result.status=Status::TargetAllied;
    if(target.snapshot.allianceId || (alliance && ContainsAllianceGuild(*alliance,target.snapshot.id)))return result;
    result.status=Status::TargetMissing;
    result.targetSession=FindLeaderSession(target);
    if(!result.targetSession)return result;
    result.issuerName=issuer.snapshot.name;
    result.targetName=target.snapshot.name;
    target.allianceProposals[guildId]={sessionId,result.targetSession,result.expiration};
    result.status=Status::Offered;
    return result;
}

GuildAllianceDecision GuildRegistry::AnswerAlliance(std::uint32_t guildId,std::uint32_t playerId,
    std::uint32_t sessionId,std::uint32_t issuerId,std::uint32_t expiration,bool accepted,std::int32_t wallTime,bool novice)
{
    using Status=GuildAllianceStatus;
    GuildAllianceDecision result;
    const auto linked=guilds_.find(guildId);
    if(linked==guilds_.end() || !sessionId)return result;
    auto& target=linked->second;
    const auto owner=target.members.find(playerId);
    if(owner==target.members.end() || owner->second.sessionId!=sessionId)return result;
    result.status=Status::NotLeader;
    if(guildId!=playerId)return result;
    result.status=Status::TargetAllied;
    if(target.snapshot.allianceId)return result;
    result.status=Status::TargetMissing;
    const auto source=guilds_.find(issuerId);
    if(source==guilds_.end() || source==linked)return result;
    auto& issuer=source->second;
    result.issuerSession=FindLeaderSession(issuer);
    if(!result.issuerSession)return result;
    result.status=Status::MissingGuild;
    if(!(GuildLevelFlags(issuer.level)&8))return result;

    const auto alliance=alliances_.find(issuerId);
    result.founded=!issuer.snapshot.allianceId;
    result.expiration=expiration;
    if(!result.founded){
        result.status=Status::FounderOnly;
        if(issuer.snapshot.allianceId!=issuerId || alliance==alliances_.end())return result;
        result.status=Status::TargetAllied;
        if(ContainsAllianceGuild(alliance->second,guildId))return result;
        result.status=Status::Capacity;
        if(alliance->second.guilds.size()>=guild_limits::allianceGuilds)return result;
        result.expiration=static_cast<std::uint32_t>(alliance->second.expiration);
    }else{
        result.status=Status::Duration;
        const auto date=SignedBits(expiration);
        if(date<=wallTime || date>static_cast<std::int64_t>(wallTime)+(novice?54060:1296060))return result;
        result.status=Status::MissingGuild;
        if(alliance!=alliances_.end())return result;
    }
    result.status=Status::Quiet;
    const auto proposal=target.allianceProposals.find(issuerId);
    if(proposal==target.allianceProposals.end() || proposal->second.issuerSession!=result.issuerSession ||
       proposal->second.targetSession!=sessionId || proposal->second.expiration!=expiration)return result;

    result.member={guildId,target.snapshot.name,owner->second.saved.name};
    if(!accepted){
        target.allianceProposals.erase(proposal);
        result.status=Status::Declined;
        return result;
    }
    const auto issuerMember=issuer.members.find(issuerId);
    if(issuerMember==issuer.members.end() || issuerMember->second.sessionId!=result.issuerSession)return result;
    result.issuer={issuerId,issuer.snapshot.name,issuerMember->second.saved.name};
    GuildAllianceSnapshot next;
    if(result.founded){
        next={SignedBits(expiration),{result.issuer}};
        AppendMemberSessions(issuer,result.foundingRecipients);
    }else next=alliance->second;
    result.slot=static_cast<std::uint8_t>(next.guilds.size());
    next.guilds.insert(next.guilds.begin()+1,result.member);
    AppendMemberSessions(target,result.memberRecipients);
    for(const auto& descriptor:next.guilds){
        const auto member=guilds_.find(descriptor.guildId);
        if(member!=guilds_.end() && (member==source || member==linked || member->second.snapshot.allianceId==issuerId))
            AppendMemberSessions(member->second,result.allianceRecipients);
    }

    if(result.founded)alliances_.emplace(issuerId,std::move(next));
    else alliance->second=std::move(next);
    issuer.snapshot.allianceId=issuerId;
    target.snapshot.allianceId=issuerId;
    target.allianceProposals.clear();
    result.status=Status::Joined;
    return result;
}

GuildAllianceDescriptor* GuildRegistry::FindAllianceDescriptor(std::uint32_t guildId)
{
    const auto guild=guilds_.find(guildId);
    if(guild==guilds_.end() || !guild->second.snapshot.allianceId)return nullptr;
    auto& descriptors=alliances_.at(guild->second.snapshot.allianceId).guilds;
    const auto entry=std::find_if(descriptors.begin(),descriptors.end(),
        [guildId](const auto& descriptor){return descriptor.guildId==guildId;});
    return entry==descriptors.end()?nullptr:&*entry;
}

void GuildRegistry::AppendAllianceRecipients(const GuildAllianceSnapshot& alliance,
                                              std::vector<std::uint32_t>& result) const
{
    const auto allianceId=alliance.guilds.front().guildId;
    for(const auto& descriptor:alliance.guilds){
        const auto guild=guilds_.find(descriptor.guildId);
        if(guild==guilds_.end() || guild->second.snapshot.allianceId!=allianceId)continue;
        AppendMemberSessions(guild->second,result);
    }
}

std::vector<GuildAllianceExpiration> GuildRegistry::ExpireAlliances(std::uint32_t wallTime)
{
    std::vector<GuildAllianceExpiration> expired;
    for(auto i=alliances_.begin();i!=alliances_.end();){
        const auto& alliance=i->second;
        if(static_cast<std::uint32_t>(alliance.expiration)>=wallTime){++i;continue;}
        GuildAllianceExpiration entry;
        entry.id=i->first;
        AppendAllianceRecipients(alliance,entry.recipients);
        expired.push_back(std::move(entry));
        for(const auto& descriptor:alliance.guilds){
            const auto guild=guilds_.find(descriptor.guildId);
            if(guild!=guilds_.end() && guild->second.snapshot.allianceId==i->first)guild->second.snapshot.allianceId=0;
        }
        i=alliances_.erase(i);
    }
    return expired;
}

GuildInfo GuildRegistry::Info(const State& state)
{
    GuildInfo result;
    result.id=state.snapshot.id;result.name=state.snapshot.name;
    result.todayMessage=state.snapshot.todayMessage;result.titles=state.snapshot.titles;
    result.permissions=state.snapshot.permissions;result.level=state.level;
    result.contribution=state.contribution;result.experience=state.snapshot.experience;
    result.date=state.snapshot.date;
    result.members.reserve(state.members.size());
    for(const auto& entry:state.members){
        const auto& member=entry.second;
        result.members.push_back({entry.first,member.saved.name,member.saved.rank,
            static_cast<std::uint8_t>(member.saved.connectTell && member.sessionId?member.level:0)});
    }
    return result;
}

GuildAssociationResult GuildRegistry::Associate(std::uint32_t guildId,std::uint32_t playerId,
                                               std::uint32_t sessionId,std::uint8_t level)
{
    GuildAssociationResult result;
    const auto guild=guilds_.find(guildId);
    if(guild==guilds_.end())return result;
    auto& state=guild->second;
    const auto found=state.members.find(playerId);
    if(found==state.members.end()){result.status=GuildAssociationStatus::MissingMember;return result;}
    auto& member=found->second;
    // The session owner already enforces unique loaded PIDs. Concurrent/repeated
    // association is an explicit unverified edge, not an invented Original error.
    if(!sessionId || member.sessionId){result.status=GuildAssociationStatus::AlreadyOnlineUnresolved;return result;}
    result.status=GuildAssociationStatus::Associated;
    auto& presentation=result.presentation;
    presentation.guildId=guildId;presentation.level=state.level;
    presentation.memberRank=member.saved.rank;presentation.metadata=state.snapshot.date;
    presentation.guildName=state.snapshot.name;
    const auto title=member.saved.rank>=1 && member.saved.rank<=5?member.saved.rank-1:5;
    presentation.title=state.snapshot.titles[title];
    presentation.showNames=member.saved.rank<6 && state.level>=2 && state.level<=4;
    result.connectTell=member.saved.connectTell!=0;
    if(result.connectTell){
        for(const auto& other:state.members)
            if(other.first!=playerId && other.second.sessionId)result.joinRecipients.push_back(other.second.sessionId);
    }
    result.info=Info(state);
    for(auto& projected:result.info.members)
        if(projected.playerId==playerId)projected.onlineLevel=result.connectTell?level:0;
    // Commit the linkage after all owning result allocations have succeeded.
    member.sessionId=sessionId;member.level=level;++state.online;state.idleDeadline=0;
    return result;
}

GuildInvitationContext GuildRegistry::InspectInvitation(std::uint32_t guildId,std::uint32_t inviterId) const
{
    GuildInvitationContext result;
    const auto guild=guilds_.find(guildId);
    if(guild==guilds_.end())return result;
    const auto& state=guild->second;
    result.guildFound=true;result.guildName=state.snapshot.name;
    std::size_t temporary=0;
    for(const auto& entry:state.members)if(entry.second.saved.rank==6)++temporary;
    result.capacityReached=temporary>=guild_limits::temporaryMembers; //413DB0 counts offline temporary members too.
    const auto member=state.members.find(inviterId);
    if(member==state.members.end())return result;
    result.memberFound=true;result.inviterSessionId=member->second.sessionId;
    const auto rank=member->second.saved.rank;
    result.permitted=rank==1 || (rank>=2 && rank<=6 && (state.snapshot.permissions[rank-2]&1)!=0);
    return result;
}

GuildMemberAddResult GuildRegistry::AddInvitedMember(std::uint32_t guildId,std::uint32_t playerId,
    std::uint32_t sessionId,const std::string& name,std::uint8_t level,std::uint16_t contribution)
{
    GuildMemberAddResult result;
    const auto guild=guilds_.find(guildId);
    if(guild==guilds_.end())return result;
    auto& state=guild->second;
    if(state.members.find(playerId)!=state.members.end()){
        result.status=GuildMemberAddStatus::DuplicateMember;return result;
    }
    if(!sessionId || state.members.size()>=guild_limits::members || !TextFits(name,guild_limits::memberName)){
        result.status=GuildMemberAddStatus::InvalidInput;return result;
    }
    Member member;member.saved.playerId=playerId;member.saved.name=name;
    member.saved.rank=6;member.saved.connectTell=1;member.saved.contribution=contribution;member.saved.date=0;
    const auto previousDeadline=state.idleDeadline;
    const auto inserted=state.members.emplace(playerId,std::move(member));
    try{
        result.recipients.reserve(state.online+1);
        for(const auto& entry:state.members)
            if(entry.first==playerId || entry.second.sessionId)result.recipients.push_back(entry.first==playerId?sessionId:entry.second.sessionId);
        result.association=Associate(guildId,playerId,sessionId,level);
        if(result.association.status!=GuildAssociationStatus::Associated){
            state.members.erase(inserted.first);result.status=GuildMemberAddStatus::InvalidInput;return result;
        }
    }catch(...){
        if(inserted.first->second.sessionId)--state.online;
        state.idleDeadline=previousDeadline;state.members.erase(inserted.first);throw;
    }
    //413C20 has no permission/capacity/request-token recheck before416570.
    //Rank6 contributes nothing to the guild tier even though its saved WORD is retained.
    result.status=GuildMemberAddStatus::Added;
    return result;
}

GuildLeaveResult GuildRegistry::Leave(std::uint32_t guildId,std::uint32_t playerId,
                                     std::uint32_t sessionId,std::uint32_t now)
{
    GuildLeaveResult result;
    const auto guild=guilds_.find(guildId);
    if(guild==guilds_.end())return result;
    auto& state=guild->second;
    const auto found=state.members.find(playerId);
    if(found==state.members.end()){result.memberMissing=true;return result;}
    auto& member=found->second;
    if(!sessionId || member.sessionId!=sessionId){result.sessionMismatch=true;return result;}
    result.name=member.saved.name;result.connectTell=member.saved.connectTell!=0;
    if(result.connectTell){
        for(const auto& other:state.members)
            if(other.first!=playerId && other.second.sessionId)result.recipients.push_back(other.second.sessionId);
    }
    if(playerId==guildId || member.saved.rank==1){
        state.allianceProposals.clear();
        for(auto& entry:guilds_){
            auto& proposals=entry.second.allianceProposals;
            const auto pending=proposals.find(guildId);
            if(pending!=proposals.end() && pending->second.issuerSession==sessionId)proposals.erase(pending);
        }
    }
    member.sessionId=0;member.level=0;--state.online;result.left=true;
    if(!state.online)state.idleDeadline=now+guild_limits::idleMilliseconds;
    return result;
}

GuildSecessionResult GuildRegistry::Secede(std::uint32_t guildId,std::uint32_t playerId,
                                         std::uint32_t sessionId,std::uint32_t now,bool novice)
{
    GuildSecessionResult result;
    const auto guild=guilds_.find(guildId);
    if(guild==guilds_.end())return result;
    auto& state=guild->second;
    const auto found=state.members.find(playerId);
    if(found==state.members.end()){result.status=GuildSecessionStatus::MissingMember;return result;}
    const auto& member=found->second;
    if(member.saved.rank==1){result.status=GuildSecessionStatus::MasterRefused;return result;}
    // Session identities replace Original retained player pointers. A stale
    // caller is an ownership failure, not a manufactured guild result code.
    if(!sessionId || member.sessionId!=sessionId){result.status=GuildSecessionStatus::SessionMismatch;return result;}
    for(const auto& entry:state.members)
        if(entry.first!=playerId && entry.second.sessionId)
            result.recipients.push_back(entry.second.sessionId); // No ConnectTell gate in413E30.
    EraseMember(state,found,novice,result.levelUpdates);
    if(!state.online)state.idleDeadline=now+guild_limits::idleMilliseconds;
    result.status=GuildSecessionStatus::Seceded;
    return result;
}

GuildRemovalResult GuildRegistry::Remove(std::uint32_t guildId,std::uint32_t playerId,std::uint32_t sessionId,
                                       const std::string& targetName,bool novice)
{
    using Status = GuildRemovalStatus;
    GuildRemovalResult result;
    const auto guild = guilds_.find(guildId);
    if (guild == guilds_.end()) return result;
    auto& state = guild->second;
    const auto author = state.members.find(playerId);
    result.status = Status::MissingMember;
    if (!sessionId || author == state.members.end() || author->second.sessionId != sessionId) return result;
    result.status = Status::NotPermitted;
    constexpr std::uint32_t removalPermission = 1u << 1;
    if (!HasGuildPermission(author->second.saved.rank,state.snapshot.permissions,removalPermission)) return result;
    const auto target = std::find_if(state.members.begin(),state.members.end(),
        [&](const auto& entry) { return entry.second.saved.name == targetName; });
    result.status = Status::MissingTarget;
    if (target == state.members.end()) return result;
    result.status = Status::LeaderProtected;
    if (target->second.saved.rank == 1) return result;

    result.targetId = target->first;
    result.targetSession = target->second.sessionId;
    result.lastLinked = result.targetSession != 0 && state.online == 1;
    result.recipients.reserve(state.online);
    for (const auto& entry : state.members)
        if (entry.second.sessionId) result.recipients.push_back(entry.second.sessionId);
    EraseMember(state,target,novice,result.levelUpdates);
    result.status = Status::Removed;
    return result;
}

GuildDissolutionResult GuildRegistry::Dissolve(std::uint32_t guildId,std::uint32_t playerId,std::uint32_t sessionId,
                                               bool castleRestricted,std::uint32_t now)
{
    using Status = GuildDissolutionStatus;
    GuildDissolutionResult result;
    const auto guild = guilds_.find(guildId);
    if (guild == guilds_.end()) return result;
    auto& state = guild->second;
    const auto author = state.members.find(playerId);
    result.status = Status::MissingMember;
    if (!sessionId || author == state.members.end() || author->second.sessionId != sessionId) return result;
    result.status = Status::NotLeader;
    if (author->second.saved.rank != 1) return result;
    if (castleRestricted) {
        result.status = Status::CastleRestricted;
        return result;
    }
    // Original Data47 sends the caller PID, interpreted as GID by Data.
    // Refuse inconsistent leadership so this cannot affect a different guild.
    if (playerId != guildId) return result;
    result.recipients.reserve(state.online);
    for (const auto& entry : state.members)
        if (entry.second.sessionId) result.recipients.push_back(entry.second.sessionId);
    state.members.clear();
    state.online = 0;
    state.idleDeadline = now + guild_limits::idleMilliseconds;
    result.status = Status::Dissolved;
    return result;
}

GuildPromotionResult GuildRegistry::Promote(const GuildSnapshot& snapshot,
                                           const std::vector<GuildCreationLink>& links,bool novice)
{
    if (Contains(snapshot.id) || HasName(snapshot.name) || links.size() != snapshot.members.size()) return {};
    GuildRegistry staging;
    if (staging.Install(snapshot,novice).status != GuildInstallStatus::Installed) return {};
    GuildPromotionResult result;
    result.presentations.reserve(links.size());
    for (const auto& link : links) {
        auto association = staging.Associate(snapshot.id,link.playerId,link.sessionId,link.level);
        if (association.status != GuildAssociationStatus::Associated) return {};
        result.presentations.push_back(std::move(association.presentation));
    }
    if (!staging.GetInfo(snapshot.id,result.info)) return {};
    result.promoted = guilds_.emplace(snapshot.id,std::move(staging.guilds_.begin()->second)).second;
    return result;
}

bool GuildRegistry::HasName(const std::string& name) const
{
    return std::any_of(guilds_.begin(),guilds_.end(),
        [&](const auto& guild) { return guild.second.snapshot.name == name; });
}

void GuildRegistry::EraseMember(State& state,Members::iterator target,bool novice,std::vector<GuildLevelUpdate>& updates)
{
    const auto& member = target->second;
    auto contribution=state.contribution;
    auto level=state.level;
    if(member.saved.rank<6){
        const auto amount=SignedBits(static_cast<std::uint32_t>(member.saved.contribution)*10000u);
        const auto removed=amount<0?0:static_cast<std::uint32_t>(amount);
        const auto candidate=SignedBits(static_cast<std::uint32_t>(contribution)-removed);
        contribution=candidate<0?0:candidate;
        level=UpdatedGuildLevel(state.snapshot.experience,contribution,state.level,novice);
    }
    if (level != state.level) {
        const bool changedFlags=(GuildLevelFlags(level)&3)!=(GuildLevelFlags(state.level)&3);
        for(const auto& entry:state.members){
            const auto& remaining=entry.second;
            if(entry.first==target->first || !remaining.sessionId)continue;
            updates.push_back({remaining.sessionId,level,remaining.saved.rank<6 && (GuildLevelFlags(level)&1)!=0,
                changedFlags && remaining.saved.rank<6});
        }
    }
    // All owning result allocations precede the mutation. No live pointers are
    // retained by this registry; the session owner keeps recipients alive.
    state.contribution=contribution;state.level=level;
    if(member.sessionId)--state.online;
    state.members.erase(target);
}

bool GuildRegistry::UpdateLevel(std::uint32_t guildId,std::uint32_t playerId,
                               std::uint32_t sessionId,std::uint8_t level)
{
    const auto guild=guilds_.find(guildId);
    if(guild==guilds_.end())return false;
    const auto member=guild->second.members.find(playerId);
    if(member==guild->second.members.end() || !sessionId || member->second.sessionId!=sessionId)return false;
    member->second.level=level;
    return true;
}

std::vector<std::uint32_t> GuildRegistry::ChatRecipients(std::uint32_t guildId, std::uint32_t playerId,
    std::uint32_t sessionId,bool alliance) const
{
    const auto guild = guilds_.find(guildId);
    if (guild == guilds_.end() || !sessionId) return {};
    const auto& state = guild->second;
    const auto sender = state.members.find(playerId);
    if (sender == state.members.end() || sender->second.sessionId != sessionId) return {};
    std::vector<std::uint32_t> recipients;
    if(alliance){
        if(const auto* snapshot=GetAlliance(guildId))AppendAllianceRecipients(*snapshot,recipients);
        return recipients;
    }
    recipients.reserve(state.online);
    for (const auto& member : state.members) {
        if (member.second.sessionId) recipients.push_back(member.second.sessionId);
    }
    return recipients;
}

bool GuildRegistry::RenameMember(std::uint32_t guildId,std::uint32_t playerId,const std::string& name)
{
    const auto guild = guilds_.find(guildId);
    if (guild == guilds_.end()) return false;
    const auto member = guild->second.members.find(playerId);
    if (member == guild->second.members.end()) return false;
    member->second.saved.name = name;
    if(guildId==playerId && TextFits(name,guild_limits::allianceFounderName)){
        if(auto* descriptor=FindAllianceDescriptor(guildId))descriptor->founderName=name;
    }
    return true;
}

std::vector<std::uint32_t> GuildRegistry::RenameGuild(std::uint32_t guildId, std::uint32_t playerId, const std::string& name)
{
    if (!guildId || guildId != playerId || name.empty() || !TextFits(name, guild_limits::name)) return {};
    const auto guild = guilds_.find(guildId);
    if (guild == guilds_.end()) return {};
    auto& state = guild->second;
    std::vector<std::uint32_t> recipients;
    recipients.reserve(state.online);
    for (const auto& member : state.members)
        if (member.second.sessionId) recipients.push_back(member.second.sessionId);
    state.snapshot.name = name;
    if(auto* descriptor=FindAllianceDescriptor(guildId))descriptor->guildName=name;
    return recipients;
}

bool GuildRegistry::GetInfo(std::uint32_t guildId,GuildInfo& result) const
{
    const auto found=guilds_.find(guildId);
    if(found==guilds_.end())return false;
    result=Info(found->second);
    return true;
}
GuildPermissionResult GuildRegistry::ReadPermissions(std::uint32_t guildId,std::uint32_t playerId,
                                                     std::array<std::int32_t,5>& result) const
{
    const auto found=guilds_.find(guildId);
    if(found==guilds_.end())return GuildPermissionResult::NoGuild;
    if(guildId!=playerId)return GuildPermissionResult::NotLeader;
    result=found->second.snapshot.permissions;
    return GuildPermissionResult::Allowed;
}
GuildPermissionResult GuildRegistry::UpdateRankPermissions(std::uint32_t guildId, std::uint32_t playerId,
    std::uint32_t sessionId, const std::array<std::int32_t,5>& permissions)
{
    const auto found = guilds_.find(guildId);
    if (found == guilds_.end()) return GuildPermissionResult::NoGuild;
    auto& state = found->second;
    const auto member = state.members.find(playerId);
    if (!sessionId || member == state.members.end() || member->second.sessionId != sessionId)
        return GuildPermissionResult::NoGuild;
    if (guildId != playerId) return GuildPermissionResult::NotLeader;
    state.snapshot.permissions = permissions;
    return GuildPermissionResult::Allowed;
}
GuildTodayMessageResult GuildRegistry::UpdateTodayMessage(std::uint32_t guildId, std::uint32_t playerId,
    std::uint32_t sessionId, const std::string& message, bool validText)
{
    using Status = GuildTodayMessageStatus;
    const auto found = guilds_.find(guildId);
    if (found == guilds_.end()) return {Status::MissingGuild, {}};
    auto& state = found->second;
    const auto member = state.members.find(playerId);
    if (!sessionId || member == state.members.end() || member->second.sessionId != sessionId)
        return {Status::MissingMember, {}};

    constexpr std::uint32_t messagePermission = 1u << 2;
    if (!HasGuildPermission(member->second.saved.rank,state.snapshot.permissions,messagePermission))
        return {Status::NotPermitted, {}};
    if (!validText || message.empty() || !TextFits(message, guild_limits::todayMessage))
        return {Status::InvalidText, {}};

    GuildTodayMessageResult result{Status::Changed, {}};
    result.recipients.reserve(state.online);
    for (const auto& linked : state.members)
        if (linked.second.sessionId) result.recipients.push_back(linked.second.sessionId);
    state.snapshot.todayMessage = message;
    return result;
}

const std::string* GuildRegistry::FindTodayMessage(std::uint32_t guildId) const
{
    const auto guild=guilds_.find(guildId);
    return guild==guilds_.end()?nullptr:&guild->second.snapshot.todayMessage;
}

GuildConnectTellResult GuildRegistry::SetConnectTell(std::uint32_t guildId,std::uint32_t playerId,
    std::uint32_t sessionId,bool enabled)
{
    using Status=GuildConnectTellStatus;
    const auto guild=guilds_.find(guildId);
    if(guild==guilds_.end())return {Status::MissingGuild,{}};
    auto& state=guild->second;
    const auto member=state.members.find(playerId);
    if(!sessionId || member==state.members.end() || member->second.sessionId!=sessionId)
        return {Status::MissingMember,{}};
    if(member->second.saved.connectTell==static_cast<std::uint8_t>(enabled))return {Status::Unchanged,{}};

    GuildConnectTellResult result{Status::Changed,{}};
    result.recipients.reserve(state.online);
    for(const auto& entry:state.members){
        if(entry.second.sessionId && entry.second.sessionId!=sessionId)result.recipients.push_back(entry.second.sessionId);
    }
    member->second.saved.connectTell=static_cast<std::uint8_t>(enabled);
    return result;
}
GuildTitleChangeResult GuildRegistry::UpdateTitle(std::uint32_t guildId, std::uint32_t playerId,
    std::uint32_t sessionId, const std::string& selector, const std::string& title,
    const std::array<const std::string*,6>& defaults)
{
    using Status = GuildTitleChangeStatus;
    GuildTitleChangeResult result;
    if (title.empty() || !TextFits(title,guild_limits::title)) {
        result.status = Status::InvalidTitle;
        return result;
    }
    const auto found = guilds_.find(guildId);
    if (found == guilds_.end()) return result;
    auto& state = found->second;
    const auto member = state.members.find(playerId);
    result.status = Status::MissingMember;
    if (!sessionId || member == state.members.end() || member->second.sessionId != sessionId) return result;
    result.status = Status::NotPermitted;
    constexpr std::uint32_t titlePermission = 1u << 4;
    if (!HasGuildPermission(member->second.saved.rank,state.snapshot.permissions,titlePermission)) return result;

    result.status = Status::UnknownRank;
    result.rank = ResolveGuildRank(selector,defaults,state.snapshot.titles,result.missingLanguageMask);
    if (!result.rank) return result;
    result.recipients.reserve(state.online);
    for (const auto& linked : state.members) {
        if (!linked.second.sessionId) continue;
        result.recipients.push_back(linked.second.sessionId);
        if (linked.second.saved.rank == result.rank) result.affected.push_back(linked.second.sessionId);
    }
    state.snapshot.titles[result.rank - 1] = title;
    result.sightUpdate = (GuildLevelFlags(state.level) & 1) != 0;
    result.status = Status::Changed;
    return result;
}
GuildAppointmentResult GuildRegistry::Appoint(std::uint32_t guildId, std::uint32_t playerId, std::uint32_t sessionId,
    const std::string& targetName, const std::string& selector, const std::array<const std::string*,6>& defaults,
    std::uint32_t now, bool novice)
{
    using Status = GuildAppointmentStatus;
    GuildAppointmentResult result;
    const auto found = guilds_.find(guildId);
    if (found == guilds_.end()) return result;
    auto& state = found->second;
    const auto author = state.members.find(playerId);
    result.status = Status::MissingMember;
    if (!sessionId || author == state.members.end() || author->second.sessionId != sessionId) return result;
    result.status = Status::NotPermitted;
    constexpr std::uint32_t appointmentPermission = 1u << 3;
    if (!HasGuildPermission(author->second.saved.rank,state.snapshot.permissions,appointmentPermission)) return result;

    const auto target = std::find_if(state.members.begin(),state.members.end(),
        [&](const auto& entry) { return entry.second.saved.name == targetName; });
    result.status = Status::MissingTarget;
    if (target == state.members.end()) return result;
    auto& member = target->second.saved;
    result.status = Status::LeaderProtected;
    if (member.rank == 1) return result;
    if (member.rank == 2 && member.date > SignedBits(now)) {
        result.status = Status::Reserved;
        result.date = static_cast<std::uint32_t>(member.date);
        return result;
    }
    result.rank = ResolveGuildRank(selector,defaults,state.snapshot.titles,result.missingLanguageMask);
    if (!result.rank) result.status = Status::UnknownRank;
    if (result.rank < 2) return result;
    result.status = Status::UnchangedRank;
    if (member.rank == result.rank) return result;

    std::size_t regularCount = 0;
    std::size_t roleCount = 0;
    for (const auto& entry : state.members) {
        regularCount += entry.second.saved.rank != 6;
        roleCount += entry.second.saved.rank == result.rank;
    }
    constexpr std::array<std::size_t,4> regularCap{{12,26,40,54}};
    result.status = Status::RegularCapacity;
    if (result.rank < 6 && (state.level < 1 || state.level > regularCap.size() ||
        regularCount >= regularCap[state.level - 1])) return result;
    result.status = Status::RoleCapacity;
    if ((result.rank == 2 && roleCount != 0) ||
        (result.rank == 3 && roleCount >= state.members.size() / 100) ||
        (result.rank == 4 && roleCount >= state.members.size() / 10)) return result;

    auto contribution = state.contribution;
    if (result.rank == 6) {
        const auto amount = static_cast<std::uint32_t>(member.contribution) * 10000u;
        const auto candidate = SignedBits(static_cast<std::uint32_t>(contribution) - amount);
        contribution = (std::max)(candidate,std::int32_t{0});
    } else if (member.rank == 6) {
        contribution = AddContribution(contribution,member.contribution);
    }
    const auto level = UpdatedGuildLevel(state.snapshot.experience,contribution,state.level,novice);
    const auto levelFlags = GuildLevelFlags(level);
    const bool sightChanged = (levelFlags & 3) != (GuildLevelFlags(state.level) & 3);
    result.recipients.reserve(state.online);
    if (level != state.level) result.levelUpdates.reserve(state.online);
    for (const auto& entry : state.members) {
        const auto& linked = entry.second;
        if (!linked.sessionId) continue;
        result.recipients.push_back(linked.sessionId);
        if (level != state.level)
            result.levelUpdates.push_back({linked.sessionId,level,linked.saved.rank < 6 && (levelFlags & 1) != 0,
                linked.saved.rank < 6 && sightChanged});
    }
    result.targetId = target->first;
    result.targetName = member.name;
    if ((levelFlags & 1) && target->second.sessionId) {
        result.targetSession = target->second.sessionId;
        result.title = state.snapshot.titles[result.rank - 1];
    }
    constexpr std::uint32_t appointmentSeconds = 604800;
    if (result.rank == 2) result.date = now + appointmentSeconds;

    state.contribution = contribution;
    state.level = level;
    member.rank = result.rank;
    member.date = SignedBits(result.date);
    result.status = Status::Changed;
    return result;
}
GuildExperienceResult GuildRegistry::ContributeExperience(std::uint32_t guildId, std::uint64_t balance,
    std::uint64_t threshold, bool tenthOfThreshold, bool novice)
{
    using Status = GuildExperienceStatus;
    GuildExperienceResult result;
    const auto found = guilds_.find(guildId);
    if (found == guilds_.end()) return result;
    if (!balance) {
        result.status = Status::NoExperience;
        return result;
    }
    auto offered = balance;
    if (tenthOfThreshold) {
        const auto tenth = threshold / 10;
        if (!threshold || ExperienceAtLeast(balance,tenth)) offered = tenth;
    }
    auto amount = SignedBits(static_cast<std::uint32_t>(offered));
    if (amount <= 0) {
        result.status = Status::InvalidAmount;
        return result;
    }
    auto& state = found->second;
    const auto cap = novice ? 3 : 16000000;
    if (state.snapshot.experience >= cap) {
        result.status = Status::GuildFull;
        return result;
    }
    auto experience = SignedBits(static_cast<std::uint32_t>(state.snapshot.experience) + static_cast<std::uint32_t>(amount));
    if (experience > cap) {
        amount -= experience - cap;
        experience = cap;
    }
    const auto level = UpdatedGuildLevel(experience,state.contribution,state.level,novice);
    if (level != state.level) {
        const bool changedFlags = (GuildLevelFlags(level) & 3) != (GuildLevelFlags(state.level) & 3);
        result.levelUpdates.reserve(state.online);
        for (const auto& linked : state.members) {
            const auto& member = linked.second;
            if (!member.sessionId) continue;
            const bool ordinaryRank = member.saved.rank < 6;
            result.levelUpdates.push_back({member.sessionId,level,
                ordinaryRank && (GuildLevelFlags(level) & 1) != 0, ordinaryRank && changedFlags});
        }
    }
    state.snapshot.experience = experience;
    state.level = level;
    result.amount = static_cast<std::uint32_t>(amount);
    result.status = Status::Added;
    return result;
}

bool GuildRegistry::Contains(std::uint32_t guildId) const { return guilds_.find(guildId)!=guilds_.end(); }
std::uint32_t GuildRegistry::IdleDeadline(std::uint32_t guildId) const
{
    const auto found=guilds_.find(guildId);
    return found==guilds_.end()?0:found->second.idleDeadline;
}
std::vector<std::uint32_t> GuildRegistry::Expire(std::uint32_t now)
{
    std::vector<std::uint32_t> expired;
    for(auto i=guilds_.begin();i!=guilds_.end();){
        auto& state=i->second;
        if(state.idleDeadline && state.idleDeadline<now){
            if(state.online){state.idleDeadline=0;++i;}
            else {expired.push_back(i->first);i=guilds_.erase(i);}
        }else ++i;
    }
    return expired;
}
void GuildRegistry::Clear() { guilds_.clear(); alliances_.clear(); }

} // namespace mainsvrt
