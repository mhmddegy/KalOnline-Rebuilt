#include "mainsvrt/world/Mora.h"

namespace mainsvrt {
namespace {
bool Eligible(PlayerEventList& events,const MoraClock& clock)
{
    if(const auto* event=events.Find(player_event::mora))
        return clock()-event->tick>=moraHourMilliseconds;
    events.Prepend(PlayerEvent{0,player_event::mora,clock()-moraHourMilliseconds});
    return true;
}
MoraOutcome Outcome(std::uint8_t hand,std::uint8_t drawn) noexcept
{
    if(hand>2)return MoraOutcome::Invalid;
    if(hand==drawn)return MoraOutcome::Tie;
    return (hand==0 && drawn==2)||(hand==1 && drawn==0)||(hand==2 && drawn==1)
        ?MoraOutcome::Win:MoraOutcome::Loss;
}
MoraAwardStatus Award(const GeneratedItemRequest& request,MoraRewardKind kind,const MoraRewardHooks& hooks)
{
    protocol::InventoryItem item;
    const auto created=hooks.create(request,item);
    if(created==MoraCreation::Null)return MoraAwardStatus::CreationNull;
    if(created==MoraCreation::Unsupported)return MoraAwardStatus::UnsupportedCreation;
    const auto inserted=hooks.insert(item,kind);
    if(kind==MoraRewardKind::Money?inserted!=0:inserted==1)return MoraAwardStatus::Inserted;
    if(kind==MoraRewardKind::Money)hooks.moneyInsertionFailure(request.quantity);
    hooks.invalidate(item);
    return MoraAwardStatus::InsertionFailed;
}
} // namespace

MoraQuery QueryMora(PlayerEventList& events,bool enabled,std::int32_t level,const MoraClock& clock)
{
    if(!enabled)return MoraQuery::Quiet;
    if(level<5)return MoraQuery::BelowLevel;
    if(!clock)return MoraQuery::Quiet; // Internal callback contract: no private clock.
    return Eligible(events,clock)?MoraQuery::Eligible:MoraQuery::Cooldown;
}
MoraRound PlayMora(PlayerEventList& events,bool enabled,std::uint8_t hand,
    const MoraClock& clock,const MoraRandom& next)
{
    MoraRound round;
    if(!enabled)return round;
    if(!clock || !next) {round.status=MoraPlayStatus::InvalidCallbacks;return round;}
    if(!Eligible(events,clock))return round;
    round.status=MoraPlayStatus::Played;
    round.hand=hand;
    round.drawn=static_cast<std::uint8_t>(next()%3u);
    round.outcome=Outcome(hand,round.drawn);
    if(round.outcome==MoraOutcome::Tie)return round;
    auto& event=*events.Find(player_event::mora);
    const auto result=round.outcome==MoraOutcome::Win?1u:(round.outcome==MoraOutcome::Invalid?2u:3u);
    event.packedState=(event.packedState&0xffff0000u)|result;
    if(round.outcome==MoraOutcome::Win) {
        event.packedState+=0x10000u;
        if((event.packedState>>16)>=5) {
            round.reward={5000,274,1};
            round.finished=true;
        }
    } else if(round.outcome==MoraOutcome::Loss) {
        switch(event.packedState>>16) {
        case 1:round.reward.money=200;break;
        case 2:round.reward.money=500;break;
        case 3:round.reward.money=1000;break;
        case 4:round.reward={2000,273,1};break;
        }
        round.finished=true;
    }
    round.replyStreak=static_cast<std::uint16_t>(event.packedState>>16);
    if(round.finished) {
        event.tick=clock();
        event.packedState=0;
    }
    return round;
}
MoraAwards AwardMora(const MoraReward& reward,const MoraRewardHooks& hooks)
{
    MoraAwards result;
    if(!reward.money && !reward.itemIndex)return result;
    if(!hooks.create || !hooks.insert || !hooks.invalidate || !hooks.moneyInsertionFailure) {
        if(reward.money)result.money=MoraAwardStatus::InvalidCallbacks;
        if(reward.itemIndex)result.item=MoraAwardStatus::InvalidCallbacks;
        return result;
    }
    if(reward.money)result.money=Award(GeneratedItemRequest{31,0,reward.money,-1},MoraRewardKind::Money,hooks);
    if(reward.itemIndex)result.item=Award(GeneratedItemRequest{reward.itemIndex,0,reward.itemQuantity,-1},MoraRewardKind::Item,hooks);
    return result;
}
} // namespace mainsvrt
