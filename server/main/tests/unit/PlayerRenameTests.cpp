#include "mainsvrt/world/PlayerRename.h"
#include "mainsvrt/world/CharacterProfile.h"
#include "mainsvrt/world/GuildRegistry.h"
#include "mainsvrt/protocol/PlayerRename.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ActiveSkillPackets.h"
#include "mainsvrt/net/ClientHandshake.h"

#include <array>
#include <cstdio>
#include <initializer_list>
#include <limits>

namespace {
using namespace mainsvrt;
using Admission = PlayerRenameAdmission;
using Result = protocol::main_to_client::playerRename::Result;
bool Check(bool value, const char* why)
{
    if (!value) std::fprintf(stderr, "FAIL player rename: %s\n", why);
    return value;
}
bool AdmissionAndOwnership()
{
    if (!Check(AdmitPlayerRename(0x800000, "Old", "Old", false, false) == Admission::Cooldown &&
        AdmitPlayerRename(0, "Old", "Old", true, true) == Admission::InvalidName &&
        AdmitPlayerRename(0, "Old", "", true, true) == Admission::InvalidName &&
        AdmitPlayerRename(0, "Old", std::string(15, 'A'), true, true) == Admission::InvalidName &&
        AdmitPlayerRename(0, "Old", std::string(14, 'A'), true, true) == Admission::Accepted &&
        AdmitPlayerRename(0, "Old", "New", true, false) == Admission::MissingScroll &&
        AdmitPlayerRename(0, "Old", "old", true, true) == Admission::Accepted, "admission priority, exact spelling and14-byte limit")) return false;
    std::vector<protocol::InventoryItem> items(5);
    items[0].id=5;items[0].index=639;items[0].quantity=1;
    items[1].id=0x80000000u;items[1].index=639;items[1].quantity=1;items[1].invalidated=true;items[1].info=0xffffffffu;
    items[2].id=0x80000001u;items[2].index=639;items[2].quantity=0xffffffffu;
    items[3].id=1;items[3].index=640;items[3].quantity=10;
    items[4].id=0;items[4].index=639;items[4].quantity=1;
    auto source=FindPlayerRenameScroll(items);
    if (!Check(source.found && source.id==0x80000000u && items[1].quantity==1,
        "signed IID ownership lookup ignores Info/deletion and does not debit")) return false;
    items.erase(items.begin()+1);
    source=FindPlayerRenameScroll(items);
    if (!Check(source.found && source.id==0, "IID0 is not confused with absent item pointer")) return false;
    const auto accepted=PlanPlayerRenameReply(2, false);
    const auto deleted=PlanPlayerRenameReply(255, true);
    const auto refused=PlanPlayerRenameReply(0, false);
    return Check(accepted.renameLiveAndIndex && accepted.consumeScroll && accepted.updateGuildMemberName && !accepted.removeCooldown && accepted.succeeded &&
        !deleted.renameLiveAndIndex && deleted.consumeScroll && deleted.updateGuildMemberName && deleted.succeeded &&
        refused.removeCooldown && !refused.consumeScroll && !refused.renameLiveAndIndex && !refused.succeeded,
        "any nonzero reply succeeds; invalidation skips only cache/name; rejection unlinks cooldown");
}
bool EpochAndOrderedLoad()
{
    if (!Check(PlayerRenameDeadline(100)==1814500 && PlayerRenameDeadline(0xffffffffu)==1814399 &&
        !PlayerRenameEffectExpired(100,100) && PlayerRenameEffectExpired(100,101) &&
        !CanInstallFreshPlayerRenameEffect(0x80000) && CanInstallFreshPlayerRenameEffect(0x8000000000000000ull),
        "absolute unsigned epoch arithmetic and exact fresh-effect gate")) return false;
    const auto equal=LoadPlayerRenameEffect(100,100,101);
    const auto past=LoadPlayerRenameEffect(100,101,101);
    if (!Check(equal.linked && !equal.deletePersistedRow && equal.remainingSeconds==0xffffffffu &&
        !past.linked && past.deletePersistedRow, "two epoch samples retain raw subtraction and strict expiry")) return false;
    const std::uint8_t bytes[]{5,97,110,0,0,0,65,61,0,0,0,97,120,0,0,0,67,62,0,0,0,65,99,0,0,0};
    auto* cursor=bytes;protocol::StateMarkers markers;
    if (!Check(protocol::DecodeStateMarkers(cursor,bytes+sizeof bytes,markers) && cursor==bytes+sizeof bytes && markers.Size()==4 &&
        markers.At(0).type==protocol::StateMarkerType::PlayerKillerDeath && markers.At(1).EpochExpiry()==120 &&
        markers.At(2).type==protocol::StateMarkerType::Knockout && markers.At(3).EpochExpiry()==110,
        "loaded97 duplicates retain wire/head order among legacy65/67")) return false;
    if (!Check(!markers.Attach(protocol::StateMarkerType::PlayerRenameCooldown,999) &&
        markers.Find(protocol::StateMarkerType::PlayerRenameCooldown)->EpochExpiry()==120,
        "fresh duplicate97 does not refresh an existing epoch")) return false;
    markers.RemoveAt(1);
    return Check(markers.Find(protocol::StateMarkerType::PlayerRenameCooldown)->EpochExpiry()==110 &&
        markers.Find(protocol::StateMarkerType::Knockout)->remainingSeconds==61,
        "unlink one epoch instance without disturbing legacy relative counters");
}
bool SavedEpochStates()
{
    const std::uint8_t bytes[]{4,30,100,0,0,0,31,101,0,0,0,32,102,0,0,0,30,103,0,0,0};
    const auto* cursor = bytes;
    protocol::StateMarkers markers;
    using Type = protocol::StateMarkerType;
    const auto expiredKnight = LoadPlayerRenameEffect(1795434998u, 1796000000u, 1796000000u);
    if (!Check(!expiredKnight.linked && expiredKnight.deletePersistedRow &&
        protocol::EpochStateMask(Type::Epoch30) == 2 && protocol::EpochStateMask(Type::Epoch31) == 4 &&
        protocol::EpochStateMask(Type::Epoch32) == 8, "expired knight type30 is deleted without activating a mask")) return false;
    if (!Check(protocol::DecodeStateMarkers(cursor, bytes + sizeof bytes, markers) &&
        cursor == bytes + sizeof bytes && markers.Size() == 4 &&
        markers.At(0).type == Type::Epoch30 && markers.At(0).EpochExpiry() == 103 &&
        markers.At(1).type == Type::Epoch32 && markers.At(2).type == Type::Epoch31 &&
        markers.At(3).EpochExpiry() == 100, "30-32 loaded duplicates and reverse list order")) return false;
    if (!Check(protocol::EpochStateMask(Type::Epoch30) == 2 &&
        protocol::EpochStateMask(Type::Epoch31) == 4 && protocol::EpochStateMask(Type::Epoch32) == 8 &&
        protocol::EpochStateMask(Type::PlayerRenameCooldown) == 0x800000 &&
        !protocol::IsEpochStateMarker(Type::Knockout), "exact epoch masks and family separation")) return false;
    return Check(protocol::EncodeEpochStateAdd(4, 0x11223344) == std::array<std::uint8_t,16>{{16,0,68,74,4,0,0,0,0,0,0,0,0x44,0x33,0x22,0x11}} &&
        protocol::EncodeEpochStateRemove(8) == std::array<std::uint8_t,12>{{12,0,68,75,8,0,0,0,0,0,0,0}} &&
        protocol::EncodeStateMarker(0x11223344,Type::Epoch30,0x55667788,protocol::main_to_db::StateMarkerMode::Delete) ==
            std::array<std::uint8_t,13>{{13,0,25,0x44,0x33,0x22,0x11,30,0x88,0x77,0x66,0x55,1}},
        "30-32 add/remove masks and absolute-epoch Data delete");
}
std::vector<std::uint8_t> Encrypted(const std::string& text, bool terminate=true)
{
    std::vector<std::uint8_t> result;
    for (auto c:text) result.push_back(CClientHandshake::EncodeByte(7,static_cast<std::uint8_t>(c)));
    if (terminate) result.push_back(CClientHandshake::EncodeByte(7,0));
    return result;
}
bool WireLiterals()
{
    std::string parsed;
    auto request=Encrypted(std::string(14,'A'));
    if (!Check(protocol::DecodePlayerRenameRequest(7,request.data(),request.size(),parsed) && parsed==std::string(14,'A'),"14 bytes plus terminator admitted")) return false;
    request=Encrypted(std::string(15,'A'));
    if (!Check(protocol::DecodePlayerRenameRequest(7,request.data(),request.size(),parsed) && parsed.empty(),"no terminator within15 becomes empty rather than truncated")) return false;
    request=Encrypted(std::string("A\0ignored",9),false);
    if (!Check(protocol::DecodePlayerRenameRequest(7,request.data(),request.size(),parsed) && parsed=="A" &&
        protocol::DecodePlayerRenameRequest(7,nullptr,0,parsed) && parsed.empty(),"embedded terminator and empty payload match bounded reader")) return false;
    if (!Check(protocol::EncodePlayerRenameRequest(0x11223344,0x55667788,"Old","New")==std::vector<std::uint8_t>{
        19,0,72,0x44,0x33,0x22,0x11,0x88,0x77,0x66,0x55,'O','l','d',0,'N','e','w',0},"72 actor/PID/two strings exact19B")) return false;
    if (!Check(protocol::EncodePlayerRenameNotice(Result::Cooldown)==std::vector<std::uint8_t>{5,0,68,100,9} &&
        protocol::EncodePlayerRenameNotice(Result::MissingScroll)==std::vector<std::uint8_t>{5,0,68,100,10} &&
        protocol::EncodePlayerRenameNotice(Result::Succeeded,"New")==std::vector<std::uint8_t>{9,0,68,100,3,'N','e','w',0},"private category/result string shapes")) return false;
    if (!Check(protocol::EncodePlayerRenameCooldownAdd(0x11223344)==std::array<std::uint8_t,16>{{16,0,68,74,0,0,0x80,0,0,0,0,0,0x44,0x33,0x22,0x11}} &&
        protocol::EncodePlayerRenameCooldownRemove()==std::array<std::uint8_t,12>{{12,0,68,75,0,0,0x80,0,0,0,0,0}} &&
        protocol::EncodePlayerRenameCooldownSave(0x11223344,0x55667788,true)==std::array<std::uint8_t,13>{{13,0,25,0x44,0x33,0x22,0x11,97,0x88,0x77,0x66,0x55,1}},"epoch add/remove/Data25 field widths")) return false;
    const std::uint8_t reply[]{12,0,26,0x44,0x33,0x22,0x11,2,'N','e','w',0};protocol::PlayerRenameReply decoded;
    if (!Check(protocol::DecodePlayerRenameReply(reply,sizeof reply,decoded) && decoded.actorId==0x11223344 && decoded.result==2 && decoded.name=="New", "reply26 trusts supplied terminated name and full result BYTE")) return false;
    return Check(!protocol::DecodePlayerRenameReply(reply,sizeof reply-1,decoded),"truncated peer frame rejected by defensive codec");
}
bool GuildMemberCache()
{
    GuildRegistry registry;GuildSnapshot snapshot;snapshot.id=77;snapshot.name="Guild";
    snapshot.members.push_back({77,"OldLeader",0,1,0,0});snapshot.members.push_back({78,"OldMember",0,6,0,0});
    if (registry.Install(snapshot).status!=GuildInstallStatus::Installed) return false;
    if (!Check(registry.RenameMember(77,78,"NewMember") && !registry.RenameMember(77,79,"Absent") &&
        !registry.RenameMember(0,78,"NoGuild"), "cached member lookup has no invented success refusal")) return false;
    GuildInfo info;if (!registry.GetInfo(77,info)) return false;
    for(const auto& member:info.members) if(member.playerId==78) return Check(member.name=="NewMember","future guild info sees new name without broadcast");
    return false;
}

bool GuildRename()
{
    using GuildResult = protocol::main_to_client::guildRename::Result;
    using Type = protocol::StateMarkerType;
    const std::uint8_t reply[] = {12,0,27,4,3,2,1,1,'N','e','w',0};
    protocol::GuildRenameReply decoded;
    const auto mask = protocol::EpochStateMask(Type::GuildRenameCooldown);
    if (!Check(protocol::EncodeGuildRenameRequest(0x01020304,77,"Old","New") ==
            std::vector<std::uint8_t>{19,0,73,4,3,2,1,77,0,0,0,'O','l','d',0,'N','e','w',0} &&
        protocol::DecodeGuildRenameReply(reply,sizeof reply,decoded) && decoded.actorId == 0x01020304 &&
        decoded.result == 1 && decoded.name == "New" && !protocol::DecodeGuildRenameReply(reply,sizeof reply-1,decoded) &&
        protocol::EncodeGuildRenameNotice(GuildResult::MissingScroll) == std::vector<std::uint8_t>{5,0,68,100,11} &&
        protocol::EncodeGuildRenameNotice(GuildResult::Changed,"New") == std::vector<std::uint8_t>{9,0,68,100,8,'N','e','w',0} &&
        protocol::EncodeGuildRenameNotice(GuildResult::InvalidName) == std::vector<std::uint8_t>{6,0,68,100,5,0} &&
        mask == 0x1000000 && protocol::EncodeEpochStateRemove(mask)[7] == 1,
        "guild rename request, reply, notices and distinct epoch mask")) return false;

    const std::uint8_t persisted[] = {2,97,60,0,0,0,98,180,0,0,0};
    const auto* cursor = persisted;
    protocol::StateMarkers markers;
    if (!Check(protocol::DecodeStateMarkers(cursor,persisted + sizeof persisted,markers) &&
        cursor == persisted + sizeof persisted && markers.Size() == 2 && markers.At(0).type == Type::GuildRenameCooldown &&
        markers.At(0).EpochExpiry() == 180 && markers.At(1).type == Type::PlayerRenameCooldown,
        "guild and player cooldown epochs coexist in the ordered load")) return false;

    protocol::InventoryItem playerScroll;
    playerScroll.index = player_rename::scrollIndex;
    playerScroll.quantity = 1;
    auto guildScroll = playerScroll;
    guildScroll.id = 77;
    guildScroll.index = guild_rename::scrollIndex;
    if (!Check(FindGuildRenameScroll({playerScroll,guildScroll}).id == 77 && !FindGuildRenameScroll({playerScroll}).found,
        "guild rename spends its distinct index640")) return false;

    GuildRegistry registry;
    GuildSnapshot snapshot;
    snapshot.id = 77;
    snapshot.name = "Old";
    snapshot.members = {{78,"OldMember",0,1,0,0},{77,"Owner",0,6,0,0},{79,"Offline",0,1,0,0}};
    if (registry.Install(snapshot).status != GuildInstallStatus::Installed) return false;
    if (registry.Associate(77,78,12,6).status != GuildAssociationStatus::Associated ||
        registry.Associate(77,77,23,6).status != GuildAssociationStatus::Associated) return false;
    GuildInfo info;
    return Check(registry.RenameGuild(77,78,"Denied").empty() && registry.GetInfo(77,info) && info.name == "Old" &&
        registry.RenameGuild(77,77,"New") == std::vector<std::uint32_t>{23,12} &&
        registry.GetInfo(77,info) && info.name == "New" && info.members.size() == 3,
        "guild cache uses persistent ID equality and ordered linked recipients, independently of rank");
}
}
bool RunPlayerRenameTests()
{
    const std::uint8_t timedRow[]{1,51,0x10,0x0e,0,0};
    const auto* timedCursor=timedRow; protocol::StateMarkers timedMarkers;
    if (!protocol::DecodeStateMarkers(timedCursor,timedRow+sizeof timedRow,timedMarkers) ||
        timedMarkers.Size()!=1 || timedMarkers.At(0).remainingSeconds!=3600 ||
        protocol::TimedCombatBuffMask(timedMarkers.At(0).type)!=0x200 ||
        protocol::PaidDeathBuffMask(timedMarkers.At(0).type)!=0) return false;
    const std::uint8_t defenseRow[]{1,52,0x10,0x0e,0,0};
    const auto* defenseCursor=defenseRow; protocol::StateMarkers defenseMarkers;
    if (!protocol::DecodeStateMarkers(defenseCursor,defenseRow+sizeof defenseRow,defenseMarkers) ||
        defenseMarkers.Size()!=1 || defenseMarkers.At(0).remainingSeconds!=3600 ||
        protocol::TimedCombatBuffMask(defenseMarkers.At(0).type)!=0x400 ||
        protocol::PaidDeathBuffMask(defenseMarkers.At(0).type)!=0) return false;
    const std::uint8_t hitRow[]{1,56,0x10,0x0e,0,0};
    const auto* hitCursor=hitRow; protocol::StateMarkers hitMarkers;
    if (!protocol::DecodeStateMarkers(hitCursor,hitRow+sizeof hitRow,hitMarkers) ||
        hitMarkers.Size()!=1 || hitMarkers.At(0).remainingSeconds!=3600 ||
        protocol::TimedCombatBuffMask(hitMarkers.At(0).type)!=0x4000 ||
        protocol::PaidDeathBuffMask(hitMarkers.At(0).type)!=0) return false;
    const std::uint8_t protectionRow[]{1,58,200,0,0,0};
    const auto* protectionCursor=protectionRow; protocol::StateMarkers protectionMarkers;
    if (!protocol::DecodeStateMarkers(protectionCursor,protectionRow+sizeof protectionRow,protectionMarkers) ||
        protectionCursor!=protectionRow+sizeof protectionRow || protectionMarkers.Size()!=1 ||
        protectionMarkers.At(0).type!=protocol::StateMarkerType::ProtectionCharges58 ||
        protectionMarkers.At(0).remainingSeconds!=200 || protocol::TimedCombatBuffMask(protectionMarkers.At(0).type)!=0) return false;
    const std::uint8_t healthRow[]{1,107,0x08,0x07,0,0};
    const auto* healthCursor=healthRow; protocol::StateMarkers healthMarkers;
    if (!protocol::DecodeStateMarkers(healthCursor,healthRow+sizeof healthRow,healthMarkers) ||
        healthMarkers.Size()!=1 || healthMarkers.At(0).remainingSeconds!=1800 || healthMarkers.At(0).magnitude!=1 ||
        protocol::TimedCombatBuffMask(healthMarkers.At(0).type)!=std::uint64_t{0x400000000} ||
        protocol::PaidDeathBuffMask(healthMarkers.At(0).type)!=0) return false;
    protocol::StateMarkers freshHealth;
    if (!freshHealth.AttachHealthBuff107(1800,5) || freshHealth.At(0).magnitude!=5 ||
        freshHealth.AttachHealthBuff107(1800,5)) return false;
    protocol::StateMarkers movement;
    movement.AttachLoadedEpoch(protocol::StateMarkerType::Epoch30, 100);
    const bool movementTest = movement.AttachMovementBuff12(1801000,45) &&
        !movement.AttachMovementBuff12(1802000,45) && movement.Size()==2 &&
        movement.At(0).type==protocol::StateMarkerType::MovementBuff12 && movement.At(0).remainingSeconds==1801000 &&
        movement.At(0).magnitude==45 && movement.At(1).type==protocol::StateMarkerType::Epoch30;
    protocol::StateMarkers weakness;
    bool created=false;
    const bool linkedWeaknessTest=weakness.AttachOrRefreshLinkedRevivalWeakness(60000,created) && created &&
        weakness.AttachOrRefreshLinkedRevivalWeakness(70000,created) && !created && weakness.Size()==1 &&
        weakness.At(0).type==protocol::StateMarkerType::LinkedRevivalWeakness &&
        weakness.At(0).remainingSeconds==70000 && weakness.At(0).magnitude==-50 &&
        protocol::EncodeSupportSkillResult(35,0x01020304,0x05060708,3)==
            std::array<std::uint8_t,14>{{14,0,63,35,4,3,2,1,8,7,6,5,0,3}};
    CharacterProfile invalidProfile;
    invalidProfile.characterClass=3;
    const bool invalidPreflight = !invalidProfile.EnsureModifierState() && !invalidProfile.modifiersActive &&
        invalidProfile.stateMarkers.Empty() && invalidProfile.magicState==0;
    return AdmissionAndOwnership() && EpochAndOrderedLoad() && SavedEpochStates() &&
        Check(movementTest,"movement effect ordering, deadline and duplicate refusal") &&
        Check(linkedWeaknessTest,"linked revival weakness refresh and skill result frame") &&
        Check(invalidPreflight,"unsupported class refuses modifier initialization without effect mutation") &&
        WireLiterals() && GuildMemberCache() && GuildRename();
}
