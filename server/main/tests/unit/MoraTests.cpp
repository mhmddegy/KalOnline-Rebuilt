#include "mainsvrt/world/Mora.h"
#include "mainsvrt/protocol/Mora.h"
#include "mainsvrt/protocol/PlayerEvents.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/net/ClientHandshake.h"

#include <array>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

namespace {
using namespace mainsvrt;
bool CheckMora(bool value,const char* text)
{if(!value)std::fprintf(stderr,"Mora: %s\n",text);return value;}
PlayerEvent Event(unsigned streak,std::uint32_t tick=0)
{return PlayerEvent{(static_cast<std::uint32_t>(streak)<<16)|0xabu,0,tick};}

bool CheckEventExchange()
{
    using Reward = EventExchangeReward;
    using Mode = protocol::client_to_main::player_events::Mode;
    const Reward ordinary[] = {Reward::Item,Reward::Currency,Reward::DeathProtection};
    const Reward protectedRewards[] = {Reward::Item,Reward::Currency};
    const std::uint16_t item[] = {654,655,656};
    for (std::uint32_t draw = 0; draw < 12; ++draw) {
        if (!CheckMora(ChooseEventExchangeReward(false,draw) == ordinary[draw % 3] &&
            ChooseEventExchangeReward(true,draw) == protectedRewards[draw % 2] &&
            ChooseEventExchangeItem(draw) == item[draw % 3], "mode7 draw bands and item table")) return false;
    }
    const std::uint8_t good[] = {CClientHandshake::EncodeByte(19,7), CClientHandshake::EncodeByte(19,23)};
    return CheckMora(ChooseEventExchangeReward(false,0xffffffffu) == Reward::Item &&
        ChooseEventExchangeReward(true,0xffffffffu) == Reward::Currency &&
        protocol::DecodeClientEventMode(19,good,sizeof good) == Mode::ItemExchange &&
        protocol::DecodeClientEventMode(19,nullptr,0) == Mode::None &&
        protocol::EncodeEventExchangeMissingToken() == std::array<std::uint8_t,10>{{10,0,68,104,0x8d,2,1,0,0,0}} &&
        protocol::EncodeEventExchangeInventoryFull() == std::array<std::uint8_t,4>{{4,0,67,17}},
        "event exchange shared unsigned RNG, single mode byte and exact refusal packets");
}

bool CheckDiceEvent()
{
    const std::int32_t payouts[4][13] = {
        {0,0,500,500,500,500,500,0,0,0,0,0,0},
        {0,0,0,0,0,0,0,500,500,500,500,500,500},
        {0,0,0,0,0,0,0,3000,0,0,0,0,0},
        {0,0,10000,0,0,0,0,0,0,0,0,0,10000}
    };
    for (std::uint8_t choice = 0; choice < 4; ++choice) {
        for (std::uint8_t stake = 1; stake <= 10; ++stake) {
            for (std::uint32_t first = 0; first < 6; ++first) {
                for (std::uint32_t second = 0; second < 6; ++second) {
                    const auto round = ResolveDiceEvent(choice,stake,first,second);
                    if (!CheckMora(round.first == first + 1 && round.second == second + 1 &&
                        round.payout == payouts[choice][2 + first + second] * stake,
                        "dice event complete two-draw and wager payout matrix")) return false;
                }
            }
        }
    }
    using Mode = protocol::client_to_main::player_events::Mode;
    using Result = protocol::main_to_client::dice_event::Result;
    protocol::DiceEventRequest request;
    constexpr std::uint8_t row = 13;
    const std::uint8_t valid[] = {CClientHandshake::EncodeByte(row,1),CClientHandshake::EncodeByte(row,3),
        CClientHandshake::EncodeByte(row,10),CClientHandshake::EncodeByte(row,255)};
    const std::uint8_t zero[] = {CClientHandshake::EncodeByte(row,2),CClientHandshake::EncodeByte(row,0)};
    return CheckMora(protocol::DecodeClientEventMode(row,valid,sizeof valid) == Mode::Dice &&
        protocol::DecodeDiceEventRequest(row,valid+1,sizeof valid-1,request) && request.choice == 3 && request.stake == 10 &&
        !protocol::DecodeDiceEventRequest(row,valid+1,1,request) && !protocol::DecodeDiceEventRequest(row,zero,sizeof zero,request) &&
        !ResolveDiceEvent(4,10,0,0).payout && !ResolveDiceEvent(3,11,0,0).payout &&
        protocol::EncodeDiceEventRefusal(Result::BelowLevel) == std::array<std::uint8_t,5>{{5,0,68,43,24}} &&
        protocol::EncodeDiceEventRefusal(Result::MissingStake) == std::array<std::uint8_t,5>{{5,0,68,43,25}} &&
        protocol::EncodeDiceEventRound(ResolveDiceEvent(2,3,4,1)) == std::array<std::uint8_t,8>{{8,0,68,43,26,1,5,2}} &&
        protocol::EncodeDiceEventRound(ResolveDiceEvent(3,3,4,1)) == std::array<std::uint8_t,8>{{8,0,68,43,26,0,5,2}},
        "dice event bounded input, result fields and private refusal packets");
}

bool CheckAppearanceEvent()
{
    using Mode = protocol::client_to_main::player_events::Mode;
    using Type = protocol::StateMarkerType;
    constexpr std::uint8_t row = 17;
    const std::uint8_t request[] = {CClientHandshake::EncodeByte(row,4),CClientHandshake::EncodeByte(row,255),
        CClientHandshake::EncodeByte(row,0),CClientHandshake::EncodeByte(row,7)};
    protocol::PlayerAppearance appearance;
    const auto mask = protocol::EpochStateMask(Type::AppearanceCooldown);
    const std::uint8_t persisted[] = {1,102,0x88,0x77,0x66,0x55};
    const auto* cursor = persisted;
    protocol::StateMarkers markers;
    return CheckMora(protocol::DecodeClientEventMode(row,request,sizeof request) == Mode::Appearance &&
        !protocol::DecodeAppearanceEvent(row,request+1,1,appearance) &&
        protocol::DecodeAppearanceEvent(row,request+1,sizeof request-1,appearance) &&
        appearance.face == 255 && appearance.hair == 0 &&
        protocol::EncodeAppearanceNotice(0x11223344,appearance) == std::array<std::uint8_t,9>{{9,0,23,0x44,0x33,0x22,0x11,255,0}} &&
        protocol::EncodeAppearanceSave(0x55667788,appearance) == std::array<std::uint8_t,9>{{9,0,75,0x88,0x77,0x66,0x55,255,0}} &&
        protocol::EncodeAppearanceCooldownNotice() == std::array<std::uint8_t,4>{{4,0,67,102}} &&
        mask == 0x10000000 && protocol::IsEpochStateMarker(Type::AppearanceCooldown) &&
        protocol::DecodeStateMarkers(cursor,persisted+sizeof persisted,markers) && cursor == persisted+sizeof persisted &&
        markers.Size() == 1 && markers.At(0).EpochExpiry() == 0x55667788,
        "appearance face/hair bytes, directional IDs, refusal and exact epoch effect");
}

bool CheckSponsorEvent()
{
    using Mode = protocol::client_to_main::player_events::Mode;
    using Peer = protocol::SponsorReplySource;
    const std::uint8_t encoded = CClientHandshake::EncodeByte(5,3);
    const auto lookup = protocol::EncodeSponsorLookup(0x11223344,"Sponsor");
    const auto registration = protocol::EncodeSponsorRegistration(0x11223344,0x55667788,0x99aabbcc);
    const std::uint8_t auth[] = {10,0,7,0x44,0x33,0x22,0x11,3,1,4};
    const std::uint8_t data[] = {14,0,8,0x44,0x33,0x22,0x11,3,0,9,0xcc,0xbb,0xaa,0x99};
    protocol::SponsorEventReply reply;
    return CheckMora(protocol::DecodeClientEventMode(5,&encoded,1) == Mode::Sponsor &&
        lookup == std::vector<std::uint8_t>{16,0,38,0x44,0x33,0x22,0x11,3,'S','p','o','n','s','o','r',0} &&
        protocol::EncodeSponsorLookup(1,"bad name").empty() &&
        registration == std::array<std::uint8_t,16>{{16,0,11,3,0x44,0x33,0x22,0x11,0x88,0x77,0x66,0x55,0xcc,0xbb,0xaa,0x99}} &&
        protocol::DecodeSponsorEventReply(data,sizeof data,Peer::Data,reply) && reply.actorId == 0x11223344 &&
        reply.source == Peer::Data && reply.result == 9 && reply.sponsorAccountId == 0x99aabbcc &&
        protocol::DecodeSponsorEventReply(auth,sizeof auth,Peer::Auth,reply) && reply.actorId == 0x11223344 &&
        reply.source == Peer::Auth && reply.result == 4 && reply.sponsorAccountId == 0 &&
        !protocol::DecodeSponsorEventReply(auth,sizeof auth,Peer::Data,reply) &&
        !protocol::DecodeSponsorEventReply(data,sizeof data-1,Peer::Data,reply) &&
        protocol::EncodeSponsorEventNotice(8) == std::array<std::uint8_t,6>{{6,0,68,43,8,0}},
        "sponsor lookup, Auth registration, directional reply framing and untouched correlation IDs");
}
}

bool RunMoraTests()
{
    using namespace mainsvrt;
    if (!CheckEventExchange() || !CheckDiceEvent() || !CheckAppearanceEvent() || !CheckSponsorEvent()) return false;
    PlayerEventList events;
    std::uint32_t now=10000000;
    unsigned ticks=0,draws=0;
    const MoraClock clock=[&]{++ticks;return now;};
    const MoraRandom next=[&]{++draws;return 0u;};
    if(!CheckMora(QueryMora(events,false,5,clock)==MoraQuery::Quiet && events.Empty() && !ticks,
        "disabled Event bit never creates/samples") ||
       !CheckMora(QueryMora(events,true,4,clock)==MoraQuery::BelowLevel && events.Empty() && !ticks &&
        QueryMora(events,true,(std::numeric_limits<std::int32_t>::min)(),clock)==MoraQuery::BelowLevel && !ticks,
        "query signed level gate precedes eligibility/allocation") ||
       !CheckMora(QueryMora(events,true,5,clock)==MoraQuery::Eligible && events.Size()==1 && ticks==1 &&
        events.Find(0)->packedState==0 && events.Find(0)->tick==now-3600000u,
        "first query creates already-eligible node with backdated raw tick") ||
       !CheckMora(QueryMora(events,true,5,clock)==MoraQuery::Eligible && events.Size()==1 && ticks==2,
        "repeat query reuses first node"))return false;
    events.Find(0)->tick=now-3599999u;
    if(!CheckMora(QueryMora(events,true,5,clock)==MoraQuery::Cooldown,
        "unsigned hour boundary minus1") ||
       !CheckMora(PlayMora(events,true,255,clock,next).status==MoraPlayStatus::Quiet && !draws,
        "ineligible play consumes no draw"))return false;
    for(const auto delta:{3600000u,3600001u,0xffffffffu}) {
        now=0x100u;
        events.Find(0)->tick=now-delta;
        if(!CheckMora(QueryMora(events,true,(std::numeric_limits<std::int32_t>::max)(),clock)==MoraQuery::Eligible,
            "full unsigned tick subtraction including uptime wrap/future rawtick"))return false;
    }
    PlayerEventList missing;
    if(!CheckMora(PlayMora(missing,false,0,clock,next).status==MoraPlayStatus::Quiet && missing.Empty(),
        "disabled play has no state") ||
       !CheckMora(PlayMora(missing,true,0,clock,{}).status==MoraPlayStatus::InvalidCallbacks && missing.Empty(),
        "missing shared RNG does not create private stream or node"))return false;
    const auto lowLevelPlay=PlayMora(missing,true,255,clock,next);
    if(!CheckMora(lowLevelPlay.status==MoraPlayStatus::Played && lowLevelPlay.outcome==MoraOutcome::Invalid &&
        lowLevelPlay.replyStreak==0 && missing.Size()==1,
        "play has no level or prior-query prerequisite"))return false;

    // Literal3x3 matrix independently transcribed from45476D..454844.
    const MoraOutcome expected[3][3]{{MoraOutcome::Tie,MoraOutcome::Loss,MoraOutcome::Win},
        {MoraOutcome::Win,MoraOutcome::Tie,MoraOutcome::Loss},
        {MoraOutcome::Loss,MoraOutcome::Win,MoraOutcome::Tie}};
    now=10000000;
    for(unsigned hand=0;hand<3;++hand)for(unsigned drawn=0;drawn<3;++drawn) {
        PlayerEventList trial;trial.Prepend(Event(2));ticks=draws=0;
        const auto round=PlayMora(trial,true,static_cast<std::uint8_t>(hand),clock,[&]{++draws;return drawn;});
        const auto* state=trial.Find(0);
        const auto outcome=expected[hand][drawn];
        if(!CheckMora(round.status==MoraPlayStatus::Played && static_cast<unsigned>(round.hand)==hand && static_cast<unsigned>(round.drawn)==drawn &&
            round.outcome==outcome && draws==1,"all hand/draw outcomes, one shared draw"))return false;
        if(outcome==MoraOutcome::Tie) {
            if(!CheckMora(!round.replyStreak && !round.finished && state->packedState==0x200abu &&
                !state->tick && ticks==1,"tie returns0, preserves stored streak/result/tick, no finish-clock"))return false;
        } else if(outcome==MoraOutcome::Win) {
            if(!CheckMora(round.replyStreak==3 && !round.finished && !round.reward.money &&
                state->packedState==0x30001u && !state->tick && ticks==1,
                "nonterminal win increments WORD and keeps eligible tick"))return false;
        } else if(!CheckMora(round.replyStreak==2 && round.finished && round.reward.money==500 &&
            !round.reward.itemIndex && !state->packedState && state->tick==now && ticks==2,
            "loss pays captured band, finishes before callback, samples tick a second time"))return false;
    }
    for(unsigned hand=3;hand<256;++hand) {
        PlayerEventList trial;trial.Prepend(Event(4));draws=ticks=0;
        const auto round=PlayMora(trial,true,static_cast<std::uint8_t>(hand),clock,[&]{++draws;return 0xffffffffu;});
        if(!CheckMora(round.drawn==0 && round.outcome==MoraOutcome::Invalid && round.replyStreak==4 &&
            !round.finished && !round.reward.money && trial.Find(0)->packedState==0x40002u &&
            !trial.Find(0)->tick && draws==1 && ticks==1,"all253 invalid hands preserve streak after one unsigned raw draw"))return false;
    }
    {
        PlayerEventList trial;
        const auto round=PlayMora(trial,true,0,clock,[]{return 0x80000000u;});
        if(!CheckMora(round.drawn==2 && round.outcome==MoraOutcome::Win && round.replyStreak==1,
            "high-bit DWORD is unshifted unsigned modulus, not signed RNG"))return false;
    }
    const std::int32_t lossMoney[]{0,200,500,1000,2000,0,0};
    for(unsigned streak=0;streak<7;++streak) {
        PlayerEventList trial;trial.Prepend(Event(streak));
        const auto round=PlayMora(trial,true,0,clock,[]{return 1u;});
        if(!CheckMora(round.finished && static_cast<unsigned>(round.replyStreak)==streak && round.reward.money==lossMoney[streak] &&
            round.reward.itemIndex==(streak==4?273:0) && round.reward.itemQuantity==(streak==4?1:0) &&
            !trial.Find(0)->packedState && trial.Find(0)->tick==now,
            "all loss reward bands including zero and out-of-table streaks"))return false;
    }
    {
        PlayerEventList trial;
        for(unsigned win=1;win<=5;++win) {
            const auto round=PlayMora(trial,true,1,clock,[]{return 0u;});
            if(!CheckMora(static_cast<unsigned>(round.replyStreak)==win && round.finished==(win==5) &&
                round.reward.money==(win==5?5000:0) && round.reward.itemIndex==(win==5?274:0),
                "five legal consecutive wins, exact fifth reward"))return false;
        }
        if(!CheckMora(PlayMora(trial,true,1,clock,next).status==MoraPlayStatus::Quiet &&
            QueryMora(trial,true,5,clock)==MoraQuery::Cooldown,"completion blocks immediate next play/query"))return false;
    }
    for(const auto streak:{255u,65535u}) {
        PlayerEventList trial;trial.Prepend(Event(streak));
        const auto round=PlayMora(trial,true,1,clock,[]{return 0u;});
        if(!CheckMora(round.replyStreak==static_cast<std::uint16_t>(streak+1) &&
            round.finished==(streak==255) && (streak!=65535 || trial.Find(0)->packedState==1),
            "live highWORD wrap and wider reply before wireBYTE projection"))return false;
    }
    {
        PlayerEventList trial;
        trial.Prepend(PlayerEvent{0x1234,0,now});
        trial.Prepend(PlayerEvent{0x7777,1,now});
        trial.Prepend(PlayerEvent{0x40001,0,now-3600000u});
        const auto round=PlayMora(trial,true,255,clock,next);
        if(!CheckMora(trial.Size()==3 && round.replyStreak==4 && trial.Find(0)->packedState==0x40002u &&
            trial.Find(1)->packedState==0x7777,"first matching0, unknown and duplicate records preserved"))return false;
    }

    std::vector<std::string> order;
    std::vector<GeneratedItemRequest> requests;
    int moneyResult=0,itemResult=0;
    MoraCreation moneyCreation=MoraCreation::Created;
    MoraRewardHooks hooks;
    hooks.create=[&](const GeneratedItemRequest& request,protocol::InventoryItem& item) {
        requests.push_back(request);order.push_back(request.index==31?"create-money":"create-item");
        item.index=static_cast<std::uint16_t>(request.index);
        return request.index==31?moneyCreation:MoraCreation::Created;
    };
    hooks.insert=[&](protocol::InventoryItem&,MoraRewardKind kind) {
        order.push_back(kind==MoraRewardKind::Money?"insert-money":"insert-item");
        return kind==MoraRewardKind::Money?moneyResult:itemResult;
    };
    hooks.invalidate=[&](protocol::InventoryItem& item) {order.push_back(item.index==31?"free-money":"free-item");};
    hooks.moneyInsertionFailure=[&](std::int32_t amount) {order.push_back(amount==2000?"money-error":"wrong-error");};
    auto awards=AwardMora(MoraReward{2000,273,1},hooks);
    if(!CheckMora(awards.money==MoraAwardStatus::InsertionFailed && awards.item==MoraAwardStatus::InsertionFailed &&
        order==std::vector<std::string>{"create-money","insert-money","money-error","free-money","create-item","insert-item","free-item"} &&
        requests.size()==2 && requests[0].index==31 && requests[0].prefix==0 && requests[0].quantity==2000 && requests[0].version==-1 &&
        requests[1].index==273 && requests[1].quantity==1 && requests[1].version==-1,
        "money failure logs/frees first, item still attempted once with no extra diagnostic/refund"))return false;
    order.clear();requests.clear();moneyResult=itemResult=2;
    awards=AwardMora(MoraReward{2000,273,1},hooks);
    if(!CheckMora(awards.money==MoraAwardStatus::Inserted && awards.item==MoraAwardStatus::InsertionFailed &&
        order==std::vector<std::string>{"create-money","insert-money","create-item","insert-item","free-item"},
        "money nonzero acceptance differs from item exactly1"))return false;
    for(const auto creation:{MoraCreation::Null,MoraCreation::Unsupported}) {
        order.clear();requests.clear();moneyCreation=creation;itemResult=1;
        awards=AwardMora(MoraReward{5000,274,1},hooks);
        if(!CheckMora(awards.money==(creation==MoraCreation::Null?MoraAwardStatus::CreationNull:MoraAwardStatus::UnsupportedCreation) &&
            awards.item==MoraAwardStatus::Inserted && requests.size()==2 &&
            order==std::vector<std::string>{"create-money","create-item","insert-item"},
            "null/unsupported money never retries, item still processed"))return false;
    }
    if(!CheckMora(AwardMora({},{}).money==MoraAwardStatus::NotRequested &&
        AwardMora(MoraReward{200,0,0},{}).money==MoraAwardStatus::InvalidCallbacks,
        "no reward has no side effects; internal missing callbacks explicit"))return false;
    {
        PlayerEventList trial;trial.Prepend(Event(4));unsigned sample=0;
        const auto round=PlayMora(trial,true,1,[&]{return sample++?10000003u:10000000u;},[]{return 0u;});
        bool committed=true;moneyCreation=MoraCreation::Created;moneyResult=itemResult=1;
        const auto originalCreate=hooks.create;
        hooks.create=[&](const GeneratedItemRequest& request,protocol::InventoryItem& item) {
            committed=committed && !trial.Find(0)->packedState && trial.Find(0)->tick==10000003u;
            return originalCreate(request,item);
        };
        AwardMora(round.reward,hooks);
        if(!CheckMora(committed && sample==2,"finish clock/state committed before either reward callback"))return false;
        hooks.create=originalCreate;
    }

    using Query=protocol::main_to_client::mora::QueryResult;
    if(!CheckMora(protocol::EncodeMoraQuery(Query::Eligible)==std::array<std::uint8_t,4>{{4,0,14,5}} &&
        protocol::EncodeMoraQuery(Query::Cooldown)==std::array<std::uint8_t,4>{{4,0,14,6}} &&
        protocol::EncodeMoraQuery(Query::BelowLevel)==std::array<std::uint8_t,4>{{4,0,14,8}} &&
        protocol::main_to_db::mora::moneyReason==24 && protocol::main_to_db::mora::itemReason==2,
        "literal query frames and separate reward reasons"))return false;
    MoraRound wire;wire.hand=255;wire.drawn=2;wire.replyStreak=256;
    if(!CheckMora(protocol::EncodeMoraRound(wire)==std::array<std::uint8_t,7>{{7,0,14,7,255,2,0}},
        "literal7-byte result with BYTE projection of liveWORD"))return false;
    for(const auto row:{std::uint8_t{0},std::uint8_t{7},std::uint8_t{255}})for(unsigned mode=0;mode<256;++mode) {
        const std::uint8_t body[]{CClientHandshake::EncodeByte(row,static_cast<std::uint8_t>(mode)),
            CClientHandshake::EncodeByte(row,255),88};
        protocol::MoraRequest request;
        if(!CheckMora(protocol::DecodeMoraRequest(row,body,sizeof body,request) && request.mode==mode &&
            request.hand==(mode==4?255:0),"unsigned modes/hands and ignored trailing bytes for transformed rows"))return false;
    }
    protocol::MoraRequest unchanged;unchanged.mode=99;
    const auto play=CClientHandshake::EncodeByte(0,4);
    if(!CheckMora(!protocol::DecodeMoraRequest(0,nullptr,1,unchanged) && unchanged.mode==99 &&
        !protocol::DecodeMoraRequest(0,&play,1,unchanged) && unchanged.mode==99,
        "bounded missing request byte leaves output unchanged"))return false;

    const std::uint8_t load[]{3,1,1,0,0,0,0,2,0,0,0,0,3,0,0,0,0xee};
    for(std::size_t size=0;size<16;++size) {
        const auto* cursor=load;PlayerEventList target;target.Prepend(Event(7));
        if(!CheckMora(!protocol::DecodePlayerEvents(cursor,load+size,target) && cursor==load &&
            target.Size()==1 && target.Find(0)->packedState==0x700abu,
            "truncated event section commits neither cursor nor output"))return false;
    }
    const auto* cursor=load;PlayerEventList loaded;
    if(!CheckMora(protocol::DecodePlayerEvents(cursor,load+sizeof load,loaded) && cursor==load+16 && *cursor==0xee &&
        loaded.Size()==3 && loaded.Find(0)->tick==3 && !loaded.Find(0)->packedState && loaded.Find(1)->tick==1,
        "load countBYTE, five-byte rows, prepend duplicate order, no persisted streak; next section untouched"))return false;
    const std::vector<std::uint8_t> saved{23,0,37,4,3,2,1,3,0,3,0,0,0,0,2,0,0,0,1,1,0,0,0};
    if(!CheckMora(protocol::EncodePlayerEventSave(0x01020304,loaded)==saved,
        "literal Data37 reverse-loaded order, rawtick DWORD, no packed state"))return false;
    PlayerEventList rich;
    rich.Prepend(PlayerEvent{0xffffffffu,0x1ffu,0xaabbccddu});rich.Prepend(PlayerEvent{0x40001,0,0x12345678u});
    if(!CheckMora(protocol::EncodePlayerEventSave(0x01020304,rich)==
        std::vector<std::uint8_t>{18,0,37,4,3,2,1,2,0,0x78,0x56,0x34,0x12,255,0xdd,0xcc,0xbb,0xaa},
        "type projects toBYTE; raw high-bit tick and nonpersisted packed values"))return false;
    if(!CheckMora(protocol::EncodePlayerEventSave(1,{}).empty(),"empty events do not emit Data37"))return false;
    {
        std::vector<std::uint8_t> full(1+255*5);full[0]=255;
        for(unsigned i=0;i<255;++i)full[1+i*5]=1;
        const auto* at=full.data();PlayerEventList all;
        if(!CheckMora(protocol::DecodePlayerEvents(at,full.data()+full.size(),all) && all.Size()==255,
            "all255 input rows retained"))return false;
        QueryMora(all,true,5,clock);
        const auto encoded=protocol::EncodePlayerEventSave(1,all);
        if(!CheckMora(all.Size()==256 && encoded.size()==1288 && encoded[0]==8 && encoded[1]==5 && !encoded[7],
            "new Mora node after255 other events: BYTE count wraps but full tail remains, no invented cap"))return false;
    }
    return true;
}
