#include "mainsvrt/world/ItemEnforceMix.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ItemEnforceMix.h"
#include "mainsvrt/net/ClientHandshake.h"

#include <array>
#include <cstdint>
#include <cstdio>
#include <limits>

namespace {
using namespace mainsvrt;
using Mode=protocol::client_to_main::itemEnforceMix::Mode;
using Outcome=ItemEnforceMixOutcome;
using Refusal=ItemEnforceMixRefusal;
bool Check(bool value,const char* reason)
{
    if (!value) std::fprintf(stderr,"FAIL item Enforce/Mix: %s\n",reason);
    return value;
}
ItemEnforceMixInput Input(Mode mode=Mode::Enforce)
{
    ItemEnforceMixInput input;
    input.mode=mode;input.walletPresent=true;input.walletQuantity=1000000;
    input.items[0]={true,100,61040,1,0,{40,0,0}};
    input.items[1]={true,101,906,2,0,{0,15,-1}};
    input.items[2]={true,102,61041,1,0,{42,4,0}};
    input.items[3]={true,103,895,2,0,{0,15,-1}};
    input.items[4]={true,104,896,2,0,{0,15,-1}};
    return input;
}
bool RecipesAndBothQuantityTables()
{
    const int levels[]{40,45,48,50,53,56,59,62,65};
    const int reagentLevels[]{40,45,48,50,50,53,53,56,59};
    const int armorLevels[]{42,42,46,46,50,50,50,50,50};
    const int validatorMinimum[]{1,5,10,15,20,25,30,35,40};
    const int debits[]{1,2,4,6,6,20,20,75,450};
    const int thresholds[]{10,10,7,7,5,4,3,3,3};
    for (std::size_t i=0;i<9;++i) {
        for (const auto mode : {Mode::Enforce,Mode::Mix}) {
            auto input=Input(mode);
            input.items[0].definition.baseLevel=levels[i];
            input.items[1].quantity=1000;
            input.items[2].definition={armorLevels[i],5,0};
            unsigned draws=0;
            auto plan=BeginItemEnforceMix(input,[&] { ++draws;return static_cast<std::uint32_t>(thresholds[i]); });
            if (!Check(plan.outcome==(mode==Mode::Mix ? Outcome::Mixed : Outcome::Enforced) &&
                plan.reagentQuantity==static_cast<unsigned>(debits[i]) && draws==1 &&
                plan.fee==(mode==Mode::Mix ? 70000u : 30000u),"all nine exact recipes/debits/rate-inclusive boundary")) return false;
            plan=BeginItemEnforceMix(input,[&] { ++draws;return static_cast<std::uint32_t>(thresholds[i]+1); });
            if (!Check(plan.outcome==Outcome::Failed && draws==2,"threshold+1 fails with no premature damage draw")) return false;
            const auto minimum=(validatorMinimum[i]>debits[i] ? validatorMinimum[i] : debits[i]);
            input.items[1].quantity=minimum-1;draws=0;
            plan=BeginItemEnforceMix(input,[&] { ++draws;return 0u; });
            if (!Check(plan.outcome==Outcome::Refused && !draws,"both distinct906 validation tables apply")) return false;
            input.items[1].quantity=minimum;
            if (!Check(BeginItemEnforceMix(input,[] { return 0u; }).outcome==
                (mode==Mode::Mix ? Outcome::Mixed : Outcome::Enforced),"minimum acceptance is not collapsed to debit")) return false;
            input.items[1].index=61042;input.items[1].quantity=-1;
            input.items[1].definition.baseLevel=reagentLevels[i];
            if (!Check(BeginItemEnforceMix(input,[] { return 0u; }).reagentQuantity==1,
                "ordinary reagent uses level match and no invented positive quantity gate")) return false;
            input.items[1].definition.baseLevel=reagentLevels[i]+1;
            if (!Check(BeginItemEnforceMix(input,[] { return 0u; }).outcome==Outcome::Refused,
                "ordinary reagent wrong base level")) return false;
        }
    }
    auto input=Input();input.items[0].definition.baseLevel=45;
    input.items[1].definition.baseLevel=45;input.items[1].quantity=2;
    input.items[2].definition={42,5,0};
    return Check(BeginItemEnforceMix(input,[] { return 0u; }).outcome==Outcome::Enforced,
        "906 with matching ordinary base level bypasses only validator alternative, not outer minimum");
}
bool IgnoreUnsupportedOperands()
{
    for (const auto mode : {Mode::Enforce, Mode::Mix, Mode::AlternateEnforce}) {
        const unsigned count = mode == Mode::Enforce ? 4 : 5;
        for (unsigned i = 0; i < count; ++i) {
            auto input = Input(mode);
            input.items[i].unsupportedOperand = true;
            unsigned draws = 0;
            const auto plan = BeginItemEnforceMix(input, [&] { ++draws; return 0u; });
            if (!Check(plan.outcome == Outcome::Ignored && !draws && !plan.fee,
                       "ignore unsupported operands before RNG or a fee")) return false;
        }
    }
    return true;
}
bool GatesAndSelection()
{
    for (const auto mode : {Mode::Enforce,Mode::Mix,Mode::AlternateEnforce}) {
        auto input=Input(mode);input.items[0].info=protocol::item_enforce_info::level2;
        const auto refused=[&](const ItemEnforceMixInput& value,Refusal reason) {
            unsigned draws=0;const auto plan=BeginItemEnforceMix(value,[&] { ++draws;return 0u; });
            return plan.outcome==Outcome::Refused && plan.refusal==reason && !draws;
        };
        auto changed=input;changed.walletPresent=false;
        if (!Check(refused(changed,Refusal::Money),"wallet pointer first")) return false;
        changed=input;changed.walletQuantity=-1;
        if (!Check(refused(changed,Refusal::Money),"wallet funding is signed DWORD")) return false;
        changed=input;changed.walletQuantity=mode==Mode::Mix ? 69999 : 29999;
        if (!Check(refused(changed,Refusal::Money),"strict fee lower bound")) return false;
        changed=input;changed.items[0].found=false;
        if (!Check(refused(changed,Refusal::MissingTarget),"owned target lookup")) return false;
        const Refusal missing[]{Refusal::MissingReagent,Refusal::MissingArmor,Refusal::MissingOptionA,Refusal::MissingOptionB};
        for (unsigned i=1;i<5;++i) {
            if (i==4 && mode==Mode::Enforce) continue;
            changed=input;changed.items[i].found=false;
            if (!Check(refused(changed,missing[i-1]),"all required owned IIDs")) return false;
        }
        changed=input;changed.items[0].definition.baseLevel=41;
        if (!Check(refused(changed,Refusal::Recipe),"unlisted target grade is rejected before RNG")) return false;
        for (const int subtype : {0,3,9,-1,21}) {
            changed=input;changed.items[2].definition.subtype=subtype;
            if (!Check(refused(changed,Refusal::Recipe),"armor4..8 restriction")) return false;
        }
        for (int subtype=4;subtype<=8;++subtype) {
            changed=input;changed.items[2].definition.subtype=subtype;
            if (!Check(BeginItemEnforceMix(changed,[] { return 0u; }).outcome!=Outcome::Refused,
                "five body subtypes accepted by first recipe")) return false;
        }
        // No target Info1 gate and no target/reagent alias gate is present in these owners.
        changed=input;changed.items[0].info|=65;changed.items[1].id=changed.items[0].id;
        if (!Check(BeginItemEnforceMix(changed,[] { return 0u; }).outcome!=Outcome::Refused,
            "model preserves ungated ownership/Info admission without claiming unsafe runtime parity")) return false;
    }
    auto mix=Input(Mode::Mix);mix.items[4].id=mix.items[3].id;
    if (!Check(BeginItemEnforceMix(mix,[] { return 0u; }).refusal==Refusal::SameOptions,"Mix options equality")) return false;
    mix=Input(Mode::Mix);
    for (const int index : {769,780,801}) {
        mix.items[0].index=index;
        if (!Check(BeginItemEnforceMix(mix,[] { return 0u; }).refusal==Refusal::MixedTarget,"mixed prototype range exclusion")) return false;
    }
    return true;
}
bool InfoTransitionsAndDraws()
{
    auto input=Input();
    for (int index=895;index<=903;++index) {
        input.items[0].info=136|0x7ff00;input.items[3].index=index;
        const auto plan=BeginItemEnforceMix(input,[] { return 10u; });
        if (!Check(plan.firstClearInfo==136 && plan.finalInfo==(136u|0x80000u|(0x100u<<(index-895))) &&
            !plan.clearLevel1,"all nine option bits after complete clear")) return false;
    }
    input=Input();input.items[3].index=123;
    if (!Check(BeginItemEnforceMix(input,[] { return 0u; }).finalInfo==0x80000,"unknown option still consumes/succeeds without option bit")) return false;
    input.items[0].info=0x80000;
    auto plan=BeginItemEnforceMix(input,[] { return 0u; });
    if (!Check(plan.clearLevel1 && plan.finalInfo==0x100000,"existing level1 gets separate clear and level2")) return false;
    input.mode=Mode::AlternateEnforce;input.items[0].info=0x7ff88;input.items[3].index=904;
    unsigned draws=0;plan=BeginItemEnforceMix(input,[&] { ++draws;return 0u; });
    if (!Check(plan.outcome==Outcome::PartialRefusal && plan.firstClearInfo==136 && draws==1,
        "special option withoutlevel2 rejects after target clear and after draw")) return false;
    input.items[0].info|=0x100000;
    if (!Check(BeginItemEnforceMix(input,[] { return 0u; }).finalInfo==(136u|0x120000),"904 on existing level2")) return false;
    input.items[3].index=905;input.items[4].index=904;
    if (!Check(BeginItemEnforceMix(input,[] { return 0u; }).finalInfo==(136u|0x140000),"optionA special takes precedence")) return false;
    input.items[3].index=123;input.items[4].index=905;
    if (!Check(BeginItemEnforceMix(input,[] { return 0u; }).finalInfo==(136u|0x140000),"otherwise select optionB")) return false;
    input=Input();draws=0;
    plan=BeginItemEnforceMix(input,[&] { ++draws;return 99u; });
    if (!Check(plan.outcome==Outcome::Failed && draws==1,"damage draw deferred until caller fee/notice stages")) return false;
    const auto damage=FinishItemEnforceMixFailure(5,[&] { ++draws;return 0u; });
    if (!Check(damage.loss==5 && damage.endurance==0 && damage.destroyed && draws==2,"failure loss lower bound and exact destruction")) return false;
    const auto high=FinishItemEnforceMixFailure(100,[] { return 5u; });
    if (!Check(high.loss==10 && high.endurance==90 && !high.destroyed,"inclusive loss10")) return false;
    const auto wrapped=FinishItemEnforceMixFailure((std::numeric_limits<std::int32_t>::min)(),[] { return 0u; });
    return Check(wrapped.endurance==2147483643 && !wrapped.destroyed,"DWORD subtraction then signed comparison without C++ overflow");
}
bool RewardTableAndCopy()
{
    const int levels[]{40,45,48,50,53,56,59,62,65};
    const int first[]{769,772,775,778,782,786,790,794,798};
    for (std::size_t i=0;i<9;++i) {
        for (const int kind : {0,1,-1,2}) for (const int subtype : {0,1,2,21}) {
            auto input=Input(Mode::Mix);input.items[0].definition={levels[i],subtype,kind};
            input.items[1].quantity=1000;input.items[2].definition={i<2?42:i<4?46:50,5,0};
            const int delta=i<3 ? (kind==0 ? 0 : kind==1 ? 2 : 1) :
                (kind==0 ? (subtype!=0) : kind==1 ? 3 : 2);
            if (!Check(BeginItemEnforceMix(input,[] { return 0u; }).rewardIndex==first[i]+delta,
                "all33 hardcoded rewards and signeddefaultclass")) return false;
        }
    }
    protocol::InventoryItem source{100,61040,7,136,1,145,false};
    source.prefixResolved=true;source.weapon={true,13,7,1,2,3,4,1,6,7,8};
    protocol::InventoryItem reward{0,769,0,0,1,3,false};
    reward.weapon={true,90,80,0,0,0,0,0,9,0,0};
    const auto copy=CopyMixRewardFields(source,reward,0x004e0044);
    const protocol::MixMetadataField fields[]{protocol::MixMetadataField::PrefixAddress,
        protocol::MixMetadataField::Special,protocol::MixMetadataField::Scale,
        protocol::MixMetadataField::Attack,protocol::MixMetadataField::Defense,
        protocol::MixMetadataField::Hit,protocol::MixMetadataField::Magic};
    const std::uint32_t values[]{0x004e0044,7,8,1,3,4,2};
    if (!Check(copy.count==7 && copy.usesLegacyPrefixAddress && !copy.sourceLayoutGap && !copy.rewardLayoutGap,
        "seven ordered conditional copy writes")) return false;
    for (std::size_t i=0;i<copy.count;++i)
        if (!Check(copy.writes[i].itemId==0 && copy.writes[i].field==fields[i] && copy.writes[i].value==values[i],
            "metadata retains IID0 and pointervararg before insertion")) return false;
    if (!Check(reward.prefix==7 && reward.prefixResolved && reward.info==136 && reward.version==3 &&
        reward.weapon.maximumEndurance==90 && reward.weapon.currentEndurance==80 && reward.weapon.protection==9 &&
        reward.weapon.extraDodge==0,"copy excludes version/endurance/count/dodge and retains Info")) return false;
    const auto none=CopyMixRewardFields(source,reward,0x004e0044);
    if (!Check(none.count==0,"equal copied fields emit no metadata frame")) return false;
    source.prefix=0;source.prefixResolved=false;reward.prefix=0;reward.prefixResolved=true;
    return Check(CopyMixRewardFields(source,reward,0).usesLegacyPrefixAddress,
        "null vs registered prefix0 is pointeridentity, not wirebyte equality");
}
bool LiteralPackets()
{
    using namespace protocol;
    if (!Check(EncodeItemEnforceMixResult(main_to_client::itemEnforceMix::Result::Refused)==
        std::array<std::uint8_t,5>{{5,0,68,138,0}},"literal refusal bytes")) return false;
    if (!Check(EncodeEnforceInfoClear(0x11223344,0x55667788,0x7ff00)==
        std::array<std::uint8_t,17>{{17,0,21,0x44,0x33,0x22,0x11,0x88,0x77,0x66,0x55,0,0xff,7,0,0,39}},
        "literal complete option clear/reason39")) return false;
    InventoryItem item{0x11223344,0x1234,7,0x80100,1,145,false};
    item.weapon={true,13,7,1,2,3,4,1,6,7,8};
    if (!Check(EncodeEnforceInfoSet(item,0x55667788)==std::array<std::uint8_t,27>{{27,0,21,
        0x44,0x33,0x22,0x11,0x88,0x77,0x66,0x55,0,1,8,0,1,0x34,0x12,1,145,13,7,0,4,0,2,6}},
        "literal setInfo fullmask,weapon-offset packing andcount")) return false;
    const std::vector<std::uint8_t> row{29,0,92,0x44,0x33,0x22,0x11,0x34,0x12,7,0,1,8,0,
        1,0,0,0,13,7,145,1,2,3,4,1,6,7,8};
    if (!Check(EncodeEnforceItemNotice(item)==row,"literal complete92 row")) return false;
    auto prefix=EncodeMixMetadataWrite({MixMetadataField::PrefixAddress,0,0x004e0044},0x55667788);
    const std::array<std::uint8_t,14> prefixBytes{{13,0,19,0,0,0,0,0x88,0x77,0x66,0x55,0x44,0,0}};
    if (!Check(prefix.size==13 && prefix.bytes==prefixBytes,"prefix POINTERlowbyte not index, IID0")) return false;
    auto special=EncodeMixMetadataWrite({MixMetadataField::Special,0,7},0x55667788);
    if (!Check(special.size==13 && special.bytes==std::array<std::uint8_t,14>{{13,0,28,0,0,0,0,
        0x88,0x77,0x66,0x55,2,7,0}},"literal upgradefield2")) return false;
    auto attack=EncodeMixMetadataWrite({MixMetadataField::Attack,0,1},0x55667788);
    return Check(attack.size==14 && attack.bytes==std::array<std::uint8_t,14>{{14,0,17,0,0,0,0,
        0x88,0x77,0x66,0x55,27,1,0}},"literal Attack27/priorMask0");
}
bool RequestWidths()
{
    using namespace protocol;
    std::array<std::uint8_t,21> bytes{{1,0x44,0x33,0x22,0x11,0xff,0xff,0xff,0xff,
        2,0,0,0,3,0,0,0,4,0,0,0}};
    for (auto& value:bytes) value=CClientHandshake::EncodeByte(7,value);
    ItemEnforceMixRequest request;
    if (!Check(DecodeItemEnforceMixRequest(7,bytes.data(),21,request)==ItemEnforceMixDecode::Complete &&
        request.mode==Mode::Mix && request.items==std::array<std::uint32_t,5>{{0x11223344,0xffffffff,2,3,4}},
        "mode1 five fullDWORD IIDs")) return false;
    bytes[0]=CClientHandshake::EncodeByte(7,0);
    if (!Check(DecodeItemEnforceMixRequest(7,bytes.data(),17,request)==ItemEnforceMixDecode::Complete &&
        request.mode==Mode::Enforce && request.items[4]==0,"mode0 fourDWORDs zero optional slot")) return false;
    const auto old=request.items;
    if (!Check(DecodeItemEnforceMixRequest(7,bytes.data(),16,request)==ItemEnforceMixDecode::Malformed && request.items==old,
        "rebuilt short decode leaves result atomic; no Original short-frame parity claim")) return false;
    bytes[0]=CClientHandshake::EncodeByte(7,255);
    return Check(DecodeItemEnforceMixRequest(7,bytes.data(),1,request)==ItemEnforceMixDecode::IgnoredMode,
        "unknown mode does notinventfiveDWORD payload");
}
bool InvalidationProjection()
{
    protocol::InventoryItem live{100,61040,0,0,1,0,false};
    live.weapon={true,100,100};
    auto destroyed=live;destroyed.id=101;destroyed.weapon.currentEndurance=0;destroyed.invalidated=true;
    std::array<std::uint8_t,56> frame{};
    const std::vector<protocol::InventoryItem> items{live,destroyed};
    const auto size=protocol::EncodeCharacterInventory(items,frame.data(),frame.size());
    if (!Check(size==30 && frame[0]==30 && frame[2]==4 && frame[3]==2,
        "457FC2 omits invalidated body but458002 retains complete mapcount; malformed-count domain remains explicit")) return false;
    if (!Check(protocol::EncodeEnforceItemNotice(destroyed).size()==29,
        "bare item92 virtual writer does not share entry's invalidated gate")) return false;
    auto reward=live;reward.id=0;
    CopyMixRewardFields(destroyed,reward,0);
    return Check(!reward.invalidated,"Mix copiesInfo and selected fields, not constructor invalidation state");
}
} // namespace

bool RunItemEnforceMixTests()
{
    return RecipesAndBothQuantityTables() && IgnoreUnsupportedOperands() && GatesAndSelection() && InfoTransitionsAndDraws() &&
        RewardTableAndCopy() && LiteralPackets() && RequestWidths() && InvalidationProjection();
}
