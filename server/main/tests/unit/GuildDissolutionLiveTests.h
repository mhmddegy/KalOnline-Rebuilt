#pragma once

namespace guild_dissolution_live {
bool MatchesDetail(const mainsvrt::CharacterProfile& profile,unsigned participant){
    if(participant==0){if(profile.guildId)return false;auto base=profile;base.guildId=guild_removal_live::pid;return guild_removal_live::MatchesDetail(base,0,false);}
    return guild_removal_live::MatchesDetail(profile,participant,false);
}
}
// Uses the three-member disposable guild shared with the removal fixture.
bool DriveLiveGuildDissolution(std::uint16_t port,SOCKET auth,mainsvrt::CClientListener& listener,const std::function<bool(bool)>& readback){
    namespace fixture=guild_removal_live;
    fixtureWaitClock.Pause();
    MonsterViewer owner{"GuildEntryA","guildentrya",fixture::pid,fixture::uid,false,2};owner.x=fixture::x;owner.y=fixture::y;owner.z=0;
    MonsterViewer member{"GuildLeaveB","guildleaveb",fixture::memberPid,fixture::memberUid,false,2};member.x=fixture::x+32;member.y=fixture::y;member.z=0;
    if(!fixture::Load(port,auth,owner,true,3,false)||!fixture::Enter(owner,nullptr,false)||!fixture::Load(port,auth,member,false,3,false)||!fixture::Enter(member,&owner,true))return false;
    const auto before=static_cast<std::uint32_t>(std::time(nullptr));Bytes command;AppendText(command,"/dissolvefx");
    if(!owner.Send(17,command))return false;
    auto cleared=[](std::uint32_t id){Bytes body{9};AppendNumber(body,id);body.insert(body.end(),7,0);return Frame(94,body);};
    // Both actors are in sight, so each receives both cleared presentations.
    const auto checkNotices=[&](MonsterViewer& viewer,bool leader){
        bool notice=false,own=false,other=false,complete=false;
        for(unsigned i=0;i<(leader?4u:3u);++i){const auto frame=viewer.Read();
            if(frame==Frame(94,Bytes{0,43})&&!notice)notice=true;
            else if(frame==cleared(viewer.worldId)&&notice&&!own)own=true;
            else if(frame==cleared(leader?member.worldId:owner.worldId)&&!other)other=true;
            else if(leader&&frame==Frame(94,Bytes{0,44})&&notice&&!complete)complete=true;
            else return false;
        }
        return notice&&own&&other&&(!leader||complete);
    };
    if(!CheckStep(checkNotices(owner,true)&&checkNotices(member,false),"guild dissolution notices and cleared sights"))return false;
    const auto after=static_cast<std::uint32_t>(std::time(nullptr));std::ofstream bounds("guild-dissolution-time-bounds.txt",std::ios::trunc);bounds<<before<<'|'<<after<<'\n';bounds.close();
    if(!CheckStep(static_cast<bool>(bounds),"record dissolution deadline bounds")||!readback(false)||!player_trade_live::Logout(member,auth,&owner)||!player_trade_live::Logout(owner,auth)||!readback(true))return false;
    MonsterViewer coldOwner{"GuildEntryA","guildentrya",fixture::pid,fixture::uid,false,2};coldOwner.x=fixture::x;coldOwner.y=fixture::y;coldOwner.z=0;
    if(!fixture::Load(port,auth,coldOwner,true,0,true)||!player_trade_live::Logout(coldOwner,auth))return false;
    MonsterViewer coldMember{"GuildLeaveB","guildleaveb",fixture::memberPid,fixture::memberUid,false,2};coldMember.x=fixture::x+32;coldMember.y=fixture::y;coldMember.z=0;
    return fixture::Load(port,auth,coldMember,false,0,true)&&player_trade_live::Logout(coldMember,auth)&&CheckStep(listener.WorldPopulation()==0,"dissolved guild actors cold reload detached");
}
