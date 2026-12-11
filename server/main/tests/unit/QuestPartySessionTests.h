#pragma once

namespace quest_party_session {
Bytes Id(std::uint32_t id){Bytes body;AppendNumber(body,id);return body;}
Bytes Request(unsigned choice){return Id((15030u<<16)|choice);}
Bytes Scene(const MonsterViewer& v,std::uint32_t state){return PlayerScene(v.worldId,v.name,liveAppearance,v.x,v.z,state,false,1,0,v.y);}
Bytes Row(const MonsterViewer& v){Bytes b=Id(v.worldId);AppendText(b,v.name);b.insert(b.end(),{0,2});AppendNumber(b,149,2);AppendNumber(b,149,2);return b;}
Bytes Roster(std::initializer_list<const MonsterViewer*> members){Bytes b{static_cast<std::uint8_t>(members.size())};for(auto v:members){const auto row=Row(*v);b.insert(b.end(),row.begin(),row.end());}return Frame(84,b);}
Bytes Name(unsigned code,const MonsterViewer& v){Bytes b{static_cast<std::uint8_t>(code)};AppendText(b,v.name);return Frame(68,b);}
Bytes Removed(const MonsterViewer& v){return Frame(55,Id(v.worldId));}
Bytes Left(const MonsterViewer& v){Bytes b{32};AppendNumber(b,v.worldId);return Frame(68,b);}

bool Query(MonsterViewer& v,unsigned choice,bool accepted){
 return CheckStep(v.Send(51,Request(choice)),"request normal quest party condition")&&QuestPage(v,(accepted?74700u:74800u)+choice);
}
bool Count(MonsterViewer& v,int count){
 constexpr std::array<std::int32_t,9> thresholds{{-1,0,1,2,3,6,7,INT32_MIN,INT32_MAX}};
 for(unsigned i=0;i<thresholds.size();++i)if(!Query(v,i+1,count>=thresholds[i]))return false;
 return GroundViewerQuiet(v);
}
bool Enter(std::uint16_t port,SOCKET auth,SOCKET db,MonsterViewer& v,std::initializer_list<const MonsterViewer*> peers){
 if(!LoadScriptedWorldViewer(port,auth,db,v,arenaArmedStats)||!CheckStep(v.Send(51,Request(2)),"ignore party predicate before world entry")||
    !CheckStep(v.Send(11,Bytes{1,7,0,0,0}),"enter ordinary party quest viewer")||
    !CheckSelfScene(v.client.value,v.row,true,v.worldId,v.name,v.x,&liveAppearance,0,0,v.y))return false;
 for(auto peer:peers)if(!CheckStep(v.Read()==Scene(*peer,0x2000),"receive existing party-fixture player in tile order"))return false;
 if(!CheckStep(v.Read()==Frame(28,Bytes{0})&&ReadFrame(db)==Frame(70,[&]{Bytes b=Id(v.worldId);AppendNumber(b,v.pid);return b;}()),"finish scene and normal saved-position lookup"))return false;
 for(auto peer:peers)if(!CheckStep(peer->Read()==Scene(v,0),"announce entrant before entry-protection assignment"))return false;
 return true;
}
bool Invite(MonsterViewer& leader,MonsterViewer& member){return CheckStep(leader.Send(44,Id(member.worldId))&&member.Read()==Frame(82,Id(leader.worldId))&&leader.Read()==Name(28,member),"normal party invite at supported range");}
bool Answer(MonsterViewer& member,const MonsterViewer& leader,bool accepted){Bytes b{static_cast<std::uint8_t>(accepted)};AppendNumber(b,leader.worldId);return CheckStep(member.Send(45,b),"answer pending normal party invitation");}
bool Pair(MonsterViewer& leader,MonsterViewer& member){
 Bytes joined{29};const auto row=Row(member);joined.insert(joined.end(),row.begin(),row.end());
 return Invite(leader,member)&&Answer(member,leader,true)&&CheckStep(leader.Read()==Roster({&leader})&&leader.Read()==Frame(68,joined)&&member.Read()==Frame(67,Bytes{29})&&member.Read()==Roster({&leader,&member}),"pair membership includes leader and applicant in exact roster order");
}
bool Third(MonsterViewer& leader,MonsterViewer& member,MonsterViewer& third){
 Bytes joined{29};const auto row=Row(third);joined.insert(joined.end(),row.begin(),row.end());
 return Invite(leader,third)&&Answer(third,leader,true)&&CheckStep(leader.Read()==Frame(68,joined)&&member.Read()==Frame(68,joined)&&third.Read()==Frame(67,Bytes{29})&&third.Read()==Roster({&leader,&member,&third}),"third normal join appends one exact member row for all participants");
}
Bytes Kicked(const MonsterViewer& v){Bytes b{33};AppendNumber(b,v.worldId);return Frame(68,b);}
bool KickControls(MonsterViewer& leader,MonsterViewer& member,MonsterViewer& third){
 if(!CheckStep(member.Send(48,Id(third.worldId)),"nonleader cannot remove another party member")||!GroundViewerQuiet(member)||
    !CheckStep(leader.Send(48,Id(leader.worldId))&&leader.Send(48,Id(0xffffffffu)),"self and unknown party removal controls")||
    !GroundViewerQuiet(leader)||!Count(leader,3)||!Count(member,3)||!Count(third,3))return false;
 if(!CheckStep(leader.Send(48,Id(third.worldId))&&third.Read()==Frame(67,Bytes{33})&&
    leader.Read()==Kicked(third)&&member.Read()==Kicked(third),"leader kicks third without removing its scene")||
    !Count(leader,2)||!Count(member,2)||!Count(third,0))return false;
 return Third(leader,member,third)&&Count(third,3);
}
bool Teleport(MonsterViewer& member,MonsterViewer& leader,MonsterViewer& third,bool distant){
 const auto x=distant?4096u:2368u;Bytes offer{0};AppendNumber(offer,x);AppendNumber(offer,2048);AppendNumber(offer,0);offer.push_back(0);
 if(!CheckStep(member.Send(51,Request(distant?10:11))&&member.Read()==Frame(70,offer)&&member.Read()==Frame(22,Bytes{0,0}),"offer authored party-member relocation without mutating membership")||!QuestPage(member,distant?74710:74711))return false;
 Bytes ack{1};AppendNumber(ack,7);if(!CheckStep(member.Send(18,ack),"acknowledge normal relocation of a party member"))return false;
 member.x=x;
 if(distant)return CheckStep(leader.Read()==Removed(member)&&third.Read()==Removed(member),"remove far member from both old scenes while retaining party membership");
 return CheckStep(member.Read()==Scene(leader,0x2000)&&member.Read()==Scene(third,0x2000)&&leader.Read()==Scene(member,0x2000)&&third.Read()==Scene(member,0x2000),"return party member with exact reciprocal scene creates");
}
bool Retire(SOCKET auth,SOCKET db,MonsterViewer& v,std::initializer_list<const MonsterViewer*> peers,bool partyPair=false){
 if(!GroundViewerQuiet(v)||!CheckStep(shutdown(v.client.value,SD_SEND)==0&&ReadFrame(db)==quest_exp_session::Save(v,0,false,false),"persist exact neutral party viewer only at ordinary retirement"))return false;
 for(auto peer:peers){
  if(partyPair&&!CheckStep(peer->Read()==Left(v)&&peer->Read()==Frame(67,Bytes{36}),"retirement removes party member and dissolves surviving singleton"))return false;
  if(!CheckStep(peer->Read()==Removed(v),"remove retired party-fixture world resident"))return false;
 }
 return CheckAuthLogout(auth,v.sessionId,"release normal party quest account",v.uid)&&CheckStep(SocketEnded(v.client.value),"retire party quest transport");
}
}

bool DriveQuestParty(std::uint16_t port,SOCKET auth,SOCKET database,mainsvrt::CClientListener& listener)
{
 using namespace quest_party_session;
 MonsterViewer leader{"QPartyLead","qpartylead",8150,9070,false,2};leader.x=2048;leader.y=2048;
 MonsterViewer member{"QPartyMember","qpartymember",8151,9071,false,2};member.x=2368;member.y=2048;
 MonsterViewer third{"QPartyThird","qpartythird",8152,9072,false,2};third.x=2080;third.y=2048;
 if(!Enter(port,auth,database,leader,{})||!Count(leader,0)||!Enter(port,auth,database,member,{&leader})||
    !Count(member,0)||!Invite(leader,member)||!Count(leader,0)||!Count(member,0)||
    !Answer(member,leader,false)||!CheckStep(leader.Read()==Name(34,member),"refusal keeps both players outside a party")||
    !Count(leader,0)||!Count(member,0)||!Pair(leader,member)||!Count(leader,2)||!Count(member,2)||
    !Enter(port,auth,database,third,{&leader,&member})||!Count(third,0)||!Third(leader,member,third)||!KickControls(leader,member,third)||
    !Count(leader,3)||!Count(member,3)||!Count(third,3)||!Teleport(member,leader,third,true)||
    !Count(leader,3)||!Count(member,3)||!Count(third,3)||!Teleport(member,leader,third,false)||
    !CheckStep(third.Send(47,{})&&third.Read()==Frame(67,Bytes{32})&&leader.Read()==Left(third)&&member.Read()==Left(third),"explicit third leave reduces total membership to two")||
    !Count(leader,2)||!Count(member,2)||!Count(third,0)||!Retire(auth,database,third,{&leader,&member})||
    !CheckStep(member.Send(47,{})&&member.Read()==Frame(67,Bytes{32})&&leader.Read()==Left(member)&&leader.Read()==Frame(67,Bytes{36}),"explicit pair leave dissolves the surviving singleton")||
    !Count(leader,0)||!Count(member,0)||!Pair(leader,member)||!Retire(auth,database,member,{&leader},true)||
    !Count(leader,0)||!Retire(auth,database,leader,{}))return false;
 return CheckStep(listener.WorldPopulation()==0&&SocketsQuiet(database),"finish pure party predicates without quest/item/point Data mutations");
}
