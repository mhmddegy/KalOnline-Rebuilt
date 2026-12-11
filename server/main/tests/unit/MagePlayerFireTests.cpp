#include "mainsvrt/world/MagePlayerCombat.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/MageFire.h"

#include <cstdio>

bool RunMagePlayerFireTests()
{
    mainsvrt::CharacterProfile target;
    target.properties.level = 9;
    target.properties.intelligence = 1;
    for (unsigned klass = 0; klass < 3; ++klass) {
        target.characterClass = static_cast<std::uint8_t>(klass);
        constexpr int expected[] = {27, 34, 29};
        if (mainsvrt::PlayerFireResistance(target) != expected[klass]) return false;
    }
    target.characterClass = 1;
    target.properties.intelligence = 100;
    if (mainsvrt::PlayerFireResistance(target) != 35) return false;
    mainsvrt::MageFireInput input{1000, 0, 1900, 9, 9, 60, 100, 100, 27, 2, 271};
    mainsvrt::NormalAttackResult result{};
    unsigned draws = 0;
    const auto random = [&] { ++draws; return 0u; };
    if (!mainsvrt::ResolveMageFire(input, random, result) || result.hpLoss != 93 || draws != 1) return false;
    input.resistance = 35; draws = 0;
    if (!mainsvrt::ResolveMageFire(input, random, result) || result.hpLoss != 83 || draws != 1) return false;
    input.resistance = 27; input.nextAction = 2900; draws = 0;
    if (!mainsvrt::ResolveMageFire(input, random, result) || result.hpLoss || draws) return false;
    input.now = 1950; draws = 0;
    if (!mainsvrt::ResolveMageFire(input, random, result) || result.hpLoss != 46 || draws != 1) return false;
    input.now = 2900; input.targetHp = 85; draws = 0;
    if (!mainsvrt::ResolveMageFire(input, random, result) || result.hpLoss != 85 || draws != 1) return false;
    target.characterClass=0; target.properties.intelligence=1;
    if(mainsvrt::PlayerElementalResistance(target,1)!=27 || mainsvrt::PlayerElementalResistance(target,2)!=27) return false;
    input={1000,0,1400,9,9,60,100,100,27,2,271}; draws=0;
    if(!mainsvrt::ResolveMageIce(input,random,result) || result.hpLoss!=87 || draws!=1) return false;
    input.interval=1200; draws=0;
    if(!mainsvrt::ResolveMageLightning(input,0,random,result) || result.hpLoss!=83 || draws!=1) return false;
    input.rank=1;input.targetHp=1000;draws=0;
    if(!mainsvrt::ResolveMageFireExplosion(input,random,result) || result.hpLoss!=427 || draws!=1) return false;
    draws=0;
    if(!mainsvrt::ResolveMageIceLance(input,random,result) || result.hpLoss!=307 || draws!=1) return false;
    draws=0;
    if(!mainsvrt::ResolveMageCallLightning(input,0,random,result) || result.hpLoss!=321 || draws!=2) return false;
    mainsvrt::NormalAttackInput shot{1000,0,2800,9,9,1000,0,121,121,0,15,549};
    const auto nonfatalShot=[&] { return draws++ ? 10u : 0u; };
    draws=0;
    if(!mainsvrt::ResolvePlayerArcherShot(shot,2,40,nonfatalShot,result) || result.hpLoss!=205 || result.fatal || draws!=2) return false;
    shot.now=2400;shot.nextAction=3800;draws=0;
    if(!mainsvrt::ResolvePlayerArcherShot(shot,2,40,nonfatalShot,result) || result.hpLoss!=102 || result.fatal || draws!=2) return false;
    shot.now=1000;shot.nextAction=0;shot.interval=1000;draws=0;
    if(!mainsvrt::ResolvePlayerThunder(shot,2,random,result) || result.hpLoss!=152 || draws!=2) return false;
    draws=0;
    if(!mainsvrt::ResolvePlayerUpperSlash(shot,2,random,result) || result.hpLoss!=244 || draws!=3) return false;
    draws=0;
    if(!mainsvrt::ResolvePlayerFlameArrow(shot,2,random,result) || result.hpLoss!=124 || draws!=2) return false;
    draws=0;
    if(!mainsvrt::ResolvePlayerTranscendental(shot,2,random,result) || result.hpLoss!=513 || !result.fatal || draws!=2) return false;
    draws=0;
    const auto nonfatal=[&] { return draws++ ? 99u : 0u; };
    if(!mainsvrt::ResolvePlayerTranscendental(shot,2,nonfatal,result) || result.hpLoss!=410 || result.fatal || draws!=2) return false;
    return true;
}
