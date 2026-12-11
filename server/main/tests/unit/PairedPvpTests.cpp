#include "mainsvrt/world/PairedPvp.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/PlayerCombat.h"
#include "mainsvrt/world/PlayerDeath.h"
#include "mainsvrt/protocol/PairedPvp.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"
#include "mainsvrt/net/ClientHandshake.h"

#include <array>
#include <cstdio>
#include <initializer_list>
#include <memory>
#include <vector>

namespace {
using namespace mainsvrt;
bool Check(bool value,const char* name)
{
    if (!value) std::fprintf(stderr,"Paired PvP: %s\n",name);
    return value;
}
bool Admission()
{
    PairedPvpParticipant a{1,0,0,true,false,false,1000,1000};
    auto b=a;b.actorId=2;b.x=1160;b.y=840;
    using Result=PairedPvpAdmission;
    if (!Check(EvaluatePairedPvp(a,b)==Result::Ready,"inclusive diagonal160 Chebyshev")) return false;
    ++b.x;
    if (!Check(EvaluatePairedPvp(a,b)==Result::TooFar,"161 is refused")) return false;
    b.x=1000;b.y=1000;b.hasPartner=true;
    if (!Check(EvaluatePairedPvp(a,b)==Result::Ready,"target pointer is not an invented extra guard")) return false;
    a.hasPartner=true;
    if (!Check(EvaluatePairedPvp(a,b)==Result::SenderUnavailable,"sender pointer gate")) return false;
    a.hasPartner=false;b.hasPartner=false;
    for (auto* participant : {&a,&b}) {
        const auto expected=participant==&a ? Result::SenderUnavailable : Result::TargetUnavailable;
        participant->canAttack=false;
        if (EvaluatePairedPvp(a,b)!=expected) return false;
        participant->canAttack=true;participant->transient=1;
        if (EvaluatePairedPvp(a,b)!=expected) return false;
        participant->transient=0;participant->trading=true;
        if (EvaluatePairedPvp(a,b)!=expected) return false;
        participant->trading=false;
        for (const auto general : {16u,128u}) {
            participant->general=general;
            if (EvaluatePairedPvp(a,b)!=expected) return false;
        }
        participant->general=256; // PK itself is not the90h refusal mask.
        if (EvaluatePairedPvp(a,b)!=Result::Ready) return false;
        participant->general=0;
    }
    b.actorId=a.actorId;a.canAttack=false;
    return Check(EvaluatePairedPvp(a,b)==Result::Self,"self remains quiet before other state gates");
}
bool Visits()
{
    std::uint32_t count=0;
    using Visit=PairedPvpVisit;
    for (unsigned expected=1;expected<=4;++expected) {
        if (!Check(AdvancePairedPvp(20,10,1,1,true,count)==
            (expected==4 ? Visit::Started : Visit::Countdown) && count==expected,
            "3/2/1 then start on fourth visit")) return false;
    }
    count=598;
    if (!Check(AdvancePairedPvp(20,10,1,1,true,count)==Visit::Quiet && count==599 &&
        AdvancePairedPvp(20,10,1,1,true,count)==Visit::Expired && count==600,
        "expiry counts startup visits rather than600 additional seconds")) return false;
    count=0;
    if (!Check(AdvancePairedPvp(10,20,1,1,true,count)==Visit::Quiet && count==0 &&
        AdvancePairedPvp(0x80000000u,0x7fffffffu,1,1,true,count)==Visit::Quiet && count==0 &&
        AdvancePairedPvp(0x7fffffffu,0x80000000u,1,1,true,count)==Visit::Countdown && count==1,
        "actor ordering is signed while counters are unsigned")) return false;
    count=0;
    if (!Check(AdvancePairedPvp(1,1,0,0,true,count)==Visit::Countdown && count==1 &&
        AdvancePairedPvp(2,1,0,1,true,count)==Visit::PeerGone && count==1 &&
        AdvancePairedPvp(2,1,1,1,false,count)==Visit::PeerGone && count==1,
        "equal actor IDs advance, pairID0 can match, mismatches do not change counter")) return false;
    count=0xffffffffu;
    return Check(AdvancePairedPvp(2,1,1,1,true,count)==Visit::Quiet && count==0,
        "DWORD visit wrap without signed overflow");
}
bool HoldsPolicyAndDefeat()
{
    auto a=std::make_shared<CharacterProfile>(),b=std::make_shared<CharacterProfile>();
    a->properties.currentHp=b->properties.currentHp=149;
    a->properties.level=b->properties.level=2;
    a->properties.killed=7;a->properties.combatRole=0;
    std::weak_ptr<CharacterProfile> heldA=a,heldB=b;
    LinkPairedPvp(a,2,b,1,0);
    if (!Check(a->pairedPvp.partner==b && b->pairedPvp.partner==a &&
        a->pairedPvp.partnerActorId==1 && b->pairedPvp.partnerActorId==2 &&
        HasMatchingPairedPvp(*a,*b) && !a->pairedPvp.visits &&
        PermitsPlayerCombat(*a,*b,0x60000,0x60000) && !PermitsPlayerKilling(*a,*b,0,0),
        "mutual owned links permit non-PK combat before countdown and before PK terrain")) return false;
    a->magicState=0x100;
    if (!Check(!PermitsPlayerCombat(*a,*b,0,0),"shared magic protection precedes paired eligibility")) return false;
    a->magicState=0;b->properties.map=1;
    if (!Check(PermitsPlayerCombat(*a,*b,0,0),
        "46AE50 matching-pair permission has no map gate; physical caller owns that check")) return false;
    b->properties.map=0;
    if (!Check(MarkPairedPvpDefeat(*a,*b) &&
        a->transientState==character_transient_state::pairedPvpDefeat && a->properties.killed==7 &&
        a->properties.combatRole==0,"recorded partner defeat sets16 without Killed/PK role")) return false;
    CharacterProfile other;
    b->properties.killed=0xffffffffu;
    if (!Check(MarkPairedPvpDefeat(*b,other) && b->properties.killed==0 && !b->transientState,
        "third-party branch preserves captured DWORD Killed addition")) return false;
    b->magicState=0x100;
    if (!Check(MarkPairedPvpDefeat(*b,other) && b->properties.killed==0,
        "magic100 suppresses third-party Killed increment")) return false;
    UnlinkPairedPvp(*a);
    if (!Check(!a->pairedPvp.partner && !a->pairedPvp.identifier && !a->pairedPvp.visits &&
        !(a->GeneralState()&character_state::pairedPvp) && b->pairedPvp.partner==a &&
        (b->GeneralState()&character_state::pairedPvp) && !HasMatchingPairedPvp(*a,*b),
        "terminal clears one side only; surviving peer still owns the first profile")) return false;
    a->deleting=true;a.reset();
    if (!Check(!heldA.expired() && !b->pairedPvp.partner->CanAttack(),
        "pair hold survives socket/registry deletion until peer visit")) return false;
    UnlinkPairedPvp(*b);
    if (!Check(heldA.expired(),"peer cleanup releases final departed-profile hold")) return false;
    b.reset();
    return Check(heldB.expired(),"no permanent mutual shared ownership cycle");
}
bool Packets()
{
    using namespace mainsvrt::protocol;
    using namespace mainsvrt::protocol::main_to_client::paired_pvp;
    using Bytes=std::vector<std::uint8_t>;
    if (!Check(EncodePairedPvpRequest(0x11223344)==std::array<std::uint8_t,7>{{7,0,96,0x44,0x33,0x22,0x11}} &&
        EncodePairedPvpTooFar()==std::array<std::uint8_t,4>{{4,0,67,63}} &&
        EncodePairedPvpUnavailable(Side::Sender)==std::array<std::uint8_t,5>{{5,0,68,62,0}} &&
        EncodePairedPvpUnavailable(Side::Target)==std::array<std::uint8_t,5>{{5,0,68,62,1}} &&
        EncodePairedPvpDeclined("B")==Bytes({6,0,68,64,'B',0}) &&
        EncodePairedPvpCountdown("B",3)==Bytes({8,0,68,65,0,'B',0,3}) &&
        EncodePairedPvpStarted(0x11223344)==std::array<std::uint8_t,9>{{9,0,68,65,1,0x44,0x33,0x22,0x11}} &&
        EncodePairedPvpResult(Mode::Lost,"B")==Bytes({7,0,68,65,3,'B',0}) &&
        EncodePairedPvpNearby(Mode::NearbyAccepted,"B","A")==Bytes({9,0,68,65,5,'B',0,'A',0}) &&
        EncodePairedPvpNearby(Mode::NearbyEnded,"A","B")==Bytes({9,0,68,65,6,'A',0,'B',0}) &&
        EncodePlayerState(0x11223344,128)==std::array<std::uint8_t,11>{{11,0,46,0x44,0x33,0x22,0x11,128,0,0,0}},
        "literal direction/local modes, names, variable lengths and complete private46 DWORD")) return false;
    std::array<std::uint8_t,5> encoded{{255,0x44,0x33,0x22,0x11}};
    for (auto& byte:encoded) byte=CClientHandshake::EncodeByte(7,byte);
    std::uint32_t actor=99;std::uint8_t answer=0;
    if (!Check(!DecodePairedPvpAnswer(7,encoded.data(),4,answer,actor) && actor==99 && answer==0 &&
        DecodePairedPvpAnswer(7,encoded.data(),5,answer,actor) && answer==255 && actor==0x11223344 &&
        DecodePairedPvpRequest(7,encoded.data()+1,4,actor) && actor==0x11223344,
        "encoded row fields, full actor ID and atomic bounded decoder failure")) return false;
    const std::uint8_t surrender[]={'/','y','i','e','l','d',' ','x'};
    const std::uint8_t shout[]={'/','y',' ','x'};
    const std::uint8_t translated[]={'/',0x81,0x82,' ','x'};
    const std::string translatedCommand{'/',static_cast<char>(0x81),static_cast<char>(0x82)};
    return Check(IsPairedPvpSurrender(translated,sizeof translated,translatedCommand) &&
        IsPairedPvpSurrender(surrender,sizeof surrender,"/yield") &&
        !IsPairedPvpSurrender(surrender,sizeof surrender,"yield") &&
        !IsPairedPvpSurrender(surrender,sizeof surrender,"/y") &&
        !IsPairedPvpSurrender(shout,sizeof shout,"/y"),"exact configured Language911 first token and earlier literal shout route");
}
}

bool RunPairedPvpTests()
{
    return Admission() && Visits() && HoldsPolicyAndDefeat() && Packets();
}
