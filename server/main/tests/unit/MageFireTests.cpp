#include "mainsvrt/world/MageFire.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/Monster.h"
#include "mainsvrt/protocol/MonsterScenePackets.h"

#include <initializer_list>

namespace {
bool Cast(mainsvrt::MageFireInput input, std::initializer_list<std::uint32_t> dice, unsigned loss)
{
    std::size_t used=0;
    mainsvrt::NormalAttackResult result{};
    return mainsvrt::ResolveMageFire(input,[&] { const auto i=used++; return i<dice.size()?dice.begin()[i]:0u; },result) &&
        result.nextAction==input.now+input.interval && result.hpLoss==loss && used==dice.size();
}
}

bool RunMageFireTests()
{
    mainsvrt::MageFireInput input{10000,0,1900,9,9,60,100,100,0,2,272};
    if(!Cast(input,{99},128))return false; //fixed magic consumes only the neutral fatal draw, no hit/block.
    input.attackerExtendedMagicState=0x200;
    if(!Cast(input,{99},140))return false;
    input.attackerExtendedMagicState=0;
    input.nextAction=11900; input.now=10950;
    if(!Cast(input,{0},64))return false;
    input.now=10000;
    if(!Cast(input,{},0))return false;
    input.nextAction=0; input.now=10000;input.resistance=20;
    if(!Cast(input,{99},102))return false;
    input.resistance=100;if(!Cast(input,{},0))return false;
    input.attackerLevel=15; //+6 => resist correction6, then signed quadratic+9 after scaled magic.
    if(!Cast(input,{99},16))return false; //power133, multiplier6 =>7 then+9.
    input.attackerLevel=3;input.resistance=0;
    if(!Cast(input,{99},107))return false; //power124, resistance6 =>116, quadratic-9 =>107.
    input.attackerLevel=9;input.resistance=0;input.minimumMagic=99;input.maximumMagic=101;
    if(!Cast(input,{2,99},129))return false;
    input.minimumMagic=input.maximumMagic=100;input.targetHp=7;
    if(!Cast(input,{99},7))return false;
    input.now=0xfffffff0u;input.nextAction=0;input.targetHp=272;
    if(!Cast(input,{99},128))return false;
    mainsvrt::NormalAttackResult result{}; input.interval=0;
    if(mainsvrt::ResolveMageFire(input,[]{return 0u;},result))return false;
    input={10000,0,1200,9,9,60,100,100,0,2,272};
    std::size_t lightningDraws=0;
    const auto lightningDraw=[&] { return lightningDraws++ == 0 ? 20u : 99u; };
    if(!mainsvrt::ResolveMageLightning(input,1,lightningDraw,result) || result.hpLoss!=134 || lightningDraws!=2)
        return false;
    lightningDraws=0; input.resistance=20;
    if(!mainsvrt::ResolveMageLightning(input,0,lightningDraw,result) || result.hpLoss!=91 || lightningDraws!=1)
        return false;
    input.resistance=0; lightningDraws=0;
    if(!mainsvrt::ResolveMageSpark(input,0,1,lightningDraw,result) || result.hpLoss!=161 || lightningDraws!=2)
        return false;
    lightningDraws=0;
    if(!mainsvrt::ResolveMageSpark(input,0,-1,lightningDraw,result) || result.hpLoss!=0 || lightningDraws!=0)
        return false;
    lightningDraws=0;
    if(!mainsvrt::ResolveMageSpark(input,1,1,lightningDraw,result) || result.hpLoss!=150 || lightningDraws!=3)
        return false;
    // Shock rank2: level9/int60 gives bonus range147..377; fixed magic100,
    // first draw20 selects167 and the second is the neutral fatal draw.
    lightningDraws=0;
    if(!mainsvrt::ResolveMageShock(input,0,lightningDraw,result) || result.hpLoss!=267 || lightningDraws!=2)
        return false;
    // Large intelligence reaches the original rank-dependent caps320..600.
    input.intelligence=10000; input.targetHp=1000; lightningDraws=0;
    if(!mainsvrt::ResolveMageShock(input,0,lightningDraw,result) || result.hpLoss!=440 || lightningDraws!=2)
        return false;
    input.intelligence=60; input.targetHp=272;
    lightningDraws=0; input.resistance=0;
    if(!mainsvrt::ResolveMageIce(input,lightningDraw,result) || result.hpLoss!=120 || lightningDraws!=1)
        return false;
    lightningDraws=0; input.resistance=20;
    if(!mainsvrt::ResolveMageIce(input,lightningDraw,result) || result.hpLoss!=96 || lightningDraws!=1)
        return false;
    input={10000,0,1800,9,9,60,100,100,0,1,1272};lightningDraws=0;
    if(!mainsvrt::ResolveMageFireExplosion(input,lightningDraw,result) || result.hpLoss!=586 || lightningDraws!=1)
        return false;
    input.intelligence=10000;lightningDraws=0;
    if(!mainsvrt::ResolveMageFireExplosion(input,lightningDraw,result) || result.hpLoss!=750 || lightningDraws!=1)
        return false;
    input.intelligence=60;lightningDraws=0;
    if(!mainsvrt::ResolveMageIceLance(input,lightningDraw,result) || result.hpLoss!=421 || lightningDraws!=1)
        return false;
    input.intelligence=10000;lightningDraws=0;
    if(!mainsvrt::ResolveMageIceLance(input,lightningDraw,result) || result.hpLoss!=650 || lightningDraws!=1)
        return false;
    input={10000,0,1400,9,9,60,100,100,0,1,1272};lightningDraws=0;
    if(!mainsvrt::ResolveMageCallLightning(input,0,lightningDraw,result) || result.hpLoss!=461 || lightningDraws!=2)
        return false;
    lightningDraws=0;
    if(!mainsvrt::ResolveMageCallLightning(input,1,lightningDraw,result) || result.hpLoss!=481 || lightningDraws!=2)
        return false;
    // Spirit Blast uses the fifth resistance channel and a rank-dependent cap.
    input={10000,0,1200,9,9,60,100,100,0,2,2000};lightningDraws=0;
    if(!mainsvrt::ResolveMageSpiritBlast(input,lightningDraw,result) || result.hpLoss!=420 || lightningDraws!=1)
        return false;
    input.rank=1;lightningDraws=0;
    if(!mainsvrt::ResolveMageSpiritBlast(input,lightningDraw,result) || result.hpLoss!=270 || lightningDraws!=1)
        return false;
    input.intelligence=10000;lightningDraws=0;
    if(!mainsvrt::ResolveMageSpiritBlast(input,lightningDraw,result) || result.hpLoss!=900 || lightningDraws!=1)
        return false;
    input.intelligence=60;input.resistance=20;lightningDraws=0;
    if(!mainsvrt::ResolveMageSpiritBlast(input,lightningDraw,result) || result.hpLoss!=216 || lightningDraws!=1)
        return false;
    // Thunder Lightning draws an inclusive range after the lightning passive contribution.
    input={10000,0,1600,9,9,60,100,100,0,1,2000};lightningDraws=0;
    if(!mainsvrt::ResolveMageThunderLightning(input,0,lightningDraw,result) || result.hpLoss!=568 || lightningDraws!=2)
        return false;
    lightningDraws=0;
    if(!mainsvrt::ResolveMageThunderLightning(input,1,lightningDraw,result) || result.hpLoss!=588 || lightningDraws!=2)
        return false;
    input.intelligence=10000;lightningDraws=0;
    if(!mainsvrt::ResolveMageThunderLightning(input,0,lightningDraw,result) || result.hpLoss!=730 || lightningDraws!=2)
        return false;
    mainsvrt::Monster monster{};
    monster.id=0x12345678;monster.iceSlowActive=true;monster.iceSlowMagnitude=-20;
    const auto state=mainsvrt::protocol::EncodeMonsterMagicState(monster.id,2);
    const auto modifier=mainsvrt::protocol::EncodeMonsterMovementModifier(monster.id,-20);
    const auto scene=mainsvrt::protocol::EncodeMonsterCreated(monster);
    if(monster.MovementInterval(1000)!=1200 || state[2]!=71 || state[3]!=0x78 || state[7]!=2 ||
       modifier[2]!=72 || modifier[7]!=32 || modifier[8]!=0xec || modifier[9]!=0xff || scene[31]!=2)
        return false;
    mainsvrt::Monster slow{};
    using mainsvrt::MonsterIceSlowChange;
    if(slow.AttachIceSlow(1000,1)!=MonsterIceSlowChange::Added || slow.iceSlowDeadline!=4000 ||
       slow.IceSlowExpired(3999) || !slow.IceSlowExpired(4000)) return false;
    const std::uint32_t durations[]{2250,1500,750,300,150};
    for(std::uint32_t i=0;i<5;++i) {
        if(slow.AttachIceSlow(1000,1)!=MonsterIceSlowChange::Refreshed || slow.iceSlowRefreshes!=i+1 ||
           slow.iceSlowDeadline!=1000+durations[i]) return false;
    }
    const auto cap=slow.iceSlowDeadline+600000u;
    if(slow.AttachIceSlow(cap-1,1)!=MonsterIceSlowChange::Rejected || slow.iceSlowRefreshes!=5 ||
       slow.AttachIceSlow(cap,1)!=MonsterIceSlowChange::Refreshed || slow.iceSlowRefreshes!=0 ||
       slow.iceSlowDeadline!=cap+3000) return false;
    slow.iceSlowActive=false;
    if(slow.AttachIceSlow(cap+1,1)!=MonsterIceSlowChange::Reactivated || slow.iceSlowRefreshes!=1 ||
       slow.iceSlowDeadline!=cap+1+2250) return false;
    mainsvrt::Monster wrapping{};
    if(wrapping.AttachIceSlow(0xfffffff0u,1)!=MonsterIceSlowChange::Added ||
       wrapping.IceSlowExpired(0xfffffff1u) || !wrapping.IceSlowExpired(0xfffffff0u+3000u)) return false;
    mainsvrt::CharacterProfile mage;mage.characterClass=1;mage.properties.intelligence=60;mage.properties.wisdom=1;
    mage.weapon.minimumMagic=70;mage.weapon.maximumMagic=68;
    const auto attack=mage.MagicAttack();
    return attack.minimumMagic==100 && attack.maximumMagic==100 &&
        mainsvrt::MageFireMpCost(7,2)==7 && mainsvrt::MageFireMpCost(7,4)==8 &&
        mainsvrt::MageFireInterval(1300,600,0)==1900 && mainsvrt::MageFireInterval(1300,600,4)==1640 &&
        mainsvrt::MageFireInterval(1300,600,5)==1575;
}
