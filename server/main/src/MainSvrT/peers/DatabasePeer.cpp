#include "mainsvrt/protocol/CombatPackets.h"
#include "mainsvrt/protocol/PlayerRename.h"
#include "mainsvrt/protocol/RevivalPointPackets.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/ItemTargetOperation.h"
#include "mainsvrt/protocol/ItemProtection.h"
#include "mainsvrt/protocol/ItemPrefixChange.h"
#include "mainsvrt/protocol/CharacterPersistence.h"
#include "mainsvrt/protocol/PlayerEvents.h"
#include "mainsvrt/protocol/CharacterPropertyPackets.h"
#include "mainsvrt/protocol/CharacterSkills.h"
#include "mainsvrt/protocol/SkillReset.h"
#include "mainsvrt/protocol/SpecialtyChange.h"
#include "mainsvrt/protocol/Friends.h"
#include "mainsvrt/protocol/MentoringPackets.h"
#include "mainsvrt/protocol/GuildPackets.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/Mailbox.h"
#include "mainsvrt/protocol/MailboxProceeds.h"
#include "mainsvrt/protocol/MailboxSend.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/protocol/SavedDestinations.h"
#include "mainsvrt/protocol/PopulationStatistics.h"
#include "mainsvrt/protocol/Shortcuts.h"
#include "mainsvrt/protocol/StorageTransfers.h"
#include "mainsvrt/system/Log.h"

#include <algorithm>
#include <cstdint>
#include <new>
#include <utility>

namespace mainsvrt {
namespace {

using protocol::ReadU32;
using protocol::WriteU32;

constexpr unsigned databaseVersion = 6;
constexpr std::size_t versionPacketSize = 21;
constexpr std::size_t rosterHeaderSize = 10;
constexpr std::size_t characterLoadHeaderSize = 8;
constexpr std::size_t savedDestinationsHeaderSize = 8;
constexpr std::uint8_t pkBulletinRequest[] = {3, 0, protocol::main_to_db::bulletin};
constexpr std::size_t unownedCastlePacketSize = 18;
constexpr std::size_t warNameLimit = 16;

bool ReadWarName(const std::uint8_t*& cursor, const std::uint8_t* end, std::string& value)
{
    const auto* terminator = std::find(cursor, end, std::uint8_t{0});
    const auto size = static_cast<std::size_t>(terminator - cursor);
    if (terminator == end || size > warNameLimit) {
        return false;
    }
    value.assign(reinterpret_cast<const char*>(cursor), size);
    cursor = terminator + 1;
    return true;
}

} // namespace

CDatabasePeer::~CDatabasePeer()
{
    Close();
}

bool CDatabasePeer::RegisterVersion(const std::vector<std::uint8_t>& frame)
{
    if (frame.size() < versionPacketSize) {
        return false;
    }
    const unsigned version = frame[3];
    const auto itemId = ReadU32(frame.data() + 8);
    const auto system = ReadU32(frame.data() + 12);
    const auto event = ReadU32(frame.data() + 16);
    const int country = frame[20];
    if (version != databaseVersion) {
        log_->Add(CLog::Error, "DB version is different (DBSvr:%d, MainSvr:%d)",
                  static_cast<int>(version), static_cast<int>(databaseVersion));
    } else if (country != config_->country) {
        log_->Add(CLog::Error, "Country Code is different (DBSvr:%d, MainSvr:%d)", country, config_->country);
    } else if (!itemId) {
        log_->Add(CLog::Error, "can't get Item ID");
    } else if (system != config_->systemFlags || event != config_->eventFlags) {
        log_->Add(CLog::Error, "System or Event is diffrent with DBSvr. Sys(M:%d, D:%d), Ev(M:%d, D:%d)",
                  static_cast<int>(config_->systemFlags), static_cast<int>(system),
                  static_cast<int>(config_->eventFlags), static_cast<int>(event));
    } else {
        lastItemId_.store(itemId, std::memory_order_relaxed);
        log_->Add(CLog::Normal, "DB server version (Version:%d, IID:0x%x)", static_cast<int>(version), itemId);
        if (config_->systemFlags & protocol::system_flag::bulletin) {
            socket_.Write(pkBulletinRequest, sizeof pkBulletinRequest);
        }
        return true;
    }
    return false;
}

bool CDatabasePeer::Start(const CIOCompletionPort& port, const CMainConfig& config, CLog& log, HANDLE stop)
{
    config_ = &config;
    log_ = &log;
    const auto connection = socket_.Connect(config.dbServer.c_str(), config.dbPort, stop);
    if (connection == CStartupPeer::Result::ConnectFailed) {
        log.Add(CLog::Error, "Can't connect to DB Server");
    }
    if (connection != CStartupPeer::Result::Connected || !socket_.UseCompletionPort(port)) {
        return false;
    }

    std::vector<std::uint8_t> frame;
    while (socket_.ReadFrame(frame, stop)) {
        if (!OnPeerFrame(frame)) {
            break;
        }
        if (frame[2] == protocol::db_to_main::version) {
            return true;
        }
    }
    socket_.Close(true);
    return false;
}

bool CDatabasePeer::InitializeCastleState(HANDLE stop, std::function<bool(const GuildSnapshot&)> installGuild)
{
    castleGuildInstaller_ = std::move(installGuild);
    const bool result = InitializeState(protocol::main_to_db::castleState, protocol::db_to_main::castleState, stop);
    castleGuildInstaller_ = {};
    return result;
}

void CDatabasePeer::SaveRevivalPoint(std::uint32_t characterId, std::uint8_t index)
{
    const auto packet = protocol::EncodeRevivalPointSave(characterId, index);
    socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

void CDatabasePeer::SaveAppearance(std::uint32_t characterId, protocol::PlayerAppearance appearance)
{
    const auto packet = protocol::EncodeAppearanceSave(characterId, appearance);
    socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

void CDatabasePeer::LookupEventSponsor(std::uint32_t actorId, const std::string& name)
{
    const auto frame = protocol::EncodeSponsorLookup(actorId, name);
    if (!frame.empty()) socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

bool CDatabasePeer::InitializeWarState(HANDLE stop)
{
    return InitializeState(protocol::main_to_db::warState, protocol::db_to_main::warState, stop);
}

bool CDatabasePeer::InitializeState(std::uint8_t requestType, std::uint8_t replyType, HANDLE stop)
{
    const std::uint8_t request[] = {3, 0, requestType};
    if (!socket_.Write(request, sizeof request)) {
        return false;
    }
    std::vector<std::uint8_t> frame;
    while (socket_.ReadFrame(frame, stop)) {
        if (frame[2] != replyType) {
            if (!OnPeerFrame(frame)) {
                socket_.RejectFrame();
                return false;
            }
            continue;
        }
        if (frame.size() < 4) {
            return false;
        }
        if (frame[3] == 0) {
            return true;
        }
        const bool loaded = replyType == protocol::db_to_main::castleState ? LoadCastleRow(frame) : LoadWarBatch(frame);
        if (!loaded) {
            return false;
        }
    }
    return false;
}

bool CDatabasePeer::TryGetCastleRate(std::int32_t castleId, std::uint8_t& rate) const
{
    const auto found = castles_.find(castleId);
    if (found == castles_.end()) {
        return false;
    }
    rate = found->second.taxRate;
    return true;
}

bool CDatabasePeer::IsCastleGuild(std::uint32_t guildId) const
{
    return guildId && std::any_of(castles_.begin(),castles_.end(),
        [guildId](const auto& castle) { return castle.second.guildId == guildId; });
}

bool CDatabasePeer::LoadCastleRow(const std::vector<std::uint8_t>& frame)
{
    if (frame.size() < unownedCastlePacketSize || !frame[3]) return false;
    const int id = static_cast<int>(ReadU32(frame.data() + 4));
    const auto guildId = ReadU32(frame.data() + 8);
    CastleRow row{0, static_cast<int>(ReadU32(frame.data() + 12)), frame[16], frame[17], {}};
    const auto inserted = castles_.emplace(id, std::move(row));
    if (!inserted.second) {
        log_->Add(CLog::Error, "CCastle::Load() castle insert error ( cid:%d )", id);
        return true;
    }
    if (!guildId) return frame.size() == unownedCastlePacketSize;
    if (frame[3] == 2) {
        log_->Add(CLog::Error, "CCastle::Load() guild error (cid:%d, gid:%d)", id, static_cast<int>(guildId));
        return true;
    }
    // The Castle packet already carries the GID in its base row. Character
    // trailers put the same DWORD immediately before the identical guild body.
    std::vector<std::uint8_t> guildBody(4 + frame.size() - unownedCastlePacketSize);
    WriteU32(guildBody.data(), guildId);
    std::copy(frame.begin() + unownedCastlePacketSize, frame.end(), guildBody.begin() + 4);
    const auto* cursor = guildBody.data();
    const auto* end = cursor + guildBody.size();
    GuildLoadTrailer trailer;
    if (protocol::DecodeGuildTrailer(cursor, end, trailer) != protocol::GuildDecodeStatus::Complete ||
        cursor != end || !trailer.hasSnapshot || !castleGuildInstaller_) return false;
    if (!castleGuildInstaller_(trailer.snapshot)) return false;
    inserted.first->second.guildId = guildId;
    return true;
}

bool CDatabasePeer::LoadWarBatch(const std::vector<std::uint8_t>& frame)
{
    const auto* cursor = frame.data() + 4;
    const auto* end = frame.data() + frame.size();
    for (unsigned i = 0; i < frame[3]; ++i) {
        if (end - cursor < 12) {
            return false;
        }
        const int castleId = static_cast<int>(ReadU32(cursor));
        WarRow row{static_cast<int>(ReadU32(cursor + 4)), static_cast<int>(ReadU32(cursor + 8)), {}, {}};
        cursor += 12;
        if (!ReadWarName(cursor, end, row.guildName) || !ReadWarName(cursor, end, row.leaderName)) {
            return false;
        }
        auto castle = castles_.find(castleId);
        if (castle == castles_.end()) {
            log_->Add(CLog::Error, "CWar::Load() not find castle (cid:%d)", castleId);
            return true;
        }
        castle->second.wars.push_back(std::move(row));
    }
    return cursor == end;
}

void CDatabasePeer::Stop(HANDLE cancel)
{
    castles_.clear();
    socket_.RequestClose(protocol::main_to_db::close, cancel);
}

void CDatabasePeer::Monitor(HWND window, UINT stopCommand)
{
    window_ = window;
    stopCommand_ = stopCommand;
    socket_.Observe(*this, CStartupPeer::Delivery::DisconnectOnly);
}

void CDatabasePeer::StartDispatch(DispatchCallbacks callbacks)
{
    callbacks_ = std::move(callbacks);
    socket_.Observe(*this);
}

bool CDatabasePeer::RequestCharacterList(std::uint32_t sessionId, std::uint32_t accountId)
{
    std::uint8_t request[11] = {11, 0, protocol::main_to_db::characterList};
    WriteU32(request + 3, sessionId);
    WriteU32(request + 7, accountId);
    return socket_.Write(request, sizeof request);
}

bool CDatabasePeer::RequestRosterMutation(protocol::RosterMutation operation, std::uint32_t sessionId,
                                         std::uint32_t accountId, std::uint32_t characterId)
{
    const auto packet = protocol::EncodeRosterMutation(operation, sessionId, accountId, characterId);
    return socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

bool CDatabasePeer::RequestCharacterCreation(std::uint32_t sessionId, std::uint32_t accountId,
                                            const protocol::CharacterCreationRequest& request)
{
    protocol::CharacterCreationFrame packet;
    const auto size = protocol::EncodeCharacterCreation(sessionId, accountId, request, packet);
    return size && socket_.Write(packet.data(), size);
}

bool CDatabasePeer::RequestCharacterLoad(std::uint32_t sessionId, std::uint32_t accountId,
                                         std::uint32_t characterId, std::uint32_t guildId, int allianceDetails)
{
    std::uint8_t request[20] = {20, 0, protocol::main_to_db::loadCharacter};
    WriteU32(request + 3, characterId);
    WriteU32(request + 7, guildId);
    WriteU32(request + 11, accountId);
    WriteU32(request + 15, sessionId);
    // Four-argument callers retain the original cold-load convention. Selection
    // supplies the registry's independently recovered detail/cache policy.
    request[19] = allianceDetails < 0 ? guildId != 0 : allianceDetails != 0;
    return socket_.Write(request, sizeof request);
}

bool CDatabasePeer::RequestSavedDestinations(std::uint32_t requestId, std::uint32_t characterId)
{
    std::uint8_t request[11] = {11, 0, protocol::main_to_db::savedDestinations};
    WriteU32(request + 3, requestId);
    WriteU32(request + 7, characterId);
    return socket_.Write(request, sizeof request);
}

bool CDatabasePeer::EditSavedDestination(std::uint32_t characterId, const protocol::SavedDestinationEdit& edit)
{
    protocol::SavedDestinationWriteFrame frame;
    const auto size = protocol::EncodeSavedDestinationEdit(characterId, edit, frame);
    return size && socket_.Write(frame.data(), size);
}

bool CDatabasePeer::CreateSavedDestination(std::uint32_t characterId, const SavedDestination& destination,
                                          const protocol::InventoryItem* cost)
{
    protocol::SavedDestinationWriteFrame frame;
    const auto size = protocol::EncodeSavedDestinationCreate(characterId, destination, frame);
    if (!size) {
        return false;
    }
    if (!cost) {
        return socket_.Write(frame.data(), size);
    }

    const auto charge = protocol::EncodeStackConsumption(characterId, *cost, protocol::item_reason::saveDestination);
    if (!charge.size) {
        return false;
    }
    std::array<std::uint8_t, sizeof frame + sizeof charge.bytes> writes;
    auto cursor = std::copy_n(charge.bytes.begin(), charge.size, writes.begin());
    std::copy_n(frame.begin(), size, cursor);
    return socket_.Write(writes.data(), charge.size + size);
}

void CDatabasePeer::RequestShortcut(std::uint32_t persistentId, std::uint32_t worldId)
{
    const auto frame = protocol::EncodeShortcutLoad(persistentId, worldId);
    socket_.Write(frame.data(), static_cast<DWORD>(frame.size()));
}

void CDatabasePeer::SaveShortcut(std::uint32_t persistentId, std::uint8_t mode, const ShortcutKeys& keys)
{
    const auto frame = protocol::EncodeShortcutSave(mode, persistentId, keys);
    socket_.Write(frame.data(), static_cast<DWORD>(frame.size()));
}

void CDatabasePeer::AddMentoringRelation(std::uint32_t characterId, const protocol::MentoringRelation& entry)
{
    const auto packet = protocol::EncodeMentoringAdd(characterId, entry);
    if (!packet.empty()) socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

void CDatabasePeer::AddMentoringBalance(std::uint32_t characterId, std::uint32_t delta)
{
    const auto packet = protocol::EncodeMentoringBalance(characterId, delta);
    socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

void CDatabasePeer::RequestFriendRoster(std::uint32_t characterId)
{
    const auto frame = protocol::EncodeFriendRosterRequest(characterId);
    socket_.Write(frame.data(), static_cast<DWORD>(frame.size()));
}

void CDatabasePeer::LookupFriend(std::uint32_t characterId, const std::string& name)
{
    std::array<std::uint8_t, protocol::maxFriendAddPacketSize> packet;
    const auto size = protocol::EncodeFriendLookupRequest(characterId, name, packet.data(), packet.size());
    if (size) {
        socket_.Write(packet.data(), size);
    }
}

void CDatabasePeer::AddFriend(std::uint32_t characterId, const protocol::FriendRecord& entry)
{
    std::array<std::uint8_t, protocol::maxFriendAddPacketSize> packet;
    const auto size = protocol::EncodeFriendAddRequest(characterId, entry, packet.data(), packet.size());
    if (size) {
        socket_.Write(packet.data(), size);
    }
}

void CDatabasePeer::RemoveFriends(std::uint32_t characterId, const protocol::FriendRemovals& removals)
{
    std::array<std::uint8_t, protocol::maxFriendRemovalRequestSize> packet;
    const auto size = protocol::EncodeFriendRemovalRequest(characterId, removals, packet.data(), packet.size());
    if (size) {
        socket_.Write(packet.data(), size);
    }
}

void CDatabasePeer::RequestMailboxList(std::uint32_t characterId)
{
    const auto frame = protocol::EncodeMailboxListRequest(characterId);
    socket_.Write(frame.data(), static_cast<DWORD>(frame.size()));
}

void CDatabasePeer::RequestMailboxBody(std::uint32_t characterId, const protocol::MailboxReference& mail)
{
    const auto frame = protocol::EncodeMailboxBodyRequest(characterId, mail);
    socket_.Write(frame.data(), static_cast<DWORD>(frame.size()));
}

void CDatabasePeer::RequestMailboxMutation(std::uint32_t characterId, std::uint32_t mailId, protocol::MailboxMutation action)
{
    const auto frame = protocol::EncodeMailboxMutationRequest(characterId, mailId, action);
    socket_.Write(frame.data(), static_cast<DWORD>(frame.size()));
}

bool CDatabasePeer::ReserveMailboxClaim(std::uint32_t characterId, const protocol::MailboxReference& mail)
{
    const auto frame = protocol::EncodeMailboxClaimRequest(characterId, mail);
    return socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

std::uint32_t CDatabasePeer::AllocateItemId()
{
    const auto next = lastItemId_.fetch_add(1, std::memory_order_relaxed) + 1;
    return next ? next : lastItemId_.fetch_add(1, std::memory_order_relaxed) + 1;
}

void CDatabasePeer::AbortMailboxClaim(std::uint32_t characterId, std::uint32_t mailId)
{
    const auto frame = protocol::EncodeMailboxClaimAbort(characterId, mailId);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CDatabasePeer::AbortMailboxClaim(std::uint32_t characterId, const protocol::MailboxReference& mail)
{
    const auto frame = protocol::EncodeMailboxClaimFinalization(characterId, mail, true);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

bool CDatabasePeer::CommitMailboxClaim(std::uint32_t characterId, const std::string& characterName,
                                       const protocol::MailboxReference& mail, const protocol::InventoryItem& item,
                                       const protocol::InventoryItem* wallet, const protocol::InventoryItem* mergeTarget)
{
    const auto frames = protocol::EncodeMailboxClaimCommit(characterId, characterName, mail, item, wallet, mergeTarget);
    return frames.size && socket_.Write(frames.bytes.data(), frames.size);
}

bool CDatabasePeer::CommitMailboxProceeds(std::uint32_t characterId, const protocol::MailboxReference& mail,
                                          const protocol::InventoryItem& source, const protocol::InventoryItem* wallet)
{
    const auto frames = protocol::EncodeMailboxProceedsCommit(characterId, mail, source, wallet);
    return frames.size && socket_.Write(frames.bytes.data(), frames.size);
}

bool CDatabasePeer::SendMail(std::uint32_t senderId, const std::string& sender, const std::string& recipient,
                             const protocol::MailSendDraft& draft, const protocol::MailSendAttachment& item)
{
    const auto frame = protocol::EncodeMailSend(senderId, sender, recipient, draft, item);
    return frame.size && socket_.Write(frame.bytes.data(), frame.size);
}

bool CDatabasePeer::PublishMail(std::uint32_t senderId, const protocol::MailSendResult& result,
                                 const protocol::InventoryItem& wallet, const protocol::InventoryItem* item)
{
    const auto postage = protocol::EncodeMailPostage(senderId, wallet, protocol::MailPostage(result.category));
    if (!postage.size || (result.category == protocol::mailbox_category::attachment) != (item != nullptr) ||
        (item && item->id != result.attachment.id)) {
        return false;
    }
    const auto finalize = protocol::EncodeMailSendFinalization(senderId, result, protocol::main_to_db::mailbox_send_flag::publish);
    std::array<std::uint8_t, protocol::ItemOwnerChangeFrame{}.size() + protocol::StackConsumptionFrame{}.bytes.size() +
                             protocol::MailSendFinalizationFrame{}.size()> frames;
    auto* output = frames.data();
    if (item) {
        if (result.attachment.index) {
            const auto split = protocol::EncodeItemQuantityUpdate(senderId, *item,
                -static_cast<std::int32_t>(result.attachment.quantity), protocol::item_reason::sendMailItem);
            output = std::copy(split.begin(), split.end(), output);
        } else {
            auto detached = *item;
            if (item->stackable) {
                detached.quantity = 0;
            }
            const auto detach = protocol::EncodeItemOwnerChange(senderId, 0, detached, protocol::item_reason::sendMailItem);
            output = std::copy(detach.begin(), detach.end(), output);
        }
    }
    output = std::copy_n(postage.bytes.begin(), postage.size, output);
    output = std::copy(finalize.begin(), finalize.end(), output);
    return socket_.Write(frames.data(), static_cast<int>(output - frames.data()));
}

void CDatabasePeer::RejectMail(std::uint32_t senderId, const protocol::MailSendResult& result, std::uint8_t outcome)
{
    const auto frame = protocol::EncodeMailSendFinalization(senderId, result, outcome);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CDatabasePeer::CancelMail(std::uint32_t senderId, std::uint32_t mailId)
{
    const auto frame = protocol::EncodeMailSendCancellation(senderId, mailId);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

bool CDatabasePeer::SaveCharacterProperties(std::uint32_t characterId, const CharacterProperties& properties,
                                             protocol::main_to_db::CharacterSaveMode mode)
{
    const auto packet = protocol::EncodeCharacterSave(characterId, properties, mode);
    return socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

bool CDatabasePeer::RequestGuildCreationCooldown(std::uint32_t actorId,const std::vector<std::uint32_t>& memberIds)
{
    const auto packet = protocol::EncodeGuildCreationCooldown(actorId,memberIds);
    return !packet.empty() && socket_.Write(packet.data(),static_cast<int>(packet.size()));
}

bool CDatabasePeer::RequestGuildCreationName(std::uint32_t actorId,const std::string& name)
{
    const auto packet = protocol::EncodeGuildCreationNameRequest(actorId,name);
    return !packet.empty() && socket_.Write(packet.data(),static_cast<int>(packet.size()));
}

void CDatabasePeer::PersistGuildCreation(std::uint32_t guildId,const std::string& name)
{
    const auto packet = protocol::EncodeGuildCreationWrite(guildId,name);
    if (!packet.empty()) socket_.Write(packet.data(),static_cast<int>(packet.size()));
}

void CDatabasePeer::RequestGuildInvitation(std::uint32_t actorId,std::uint32_t playerId,std::uint32_t guildId)
{
    const auto packet=protocol::EncodeGuildInvitationRequest(actorId,playerId,guildId);
    socket_.Write(packet.data(),static_cast<int>(packet.size()));
}
void CDatabasePeer::PersistGuildMember(std::uint32_t guildId,std::uint32_t playerId)
{
    const auto packet=protocol::EncodeGuildMemberWrite(guildId,playerId);
    socket_.Write(packet.data(),static_cast<int>(packet.size()));
}

void CDatabasePeer::PersistGuildSecession(std::uint32_t characterId,std::uint32_t deadline)
{
    const auto packet=protocol::EncodeGuildSecessionWrite(characterId,deadline);
    socket_.Write(packet.data(),static_cast<int>(packet.size()));
}

void CDatabasePeer::PersistGuildTodayMessage(std::uint32_t guildId, const std::string& message)
{
    protocol::GuildTodayMessageWrite frame;
    const auto size = protocol::EncodeGuildTodayMessageWrite(guildId, message, frame);
    if (size) socket_.Write(frame.data(), static_cast<int>(size));
}

void CDatabasePeer::PersistGuildRankPermissions(std::uint32_t guildId, const std::array<std::int32_t,5>& permissions)
{
    const auto frame = protocol::EncodeGuildRankPermissionsWrite(guildId, permissions);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CDatabasePeer::PersistGuildAppointment(std::uint32_t playerId, std::uint8_t rank, std::uint32_t date)
{
    const auto frame = protocol::EncodeGuildAppointmentWrite(playerId,rank,date);
    socket_.Write(frame.data(),static_cast<int>(frame.size()));
}

void CDatabasePeer::PersistGuildDissolution(std::uint32_t leaderId,std::uint32_t deadline)
{
    const auto frame = protocol::EncodeGuildDissolutionWrite(leaderId,deadline);
    socket_.Write(frame.data(),static_cast<int>(frame.size()));
}

void CDatabasePeer::DeleteGuildAlliance(std::uint32_t allianceId)
{
    const auto frame=protocol::EncodeGuildAllianceDelete(allianceId);
    socket_.Write(frame.data(),static_cast<int>(frame.size()));
}

void CDatabasePeer::CreateGuildAlliance(std::uint32_t allianceId,std::uint32_t expiration)
{
    const auto frame=protocol::EncodeGuildAllianceCreate(allianceId,expiration);
    socket_.Write(frame.data(),static_cast<int>(frame.size()));
}

void CDatabasePeer::JoinGuildAlliance(std::uint32_t allianceId,std::uint32_t guildId,std::uint8_t slot)
{
    const auto frame=protocol::EncodeGuildAllianceJoin(allianceId,guildId,slot);
    socket_.Write(frame.data(),static_cast<int>(frame.size()));
}

void CDatabasePeer::PersistGuildTitle(std::uint32_t guildId, std::uint8_t rank, const std::string& title)
{
    protocol::GuildTitleWrite frame{};
    const auto size = protocol::EncodeGuildTitleWrite(guildId,rank,title,frame);
    if (size) socket_.Write(frame.data(),static_cast<int>(size));
}

void CDatabasePeer::PersistGuildExperience(std::uint32_t guildId, std::uint32_t playerId, std::uint32_t amount)
{
    const auto frame = protocol::EncodeGuildExperienceWrite(guildId,playerId,amount);
    socket_.Write(frame.data(),static_cast<int>(frame.size()));
}

bool CDatabasePeer::SavePlayerEvents(std::uint32_t characterId,const PlayerEventList& events)
{
    const auto packet=protocol::EncodePlayerEventSave(characterId,events);
    return packet.empty() || socket_.Write(packet.data(),static_cast<int>(packet.size()));
}

bool CDatabasePeer::SaveStateMarker(std::uint32_t characterId, protocol::StateMarkerType type,
    std::uint32_t remainingSeconds, protocol::main_to_db::StateMarkerMode mode)
{
    const auto packet = protocol::EncodeStateMarker(characterId, type, remainingSeconds, mode);
    return socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

void CDatabasePeer::InsertStatistics(const std::array<std::uint32_t, 6>& population, std::int32_t currency)
{
    const auto packet = protocol::EncodePopulationStatistics(population, currency);
    socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

bool CDatabasePeer::PutOnItem(std::uint32_t itemId)
{
    const auto packet = protocol::EncodeEquipmentWrite(itemId, true);
    return socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

bool CDatabasePeer::PutOffItem(std::uint32_t itemId)
{
    const auto packet = protocol::EncodeEquipmentWrite(itemId, false);
    return socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

bool CDatabasePeer::SaveCocoonProgress(std::uint32_t characterId, const protocol::InventoryItem& item,
                                      protocol::main_to_db::CocoonProgressMode mode)
{
    const auto packet = protocol::EncodeCocoonProgress(characterId, item, mode);
    return socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

bool CDatabasePeer::UpdateBaseProperty(std::uint32_t characterId, std::uint16_t points, std::uint8_t property,
                                       std::uint8_t value)
{
    const auto packet = protocol::EncodeBasePropertyUpdate(characterId, points, property, value);
    return socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

bool CDatabasePeer::LearnSkill(std::uint32_t characterId, std::uint8_t index, std::uint16_t points)
{
    const auto packet = protocol::EncodeSkillLearn(characterId, index, points);
    return socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

bool CDatabasePeer::ChangeSpecialty(std::uint32_t characterId,std::uint8_t branchMask)
{
    const auto packet=protocol::EncodeSpecialtyChangeWrite(characterId,branchMask);
    return socket_.Write(packet.data(),static_cast<DWORD>(packet.size()));
}

bool CDatabasePeer::ResetSkill(std::uint32_t characterId,std::uint8_t index,std::int32_t rank,std::int32_t points)
{
    const auto packet=protocol::EncodeSkillResetWrite(characterId,index,rank,points);
    return socket_.Write(packet.data(),static_cast<int>(packet.size()));
}

bool CDatabasePeer::UpgradeSkill(std::uint32_t characterId, std::uint8_t index, std::int32_t rank, std::uint16_t points)
{
    const auto packet = protocol::EncodeSkillUpgrade(characterId, index, rank, points);
    return socket_.Write(packet.data(), static_cast<int>(packet.size()));
}

void CDatabasePeer::PersistItemEndurance(std::uint32_t itemId, std::uint32_t ownerId, std::uint8_t endurance)
{
    const auto frame = protocol::EncodeItemEnduranceWrite(itemId, ownerId, endurance);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CDatabasePeer::PersistItemPrefix(std::uint32_t itemId,std::uint32_t ownerId,std::int32_t prefixId,std::uint8_t priorMask)
{
    const auto frame=protocol::EncodeItemPrefixWrite(itemId,ownerId,prefixId,priorMask);
    socket_.Write(frame.data(),static_cast<int>(frame.size()));
}
void CDatabasePeer::ClearItemPrefixProtection(std::uint32_t itemId,std::uint32_t ownerId)
{
    const auto frame=protocol::EncodeItemProtectionClearWrite(itemId,ownerId,
        protocol::main_to_db::itemPrefixChange::protectedFailure);
    socket_.Write(frame.data(),static_cast<int>(frame.size()));
}

void CDatabasePeer::PersistItemProtection(const protocol::InventoryItem& item, std::uint32_t ownerId)
{
    const auto frame = protocol::EncodeItemProtectionWrite(item, ownerId);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CDatabasePeer::PersistItemCharm(std::uint32_t itemId, std::uint32_t ownerId,
    protocol::main_to_db::itemCharming::Property property, std::uint8_t value, std::uint8_t priorMask)
{
    const auto frame = protocol::EncodeItemCharmWrite(itemId,ownerId,property,value,priorMask);
    socket_.Write(frame.data(),static_cast<int>(frame.size()));
}

void CDatabasePeer::ClearItemCharmProtection(std::uint32_t itemId, std::uint32_t ownerId,
    protocol::main_to_db::itemCharming::Property property)
{
    const auto frame = protocol::EncodeItemCharmProtectionClear(itemId,ownerId,property);
    socket_.Write(frame.data(),static_cast<int>(frame.size()));
}

bool CDatabasePeer::PersistStackConsumption(std::uint32_t ownerId, const protocol::InventoryItem& item, std::uint8_t reason)
{
    const auto frame = protocol::EncodeStackConsumption(ownerId, item, reason);
    return frame.size && socket_.Write(frame.bytes.data(), frame.size);
}

void CDatabasePeer::InsertGroundPickup(std::uint32_t ownerId, const protocol::InventoryItem& item)
{
    const auto frame = protocol::EncodeItemInsertion(ownerId, item, protocol::item_reason::pickUpGroundItem);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CDatabasePeer::RecordPlayerKiller(const std::string& guild, const std::string& attacker, const std::string& victim)
{
    try {
        const std::lock_guard<std::mutex> lock(bulletinMutex_);
        protocol::InsertLiveBulletin(bulletin_, guild, attacker, victim);
    } catch (const std::bad_alloc&) {
        // Preserve the original asynchronous persistence attempt on allocation failure.
    }
    const auto frame = protocol::EncodePlayerKillerRecord(guild, attacker, victim);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CDatabasePeer::TransferGroundItem(std::uint32_t previousOwnerId, std::uint32_t ownerId,
                                      const protocol::InventoryItem& item, std::uint8_t reason)
{
    const auto frame = protocol::EncodeItemOwnerChange(previousOwnerId, ownerId, item, reason);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CDatabasePeer::DeleteGroundItem(std::uint32_t ownerId, const protocol::InventoryItem& item, std::uint8_t reason)
{
    const auto frame = protocol::EncodeItemDeletion(ownerId, item, reason, std::uint32_t{item.version} << 8);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CDatabasePeer::PersistItemDeletion(std::uint32_t ownerId, const protocol::InventoryItem& item, std::uint8_t reason,
                                         const protocol::ItemDeletionMetadata& metadata)
{
    const auto frame = protocol::EncodeItemDeletion(ownerId, item, reason, metadata);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CDatabasePeer::PersistItemInsertion(std::uint32_t ownerId, const protocol::InventoryItem& item, std::uint8_t reason)
{
    const auto frame = protocol::EncodeItemInsertion(ownerId, item, reason);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CDatabasePeer::PersistItemQuantityChange(std::uint32_t ownerId, const protocol::InventoryItem& item,
                                             std::int32_t change, std::uint8_t reason)
{
    if (change < 0 && std::uint32_t{0} - static_cast<std::uint32_t>(change) >= item.quantity) {
        const auto frame = protocol::EncodeItemDeletion(ownerId, item, reason,
            item.currency ? 0u : std::uint32_t{item.version} << 8);
        socket_.Write(frame.data(), static_cast<int>(frame.size()));
    } else {
        const auto frame = protocol::EncodeItemQuantityUpdate(ownerId, item, change, reason);
        socket_.Write(frame.data(), static_cast<int>(frame.size()));
    }
}

void CDatabasePeer::MergeGroundPickup(std::uint32_t ownerId, const protocol::InventoryItem& item, std::int32_t addedCount)
{
    const auto frame = protocol::EncodeItemQuantityUpdate(ownerId, item, addedCount, protocol::item_reason::pickUpGroundItem);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

bool CDatabasePeer::ChargeStorageFee(std::uint32_t ownerId, const protocol::InventoryItem& currency, std::uint32_t amount)
{
    const auto frame = protocol::EncodeStorageFee(ownerId, currency, amount);
    return frame.size && socket_.Write(frame.bytes.data(), frame.size);
}

bool CDatabasePeer::DepositStorageItem(std::uint32_t itemId, std::uint32_t characterId, std::uint32_t accountId,
                                       std::int32_t quantity)
{
    if (!characterId || !accountId || quantity <= 0) {
        return false;
    }
    const auto frame = protocol::EncodeStorageDeposit(itemId, characterId, accountId, quantity);
    return socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

bool CDatabasePeer::WithdrawStorageItem(std::uint32_t itemId, std::uint32_t characterId, std::int32_t quantity)
{
    if (!characterId || quantity <= 0) {
        return false;
    }
    const auto frame = protocol::EncodeStorageWithdrawal(itemId, characterId, quantity);
    return socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

bool CDatabasePeer::DepositStorageStack(std::uint32_t characterId, std::uint32_t accountId,
                                       const protocol::InventoryItem& source, std::uint32_t destinationId,
                                       std::uint32_t amount, bool merges)
{
    const auto frames = protocol::EncodeStorageStackDeposit(characterId, accountId, source, destinationId, amount, merges);
    return frames.size && socket_.Write(frames.bytes.data(), frames.size);
}

bool CDatabasePeer::WithdrawStorageStack(std::uint32_t characterId, const protocol::InventoryItem& source,
                                        std::uint32_t destinationId, std::uint32_t amount, bool merges)
{
    const auto frames = protocol::EncodeStorageStackWithdrawal(characterId, source, destinationId, amount, merges);
    return frames.size && socket_.Write(frames.bytes.data(), frames.size);
}

void CDatabasePeer::DeliverRoster(const std::vector<std::uint8_t>& frame, bool deleted)
{
    if (!callbacks_.roster || frame.size() < rosterHeaderSize) {
        return;
    }
    const auto rowBytes = std::size_t{frame[8]} | (std::size_t{frame[9]} << 8);
    if (rowBytes != frame.size() - rosterHeaderSize) {
        return;
    }

    // The row view is only valid for the duration of the callback.
    callbacks_.roster({ReadU32(frame.data() + 3), frame[7], deleted, frame.data() + rosterHeaderSize, rowBytes});
}

void CDatabasePeer::DeliverSavedDestinations(const std::vector<std::uint8_t>& frame)
{
    if (!callbacks_.savedDestinations || frame.size() < savedDestinationsHeaderSize) {
        return;
    }
    const auto count = frame[7];
    const auto size = frame.size() - savedDestinationsHeaderSize;
    DbSavedDestinations result{ReadU32(frame.data() + 3), {}};
    if (protocol::DecodeSavedDestinations(frame.data() + savedDestinationsHeaderSize, size, count, result.entries)) {
        callbacks_.savedDestinations(std::move(result));
    }
}

void CDatabasePeer::LoadBulletin(const std::vector<std::uint8_t>& frame)
{
    try {
        std::vector<protocol::BulletinRow> batch;
        if (!protocol::DecodeBulletinBatch(frame.data() + 3, frame.size() - 3, batch) || batch.empty()) {
            return;
        }

        const std::lock_guard<std::mutex> lock(bulletinMutex_);
        const auto count = (std::min)(batch.size(), protocol::maxBulletinRows - bulletin_.size());
        bulletin_.insert(bulletin_.end(), batch.begin(), batch.begin() + count);
    } catch (const std::bad_alloc&) {
        // Retain the previous bulletin when a batch cannot be stored.
    }
}

std::uint16_t CDatabasePeer::WriteBulletinSnapshot(std::uint8_t* packet, std::size_t capacity) const
{
    const std::lock_guard<std::mutex> lock(bulletinMutex_);
    return protocol::EncodeBulletinSnapshot(bulletin_, packet, capacity);
}

bool CDatabasePeer::OnPeerFrame(const std::vector<std::uint8_t>& frame)
{
    const auto opcode = frame[2];
    if (opcode == protocol::db_to_main::version) {
        return RegisterVersion(frame);
    }
    if (opcode == protocol::db_to_main::roster || opcode == protocol::db_to_main::deletedRoster) {
        DeliverRoster(frame, opcode == protocol::db_to_main::deletedRoster);
    } else if (opcode == protocol::db_to_main::characterCreationResult) {
        protocol::CharacterCreationResult result{};
        if (callbacks_.characterCreation && protocol::DecodeCharacterCreationResult(frame, result)) {
            callbacks_.characterCreation(result);
        }
    } else if (opcode == protocol::db_to_main::loadCharacter) {
        if (callbacks_.characterLoad && frame.size() >= characterLoadHeaderSize) {
            callbacks_.characterLoad({ReadU32(frame.data() + 3), frame[7],
                                 frame.data() + characterLoadHeaderSize, frame.size() - characterLoadHeaderSize});
        }
    } else if (opcode == protocol::db_to_main::savedDestinations) {
        DeliverSavedDestinations(frame);
    } else if (opcode == protocol::db_to_main::savedDestinationCreateResult) {
        DbSavedDestinationCreateResult result{};
        if (callbacks_.savedDestinationCreate && protocol::DecodeSavedDestinationCreateResult(frame.data(), frame.size(), result)) {
            callbacks_.savedDestinationCreate(result);
        }
    } else if (opcode == protocol::db_to_main::guildCreationCooldown) {
        protocol::GuildCreationCooldownReply reply;
        if (callbacks_.guildCreationCooldown && protocol::DecodeGuildCreationCooldownReply(frame.data(),frame.size(),reply))
            callbacks_.guildCreationCooldown(reply);
    } else if (opcode == protocol::db_to_main::guildCreationNameResult) {
        protocol::GuildCreationNameReply reply;
        if (callbacks_.guildCreationName && protocol::DecodeGuildCreationNameReply(frame.data(),frame.size(),reply))
            callbacks_.guildCreationName(reply);
    } else if (opcode == protocol::db_to_main::guildInvitationResult) {
        protocol::GuildInvitationReply reply;
        if(callbacks_.guildInvitation && protocol::DecodeGuildInvitationReply(frame.data(),frame.size(),reply))
            callbacks_.guildInvitation(reply);
    } else if (opcode == protocol::db_to_main::playerRename) {
        protocol::PlayerRenameReply reply;
        if (callbacks_.playerRename && protocol::DecodePlayerRenameReply(frame.data(), frame.size(), reply))
            callbacks_.playerRename(reply);
    } else if (opcode == protocol::db_to_main::guildRename) {
        protocol::GuildRenameReply reply;
        if (callbacks_.guildRename && protocol::DecodeGuildRenameReply(frame.data(), frame.size(), reply))
            callbacks_.guildRename(reply);
    } else if (opcode == protocol::db_to_main::event) {
        protocol::SponsorEventReply reply;
        if (callbacks_.sponsor && protocol::DecodeSponsorEventReply(frame.data(), frame.size(), protocol::SponsorReplySource::Data, reply)) {
            callbacks_.sponsor(reply);
        }
    } else if (opcode == protocol::db_to_main::shortcut) {
        DbShortcutReply reply{};
        if (callbacks_.shortcut && protocol::DecodeShortcutReply(frame.data(), frame.size(), reply)) {
            callbacks_.shortcut(reply);
        }
    } else if (opcode == protocol::db_to_main::friends) {
        constexpr std::size_t friendRosterHeaderSize = 9;
        constexpr std::size_t friendLookupHeaderSize = 8;
        if ((config_->systemFlags & protocol::system_flag::friends) && frame.size() >= friendRosterHeaderSize) {
            const auto characterId = ReadU32(frame.data() + 3);
            if (frame[7] == protocol::db_to_main::friend_mode::roster && callbacks_.friendRoster) {
                callbacks_.friendRoster({characterId, frame[8], frame.data() + friendRosterHeaderSize,
                                       frame.size() - friendRosterHeaderSize});
            } else if (frame[7] == protocol::db_to_main::friend_mode::lookup && callbacks_.friendLookup) {
                callbacks_.friendLookup({characterId, frame.data() + friendLookupHeaderSize,
                                       frame.size() - friendLookupHeaderSize});
            }
        }
    } else if (opcode == protocol::db_to_main::mailbox) {
        constexpr std::size_t mailboxHeaderSize = 8;
        if (callbacks_.mailbox && (config_->systemFlags & protocol::system_flag::mailbox) && frame.size() > mailboxHeaderSize) {
            callbacks_.mailbox({ReadU32(frame.data() + 3), lastItemId_.load(std::memory_order_relaxed), frame[7],
                              frame.data() + mailboxHeaderSize, frame.size() - mailboxHeaderSize});
        }
    } else if (opcode == protocol::db_to_main::bulletin) {
        LoadBulletin(frame);
    } else if (opcode == protocol::db_to_main::deleteCharacter || opcode == protocol::db_to_main::restoreCharacter) {
        protocol::RosterMutationResult result{};
        if (callbacks_.rosterMutation && protocol::DecodeRosterMutationResult(frame, result)) {
            callbacks_.rosterMutation(result);
        }
    } else if (opcode > protocol::db_to_main::lastAssigned ||
               (opcode >= protocol::db_to_main::firstUnassigned && opcode <= protocol::db_to_main::lastUnassigned)) {
        log_->Add(CLog::Error, "invalid packet type at CDBSocket::Process Type(%d)", static_cast<int>(opcode));
    }
    return true;
}

void CDatabasePeer::OnPeerDisconnected()
{
    log_->Add(CLog::Error, "Connection closed from DB Server");
    PostMessageA(window_, WM_COMMAND, stopCommand_, 0);
}

void CDatabasePeer::Close()
{
    socket_.Close();
    callbacks_ = {};
}

} // namespace mainsvrt
