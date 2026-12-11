#include "mainsvrt/world/PlayerCombat.h"
#include "mainsvrt/world/PlayerDeath.h"
#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/CombatPackets.h"
#include "mainsvrt/protocol/Bulletin.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/NormalAttack.h"
#include "mainsvrt/world/PlayerBlocking.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/world/MageHealing.h"
#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/protocol/CharacterPersistence.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/PlayerScenePackets.h"

#include <cstdio>
#include <initializer_list>
#include <vector>

namespace {
bool Check(bool value, const char* text)
{
    if (!value) std::fprintf(stderr, "Player combat: %s\n", text);
    return value;
}
bool Swing(mainsvrt::NormalAttackInput input, int characterClass, std::initializer_list<std::uint32_t> dice,
           std::uint32_t damage)
{
    unsigned used = 0;
    mainsvrt::NormalAttackResult result{};
    const auto draw = [&] { const auto index = used++; return index < dice.size() ? dice.begin()[index] : 0u; };
    return mainsvrt::ResolvePlayerNormalAttack(input, characterClass, draw, result) &&
        result.hpLoss == damage && result.nextAction == input.now + input.interval && used == dice.size();
}

bool CheckRunSkillWire()
{
    using mainsvrt::CClientHandshake;
    using namespace mainsvrt::protocol;
    constexpr std::uint8_t row = 19;
    const auto index = CClientHandshake::EncodeByte(row,active_skill::running);
    const std::uint8_t start[]{index,CClientHandshake::EncodeByte(row,255)};
    const std::uint8_t stop[]{index,CClientHandshake::EncodeByte(row,0)};
    const std::uint8_t other[]{CClientHandshake::EncodeByte(row,1),start[1]};
    bool enabled = false;
    if (!Check(!DecodeRunSkillMode(row,start,1,enabled) && !enabled &&
        !DecodeRunSkillMode(row,other,sizeof other,enabled) && !enabled &&
        DecodeRunSkillMode(row,start,sizeof start,enabled) && enabled &&
        DecodeRunSkillMode(row,stop,sizeof stop,enabled) && !enabled,
        "Run uses the encrypted index and one mode byte with a quiet truncated request")) return false;
    const std::array<std::uint8_t,15> running{{15,0,71,4,3,2,1,1,0,0,0,0,0,0,0}};
    return Check(EncodePlayerMagicState(0x01020304,1) == running,"Run uses bit one in the ordinary QWORD state");
}

bool CheckProtectRange()
{
    using namespace mainsvrt;
    using protocol::StateMarkerType;
    protocol::StateMarkers markers;
    if (!Check(markers.AttachGroupTwoBuff(StateMarkerType::ProtectRange,301000,0) &&
        !markers.AttachGroupTwoBuff(StateMarkerType::ProtectRange,302000,0) &&
        markers.At(0).remainingSeconds == 301000, "Protect Range keeps the first deadline")) return false;

    NormalAttackInput input{1000,0,1000,9,9,1000,0,100,100,1,20,271};
    input.targetRangeProtected = true;
    NormalAttackResult result{};
    unsigned used = 0;
    std::uint32_t value = 0;
    const auto draw = [&] { ++used; return value; };
    const auto absorbed = [&] { return used == 1 && !result.hpLoss && result.rangeProtectionConsumed && !result.fatal; };
    if (!Check(ResolvePlayerNormalAttack(input,2,draw,result) && absorbed(), "ranged normal hit consumes before fatal draw")) return false;
    used = 0;
    if (!Check(ResolvePlayerArcherShot(input,2,5,draw,result) && absorbed(), "Shot consumes the same protection")) return false;
    used = 0;
    if (!Check(ResolvePlayerFlameArrow(input,2,draw,result) && absorbed(), "Flame Arrow consumes the same protection")) return false;
    used = 0;
    if (!Check(ResolvePlayerNormalAttack(input,0,draw,result) && used == 2 && result.hpLoss == 104 &&
        !result.rangeProtectionConsumed, "melee neither consumes nor blocks Protect Range")) return false;
    used = 0;
    value = 99;
    if (!Check(ResolvePlayerNormalAttack(input,2,draw,result) && used == 1 && !result.rangeProtectionConsumed &&
        !result.hpLoss, "a ranged miss keeps the protection")) return false;
    used = 0;
    value = 0;
    input.defense = 100;
    if (!Check(ResolvePlayerNormalAttack(input,2,draw,result) && used == 1 && !result.rangeProtectionConsumed &&
        !result.hpLoss, "zero reduced damage keeps Protect Range")) return false;
    used = 0;
    input.defense = 1;
    input.targetRangeProtected = false;
    input.absorption = 15;
    value = 9; // Draw 10 at the inclusive Shot threshold.
    if (!Check(ResolvePlayerArcherShot(input,2,5,draw,result) && used == 2 && result.hpLoss == 167 && result.fatal &&
        !result.rangeProtectionConsumed, "post-consumption Shot adds fatal power to half the positive damage")) return false;
    used = 0;
    value = 10;
    return Check(ResolvePlayerArcherShot(input,2,5,draw,result) && used == 2 && result.hpLoss == 134 &&
        !result.rangeProtectionConsumed && !result.fatal, "Shot fatal threshold leaves roll 11 nonfatal");
}

bool CheckStrengthenFatalModifier()
{
    using namespace mainsvrt;
    CharacterProfile player{};
    player.characterClass=1;
    if (!player.EnsureModifierState()) return false;
    const ItemModifier bonus{ItemModifierProperty::Internal31,5,0,0};
    const auto before=player.SkillInternal31(true);
    const auto add=player.modifiers.Modify(bonus,true);
    if (!Check(add.handled && !add.hasNotice && player.SkillInternal31(true)==before+5,
        "Strengthen Fatal increases the existing percent fatal channel silently")) return false;
    const auto remove=player.modifiers.Modify(bonus,false);
    return Check(remove.handled && !remove.hasNotice && player.SkillInternal31(true)==before,
        "Strengthen Fatal removal restores the fatal channel");
}

bool CheckPurgeEffectOrder()
{
    using namespace mainsvrt;
    CharacterProfile player{};
    using Effect=CharacterProfile::PurgeEffect;
    const auto order=[&](Effect effect) { return player.purgeOrder[static_cast<std::size_t>(effect)]; };
    if (!player.AttachStun(100,1000) || !player.AttachPoison(101,2000,12) || !player.AttachFreeze(102,1000)) return false;
    if (!Check(order(Effect::Stun)<order(Effect::Poison) && order(Effect::Poison)<order(Effect::Freeze),
        "group-four effects retain original newest-first attachment order")) return false;
    const auto poisonOrder=order(Effect::Poison);
    player.AttachPoison(103,2000,14);
    if (!Check(order(Effect::Poison)==poisonOrder && player.poisonRefreshes==1,
        "refresh preserves the original group-four list position")) return false;
    player.poisonTracked=false;player.poisonRefreshes=0;player.magicState &= ~std::uint64_t{0x1000};
    if (!player.AttachPoison(104,2000,16)) return false;
    return Check(order(Effect::Poison)>order(Effect::Freeze) && player.poisonRefreshes==0,
        "after node deletion a new poison effect starts fresh at the list head");
}

bool CheckMageHealing()
{
    using namespace mainsvrt;
    using Skill=MageHealingSkill;
    unsigned draws=0;
    const auto draw=[&] {++draws;return 5u;};
    MageHealingInput input{100,0,2400,1,9,60};
    MageHealingEffect effect;
    if(!Check(MageHealingMpCost(Skill::Self,6,1)==12 && MageHealingMpCost(Skill::Targeted,8,1)==10 &&
        ResolveMageHealing(Skill::Self,input,draw,effect) && effect.amount==100 && effect.nextDeadline==2500 && draws==1,
        "self-heal applies the rank-one cap after the draw and pacing"))return false;
    if(!Check(ResolveMageHealing(Skill::Targeted,input,draw,effect) && effect.amount==112 && draws==2,
        "targeted heal uses the supplied level and effective Wisdom"))return false;
    input.deadline=1300;
    input.level=100;
    input.wisdom=250;
    if(!Check(ResolveMageHealing(Skill::Targeted,input,draw,effect) && effect.amount==70 && effect.nextDeadline==2500,
        "targeted heal caps before applying the half-interval ratio"))return false;
    input.rank=2;
    input.level=60;
    input.wisdom=80;
    if(!Check(ResolveMageHealing(Skill::Self,input,draw,effect) && effect.amount==142 && draws==4,
        "self-heal paces only the stat term before the cap"))return false;
    input.interval=0;
    if(!Check(!ResolveMageHealing(Skill::Self,input,draw,effect) && draws==4 && effect.amount==142,
        "zero configured interval leaves output and random owner untouched"))return false;
    input={100,0,90000,1,9,1,271};
    if(!Check(IsMageHealingSkill(29) && MageHealingMpCost(Skill::Quick,112,1)==112 &&
        ResolveMageHealing(Skill::Quick,input,draw,effect) && effect.amount==67 && effect.nextDeadline==90100 && draws==4,
        "quick heal uses one quarter of recipient max HP and no random draw"))return false;
    input.deadline=45100;
    if(!Check(ResolveMageHealing(Skill::Quick,input,draw,effect) && effect.amount==33 && draws==4,
        "quick heal applies original half-interval pacing"))return false;
    input={100,0,90000,1,9,1,271};
    if(!Check(IsMageHealingSkill(55) && MageHealingMpCost(Skill::Instance,190,1)==220 &&
        ResolveMageHealing(Skill::Instance,input,draw,effect) && effect.amount==94 && effect.nextDeadline==90100 && draws==4,
        "Healing Instance uses 35 percent of target max HP without a random draw"))return false;
    input.deadline=45100;input.rank=3;
    if(!Check(ResolveMageHealing(Skill::Instance,input,draw,effect) && effect.amount==101 && draws==4,
        "Healing Instance uses rank-three 75 percent before half-cooldown pacing"))return false;
    unsigned plusDraws=0;
    const auto plusDraw=[&] {++plusDraws;return 5u;};
    input={100,0,2100,1,9,1,271};
    if(!Check(IsMageHealingSkill(22) && MageHealingMpCost(Skill::Plus,39,1)==41 &&
        ResolveMageHealing(Skill::Plus,input,plusDraw,effect) && effect.amount==554 && effect.nextDeadline==2200 && plusDraws==1,
        "plus heal uses level, wisdom and one rank-bounded draw"))return false;
    input.deadline=1150;
    if(!Check(ResolveMageHealing(Skill::Plus,input,plusDraw,effect) && effect.amount==277 && plusDraws==2,
        "plus heal applies pacing after nominal amount"))return false;
    unsigned restorationDraws=0;
    const auto restorationDraw=[&] {++restorationDraws;return 100u;};
    input={100,0,2100,1,51,30,2000};
    if(!Check(IsMageHealingSkill(35) && MageHealingMpCost(Skill::Restoration,39,1)==41 &&
        ResolveMageHealing(Skill::Restoration,input,restorationDraw,effect) && effect.amount==1060 &&
        effect.nextDeadline==2200 && restorationDraws==1,
        "Restoration adds effective Wisdom and inclusive random roll before cap"))return false;
    input.deadline=1150;input.wisdom=300;
    if(!Check(ResolveMageHealing(Skill::Restoration,input,restorationDraw,effect) && effect.amount==800 && restorationDraws==2,
        "Restoration caps at 1600 before half-interval pacing"))return false;
    input={100,0,1800,1,9,32};
    if(!Check(IsMageHealingSkill(28) && MageHealingMpCost(Skill::Party,58,1)==62 &&
        ResolveMageHealing(Skill::Party,input,draw,effect) && effect.amount==180 && effect.nextDeadline==1900 && draws==5,
        "party heal uses the configured mana plus four per rank and clamps nominal healing"))return false;
    input.deadline=1000;
    if(!Check(ResolveMageHealing(Skill::Party,input,draw,effect) && effect.amount==90 && draws==6,
        "party heal applies pacing after the signed cap"))return false;
    input={100,0,1800,1,9,1};
    const auto originalPartyRoll=[&] {++draws;return 7u;};
    if(!Check(ResolveMageHealing(Skill::Party,input,originalPartyRoll,effect) && effect.amount==169 && draws==7,
        "level-nine Wisdom-one party heal reproduces the original amount with roll seven"))return false;
    input={100,0,1800,2,9,14};
    const auto upperPartyRoll=[&] {++draws;return 20u;};
    if(!Check(ResolveMageHealing(Skill::Party,input,upperPartyRoll,effect) && effect.amount==258 && draws==8 &&
        InMagePartyHealingRange(300,300,172,428) && !InMagePartyHealingRange(300,300,429,300) &&
        !InMagePartyHealingRange(300,300,300,171), "uncapped party heal includes its upper roll and inclusive square range"))return false;
    unsigned partyPlusDraws=0;
    const auto partyPlusDraw=[&] {++partyPlusDraws;return 7u;};
    input={100,0,1900,1,9,1};
    if(!Check(IsMageHealingSkill(57) && MageHealingMpCost(Skill::PartyPlus,72,1)==87 &&
        ResolveMageHealing(Skill::PartyPlus,input,partyPlusDraw,effect) && effect.amount==563 &&
        effect.nextDeadline==2000 && partyPlusDraws==1,
        "Healing Party Plus uses level, inclusive draw and rank-based MP"))return false;
    input.deadline=1050;
    if(!Check(ResolveMageHealing(Skill::PartyPlus,input,partyPlusDraw,effect) && effect.amount==281 && partyPlusDraws==2,
        "Healing Party Plus scales the nominal heal by the remaining cooldown"))return false;
    input={100,0,900000,1,9,1};
    if(!Check(IsMageHealingSkill(58) && MageHealingMpCost(Skill::PartyInstance,400,1)==440 &&
        ResolveMageHealing(Skill::PartyInstance,input,partyPlusDraw,effect) && effect.amount==563 && partyPlusDraws==3,
        "Healing Party Instance retains the original inherited nominal percentage"))return false;
    const std::array<std::uint8_t,17> partyEffect{{17,0,10,4,28,4,3,2,1,8,7,6,5,180,0,0,0}};
    if(!Check(protocol::EncodePartyHealingEffect(28,0x01020304,0x05060708,180)==partyEffect,
        "party heal sight effect retains nominal amount and secondary zero"))return false;
    const std::array<std::uint8_t,14> packet{{14,0,63,10,4,3,2,1,8,7,6,5,0,2}};
    return Check(protocol::EncodeSupportSkillResult(10,0x01020304,0x05060708,2)==packet,
        "compact healing result retains both runtime IDs and support form zero");
}

bool CheckPaidDeathBuffs()
{
    using namespace mainsvrt;
    using namespace mainsvrt::protocol;
    const std::uint32_t fees[2][3] = {{198, 534, 792}, {108, 291, 432}};
    const std::uint8_t hours[] = {1, 3, 5};
    for (std::uint8_t selection = 0; selection != 2; ++selection) {
        for (std::size_t i = 0; i != 3; ++i) {
            const auto plan = PlanPaidDeathBuffPurchase(6, selection, hours[i]);
            if (!Check(plan.fee == fees[selection][i] && plan.remainingSeconds == hours[i] * 3600u,
                "paid protection fee and relative duration")) return false;
        }
    }
    if (!Check(PlanPaidDeathBuffPurchase(7, 0, 3).fee == 726 &&
        !PlanPaidDeathBuffPurchase(5, 0, 1).fee && !PlanPaidDeathBuffPurchase(6, 2, 1).fee &&
        !PlanPaidDeathBuffPurchase(6, 0, 2).fee, "paid protection floor and input gates")) return false;

    constexpr std::uint8_t row = 6;
    const std::uint8_t body[] = {CClientHandshake::EncodeByte(row, 1), CClientHandshake::EncodeByte(row, 5)};
    PaidDeathBuffRequest request;
    if (!Check(!DecodePaidDeathBuffRequest(row, body, 1, request) &&
        DecodePaidDeathBuffRequest(row, body, sizeof body, request) && request.selection == 1 && request.hours == 5,
        "paid protection request uses two cipher bytes")) return false;

    const std::uint8_t stored[] = {3,16,3,0,0,0,17,5,0,0,0,16,7,0,0,0};
    const auto* cursor = stored;
    StateMarkers markers;
    const auto experience = StateMarkerType::DeathExperienceProtection;
    const auto countedDeath = StateMarkerType::DeathCountProtection;
    if (!Check(DecodeStateMarkers(cursor, stored + sizeof stored, markers) && cursor == stored + sizeof stored &&
        markers.Size() == 3 && markers.At(0).type == experience && markers.At(0).remainingSeconds == 7 &&
        markers.At(1).type == countedDeath && markers.At(1).remainingSeconds == 5 &&
        markers.At(2).type == experience && markers.At(2).remainingSeconds == 3 &&
        !IsEpochStateMarker(experience) && !markers.Attach(experience, 42), "paid rows keep relative time and loaded duplicates")) return false;
    if (!Check(EncodeStateMarker(0x11223344, experience, 10800, main_to_db::StateMarkerMode::Insert) ==
        StateMarkerPacket{{13,0,25,0x44,0x33,0x22,0x11,16,0x30,0x2A,0,0,0}} &&
        EncodeEpochStateAdd(PaidDeathBuffMask(experience), 10800) ==
        std::array<std::uint8_t, 16>{{16,0,68,74,0x80,0,0,0,0,0,0,0,0x30,0x2A,0,0}} &&
        EncodeEpochStateRemove(PaidDeathBuffMask(countedDeath)) ==
        std::array<std::uint8_t, 12>{{12,0,68,75,0,1,0,0,0,0,0,0}}, "paid state packets preserve type, mask and relative seconds")) return false;

    CharacterProfile death;
    death.properties.level = 6;
    death.properties.killed = 4;
    death.extendedMagicState = deathExperienceProtectionMask | deathCountProtectionMask;
    ApplyPaidDeathBuffs(death, true);
    death.extendedMagicState = 0;
    if (!Check(death.properties.killed == 4 && PlayerRevivalPenalty(death, 0).amount == 5 && death.transientState == 0,
        "paid death protects the counter and latches one reduced revival penalty")) return false;
    ApplyPaidDeathBuffs(death, true);
    return Check(death.properties.killed == 5 && PlayerRevivalPenalty(death, 0).amount == 16,
        "ordinary counted death and penalty resume after protection removal");
}
}

bool RunPlayerCombatTests()
{
    using namespace mainsvrt;
    if (!CheckPaidDeathBuffs()) return false;
    if (!CheckRunSkillWire()) return false;
    if (!CheckProtectRange()) return false;
    if (!CheckStrengthenFatalModifier()) return false;
    if (!CheckPurgeEffectOrder()) return false;
    if (!CheckMageHealing()) return false;
    NormalAttackInput input{1000, 0, 1000, 2, 2, 1016, 1, 20, 20, 0, 15, 149};
    if (!Check(Swing(input, 0, {0,99}, 22) && Swing(input, 1, {0,99}, 17) &&
               Swing(input, 0, {99}, 0), "fixed20 absorption15/class0 correction and exact hit/fatal draw order")) return false;
    input.maximumAttack = 21;
    if (!Check(Swing(input, 0, {0,0,99}, 22), "attack draw follows hit and precedes fatal")) return false;
    input.maximumAttack = 20;
    input.attackerLevel = 22;
    if (!Check(Swing(input,0,{0,99},26), "positive level correction caps at20percent without monster correction")) return false;
    input.attackerLevel=2; input.targetLevel=22;
    if (!Check(Swing(input,0,{0,99},18), "negative correction preserves signed truncation")) return false;
    input.targetLevel=2; input.now=500; input.nextAction=1000;
    if (!Check(Swing(input,0,{0,99},11), "half-clock swing scales before absorption and class correction")) return false;
    input.now=0;
    if (!Check(Swing(input,0,{0},0), "zero elapsed swing still consumes hit but no fatal")) return false;

    CharacterProfile a,b;
    a.properties.currentHp=b.properties.currentHp=149;
    a.properties.level=b.properties.level=2;
    if (!Check(!PermitsPlayerKilling(a,b,0,0), "two neutral players cannot attack")) return false;
    a.generalState=character_state::playerKilling;
    if (!Check(PermitsPlayerKilling(a,b,0,0) && !PermitsPlayerKilling(a,a,0,0) &&
        !PermitsPlayerKilling(a,b,0x20000,0) && !PermitsPlayerKilling(a,b,0,0x40000) &&
        PermitsPlayerKilling(a,b,0x40000,0), "PK terrain differs for flagged and neutral players")) return false;
    b.generalState=character_state::playerKilling;
    if (!Check(PermitsPlayerKilling(a,b,0,0x40000), "flagged target uses only terrain20000 mask")) return false;
    for (const auto magic : {std::uint64_t{0x100},std::uint64_t{0x10000000},std::uint64_t{0x80000},std::uint64_t{0x2000}<<32}) {
        a.magicState=magic;
        if (!Check(!PermitsPlayerKilling(a,b,0,0), "attacker magic protection blocks PK eligibility")) return false;
    }
    a.magicState=0;b.properties.map=1;
    if (!Check(!PermitsPlayerKilling(a,b,0,0), "same map gate")) return false;
    b.properties.map=0;b.deleting=true;
    if (!Check(!PermitsPlayerKilling(a,b,0,0), "deleted target gate")) return false;
    b.deleting=false;
    for(const auto role : {-1,0,1,2,3,255,0x123}) {
        a.properties.combatRole=role;ApplyPlayerKillingRole(a);
        if(!Check(a.properties.combatRole==(role<3?3:role),"signed full-width PK floor"))return false;
    }
    a.properties.combatRole=0x123;
    const auto saved=protocol::EncodeCharacterSave(1,a.properties);
    const auto snapshot=protocol::EncodeCharacterPropertySnapshot(a);
    if(!Check(a.properties.combatRole==0x123&&saved[19]==0x23&&snapshot[5]==0x23,"wire-only role byte narrowing"))return false;
    for(const auto role : {-1,0,1,3,255}) {
        a.properties.combatRole=role;DecayPlayerCombatRole(a,0);
        if(!Check(a.properties.combatRole==(role<=0?role:role<=3?0:role-3),"normal terrain role decay"))return false;
        a.properties.combatRole=role;DecayPlayerCombatRole(a,0x40000);
        if(!Check(a.properties.combatRole==(role<=0?role:role-1),"protected terrain role decay"))return false;
    }
    a.properties.combatRole=3;a.generalState=0;DecayPlayerCombatRole(a,0);
    if(!Check(a.properties.combatRole==3,"unflagged minute producer remains unchanged"))return false;
    b.properties.level=20;b.armor.defense={{5,7}};
    if(!Check(PlayerTargetDefense(b,0)==10&&PlayerTargetDefense(b,2)==27&&b.PhysicalDefense(0)==5,
        "player-only class/type innate defense leaves monster defense unchanged"))return false;
    std::vector<std::uint8_t> load{0,'A',0,0,0,2};
    load.insert(load.end(),14,0); // Contribution, EXP and actual guild DWORD.
    load.insert(load.end(),{255,60,1,1,1,5,149,0,157,0});
    load.insert(load.end(),35,0); // Points, killed/map, XYZ/appearance/rage, six counts and guild footer.
    CItemDefinitions definitions;
    CharacterProfile decoded;
    if(!Check(DecodeCharacterProfile(load.data(),load.size(),0,definitions,1,decoded)&&
        decoded.properties.combatRole==255,"load role255 independently of guild membership"))return false;
    load[16]=1;
    if(!Check(DecodeCharacterProfile(load.data(),load.size(),0,definitions,1,decoded) &&
        decoded.guildId==1 && decoded.properties.combatRole==255 &&
        !decoded.guildTrailer.hasSnapshot && !decoded.guildAssociated,
        "saved guild ID and combat role decode independently before association"))return false;
    load[16]=0;load.back()=1;
    if(!Check(!DecodeCharacterProfile(load.data(),load.size(),0,definitions,1,decoded),"reject nonzero guild footer"))return false;
    using protocol::StateMarkerType;
    protocol::StateMarkers markers;
    if(!Check(markers.Attach(StateMarkerType::Knockout,61)&&markers.Attach(StateMarkerType::PlayerKillerDeath,62)&&
        !markers.Attach(StateMarkerType::Knockout,999)&&markers.begin()->type==StateMarkerType::PlayerKillerDeath&&
        markers.Find(StateMarkerType::Knockout)->remainingSeconds==61,"head insertion and same-type first winner"))return false;
    markers.Remove(StateMarkerType::PlayerKillerDeath);
    if(!Check(markers.begin()->type==StateMarkerType::Knockout&&markers.Find(StateMarkerType::PlayerKillerDeath)==nullptr,"unlink preserves remaining marker ownership"))return false;
    const std::uint8_t rows[]={3,65,61,0,0,0,67,62,0,0,0,65,99,0,0,0};
    const auto* cursor=rows;
    if(!Check(protocol::DecodeStateMarkers(cursor,rows+sizeof rows,markers)&&cursor==rows+sizeof rows&&
        markers.begin()->type==StateMarkerType::PlayerKillerDeath&&markers.Find(StateMarkerType::Knockout)->remainingSeconds==61,
        "decode original row order and discard duplicate incoming marker"))return false;
    const std::uint8_t defeat[]={1,66,88,0,0,0};cursor=defeat;
    if(!Check(protocol::DecodeStateMarkers(cursor,defeat+sizeof defeat,markers) &&
        markers.Find(StateMarkerType::PlayerKillerDefeat) &&
        markers.Find(StateMarkerType::PlayerKillerDefeat)->remainingSeconds==88,
        "PK defeat marker66 is retained for transient state restoration"))return false;
    const std::uint8_t unknown[]={1,255,88,0,0,0};cursor=unknown;
    if(!Check(!protocol::DecodeStateMarkers(cursor,unknown+sizeof unknown,markers),"unknown marker is rejected"))return false;
    const auto marker=protocol::EncodeStateMarker(0x12345678,StateMarkerType::PlayerKillerDeath,600,protocol::main_to_db::StateMarkerMode::Insert);
    if(!Check(marker==protocol::StateMarkerPacket{{13,0,25,0x78,0x56,0x34,0x12,67,0x58,2,0,0,0}},"DB25 PK-death marker exact type, width and mode"))return false;
    std::vector<protocol::BulletinRow> bulletin;
    for (int i=0;i<21;++i) protocol::InsertLiveBulletin(bulletin,"guild",std::to_string(i),"victim");
    if(!Check(bulletin.size()==20 && bulletin.front()[17]=='2' && bulletin.front()[18]=='0' &&
        bulletin.back()[17]=='1' && bulletin.front()[34]=='v',
        "live PK bulletin prepends and drops the oldest at twenty"))return false;
    CharacterProfile death;death.properties.level=6;
    for(const auto flags:{0u,64u,32u,128u,128u|64u}) {
        death.transientState=flags;
        const auto penalty=PlayerRevivalPenalty(death,0);
        const auto expected=flags==0?10u:flags==64?1u:flags==(128|64)?0u:5u;
        if(!Check(penalty.notify&&penalty.amount==expected&&death.transientState==0,"revival flag-specific division order and consumption"))return false;
    }
    death.properties.level=5;death.transientState=64;
    if(!Check(!PlayerRevivalPenalty(death,0).notify&&death.transientState==64,"low level retains transient penalty state"))return false;
    death.properties.level=6;
    if(!Check(!PlayerRevivalPenalty(death,0x100000).notify&&death.transientState==64,"raw no-loss terrain retains penalty state"))return false;
    death.transientState=256|64;
    if(!Check(!PlayerRevivalPenalty(death,0).notify&&death.transientState==64,"no-loss transient takes precedence and only clears itself"))return false;
    const auto killed=protocol::EncodeKilledByPlayerKiller(0x12345678);
    if(!Check(killed==std::array<std::uint8_t,8>{{8,0,95,3,0x78,0x56,0x34,0x12}},"private95 penalty carries full attacker runtime ID"))return false;
    return true;
}
