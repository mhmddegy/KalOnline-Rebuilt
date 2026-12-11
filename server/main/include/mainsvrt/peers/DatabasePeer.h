#pragma once
#include "mainsvrt/protocol/ItemCharming.h"

#include "mainsvrt/net/StartupPeer.h"
#include "mainsvrt/peers/ClientSessionMessages.h"
#include "mainsvrt/protocol/Bulletin.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/CharacterInventory.h"
#include "mainsvrt/protocol/CharacterPersistence.h"
#include "mainsvrt/protocol/CharacterRoster.h"

#include <atomic>
#include <array>
#include <functional>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace mainsvrt {

class CLog;
struct CharacterProperties;
struct GuildSnapshot;
class PlayerEventList;
struct CMainConfig;

namespace protocol {
struct SavedDestinationEdit;
struct GuildInvitationReply;
struct GuildCreationCooldownReply;
struct GuildCreationNameReply;
struct PlayerRenameReply;
struct GuildRenameReply;
struct PlayerAppearance;
struct SponsorEventReply;
struct FriendRemovals;
struct FriendRecord;
struct MentoringRelation;
struct InventoryItem;
struct ItemDeletionMetadata;
struct MixMetadataWrite;
struct MailboxReference;
struct MailSendDraft;
struct MailSendAttachment;
struct MailSendResult;
enum class MailboxMutation : std::uint8_t;
}

class CDatabasePeer final : private CPeerObserver {
public:
    struct DispatchCallbacks {
        std::function<void(const DbCharacterRoster&)> roster;
        std::function<void(const protocol::CharacterCreationResult&)> characterCreation;
        std::function<void(const DbCharacterLoadResult&)> characterLoad;
        std::function<void(DbSavedDestinations)> savedDestinations;
        std::function<void(const DbSavedDestinationCreateResult&)> savedDestinationCreate;
        std::function<void(const protocol::RosterMutationResult&)> rosterMutation;
        std::function<void(const DbMailboxReply&)> mailbox;
        std::function<void(const DbFriendRoster&)> friendRoster;
        std::function<void(const DbFriendLookup&)> friendLookup;
        std::function<void(const DbShortcutReply&)> shortcut;
        std::function<void(const protocol::GuildInvitationReply&)> guildInvitation;
        std::function<void(const protocol::GuildCreationCooldownReply&)> guildCreationCooldown;
        std::function<void(const protocol::GuildCreationNameReply&)> guildCreationName;
        std::function<void(const protocol::PlayerRenameReply&)> playerRename;
        std::function<void(const protocol::GuildRenameReply&)> guildRename;
        std::function<void(const protocol::SponsorEventReply&)> sponsor;
    };

    ~CDatabasePeer();

    bool Start(const CIOCompletionPort& port, const CMainConfig& config, CLog& log, HANDLE stop);
    bool InitializeCastleState(HANDLE stop, std::function<bool(const GuildSnapshot&)> installGuild = {});
    void SaveRevivalPoint(std::uint32_t characterId, std::uint8_t index);
    void SaveAppearance(std::uint32_t characterId, protocol::PlayerAppearance appearance);
    void LookupEventSponsor(std::uint32_t actorId, const std::string& name);
    bool InitializeWarState(HANDLE stop);
    bool TryGetCastleRate(std::int32_t castleId, std::uint8_t& rate) const;
    bool IsCastleGuild(std::uint32_t guildId) const;
    void Monitor(HWND window, UINT stopCommand);
    void StartDispatch(DispatchCallbacks callbacks = {});
    bool RequestCharacterList(std::uint32_t sessionId, std::uint32_t accountId);
    bool RequestCharacterCreation(std::uint32_t sessionId, std::uint32_t accountId,
                                  const protocol::CharacterCreationRequest& request);
    bool RequestRosterMutation(protocol::RosterMutation operation, std::uint32_t sessionId,
                               std::uint32_t accountId, std::uint32_t characterId);
    bool RequestCharacterLoad(std::uint32_t sessionId, std::uint32_t accountId,
                              std::uint32_t characterId, std::uint32_t guildId, int allianceDetails = -1);
    bool SaveCharacterProperties(std::uint32_t characterId, const CharacterProperties& properties,
        protocol::main_to_db::CharacterSaveMode mode = protocol::main_to_db::CharacterSaveMode::Ordinary);
    void RequestGuildInvitation(std::uint32_t actorId,std::uint32_t playerId,std::uint32_t guildId);
    bool RequestGuildCreationCooldown(std::uint32_t actorId,const std::vector<std::uint32_t>& memberIds);
    bool RequestGuildCreationName(std::uint32_t actorId,const std::string& name);
    void PersistGuildCreation(std::uint32_t guildId,const std::string& name);
    void PersistGuildMember(std::uint32_t guildId,std::uint32_t playerId);
    void PersistGuildSecession(std::uint32_t characterId,std::uint32_t deadline);
    void PersistGuildDissolution(std::uint32_t leaderId,std::uint32_t deadline);
    void DeleteGuildAlliance(std::uint32_t allianceId);
    void CreateGuildAlliance(std::uint32_t allianceId,std::uint32_t expiration);
    void JoinGuildAlliance(std::uint32_t allianceId,std::uint32_t guildId,std::uint8_t slot);
    void PersistGuildTodayMessage(std::uint32_t guildId, const std::string& message);
    void PersistGuildTitle(std::uint32_t guildId, std::uint8_t rank, const std::string& title);
    void PersistGuildAppointment(std::uint32_t playerId, std::uint8_t rank, std::uint32_t date);
    void PersistGuildExperience(std::uint32_t guildId, std::uint32_t playerId, std::uint32_t amount);
    void PersistGuildRankPermissions(std::uint32_t guildId, const std::array<std::int32_t,5>& permissions);
    void RequestPlayerRename(std::uint32_t actorId, std::uint32_t playerId, const std::string& oldName, const std::string& newName);
    void RequestGuildRename(std::uint32_t actorId, std::uint32_t guildId, const std::string& oldName, const std::string& newName);
    bool SavePlayerEvents(std::uint32_t characterId,const PlayerEventList& events);
    bool SaveStateMarker(std::uint32_t characterId, protocol::StateMarkerType type,
        std::uint32_t remainingSeconds, protocol::main_to_db::StateMarkerMode mode);
    void InsertStatistics(const std::array<std::uint32_t, 6>& population, std::int32_t currency);
    bool PutOnItem(std::uint32_t itemId);
    bool PutOffItem(std::uint32_t itemId);
    bool SaveCocoonProgress(std::uint32_t characterId, const protocol::InventoryItem& item,
        protocol::main_to_db::CocoonProgressMode mode = protocol::main_to_db::CocoonProgressMode::ExperienceOnly);
    bool UpdateBaseProperty(std::uint32_t characterId, std::uint16_t points, std::uint8_t property, std::uint8_t value);
    bool LearnSkill(std::uint32_t characterId, std::uint8_t index, std::uint16_t points);
    bool ChangeSpecialty(std::uint32_t characterId,std::uint8_t branchMask);
    bool ResetSkill(std::uint32_t characterId,std::uint8_t index,std::int32_t rank,std::int32_t points);
    bool UpgradeSkill(std::uint32_t characterId, std::uint8_t index, std::int32_t rank, std::uint16_t points);
    // The caller supplies an item from the owning character's loaded inventory.
    bool PersistStackConsumption(std::uint32_t ownerId, const protocol::InventoryItem& item, std::uint8_t reason);
    void PersistItemEndurance(std::uint32_t itemId, std::uint32_t ownerId, std::uint8_t endurance);
    void PersistItemPrefix(std::uint32_t itemId,std::uint32_t ownerId,std::int32_t prefixId,std::uint8_t priorMask);
    void ClearItemPrefixProtection(std::uint32_t itemId,std::uint32_t ownerId);
    void PersistItemProtection(const protocol::InventoryItem& item, std::uint32_t ownerId);
    void ClearEnforceItemInfo(std::uint32_t itemId,std::uint32_t ownerId,std::uint32_t mask);
    void SetEnforceItemInfo(const protocol::InventoryItem& item,std::uint32_t ownerId);
    void WriteMixItemMetadata(const protocol::MixMetadataWrite& write,std::uint32_t ownerId);
    void PersistItemCharm(std::uint32_t itemId, std::uint32_t ownerId,
        protocol::main_to_db::itemCharming::Property property, std::uint8_t value, std::uint8_t priorMask);
    void ClearItemCharmProtection(std::uint32_t itemId, std::uint32_t ownerId,
        protocol::main_to_db::itemCharming::Property property);
    void PersistQuestPoint(std::uint32_t owner, std::uint8_t property, std::uint16_t value);
    void PersistQuestFlag(std::uint32_t owner, std::uint16_t quest, std::uint8_t flag,
                          std::uint8_t cleared, bool insert);
    void PersistItemInsertion(std::uint32_t ownerId, const protocol::InventoryItem& item, std::uint8_t reason);
    void PersistItemQuantityChange(std::uint32_t ownerId, const protocol::InventoryItem& item,
                                   std::int32_t change, std::uint8_t reason);
    void InsertGroundPickup(std::uint32_t ownerId, const protocol::InventoryItem& item);
    void RecordPlayerKiller(const std::string& guild, const std::string& attacker, const std::string& victim);
    void TransferGroundItem(std::uint32_t previousOwnerId, std::uint32_t ownerId,
                            const protocol::InventoryItem& item, std::uint8_t reason);
    void DeleteGroundItem(std::uint32_t ownerId, const protocol::InventoryItem& item, std::uint8_t reason);
    void PersistItemDeletion(std::uint32_t ownerId, const protocol::InventoryItem& item, std::uint8_t reason,
                             const protocol::ItemDeletionMetadata& metadata);
    void MergeGroundPickup(std::uint32_t ownerId, const protocol::InventoryItem& item, std::int32_t addedCount);
    bool ChargeStorageFee(std::uint32_t ownerId, const protocol::InventoryItem& currency, std::uint32_t amount);
    // The caller resolves the item's current owner and complete quantity before transferring it.
    bool DepositStorageItem(std::uint32_t itemId, std::uint32_t characterId, std::uint32_t accountId, std::int32_t quantity);
    bool WithdrawStorageItem(std::uint32_t itemId, std::uint32_t characterId, std::int32_t quantity);
    bool DepositStorageStack(std::uint32_t characterId, std::uint32_t accountId, const protocol::InventoryItem& source,
                             std::uint32_t destinationId, std::uint32_t amount, bool merges);
    bool WithdrawStorageStack(std::uint32_t characterId, const protocol::InventoryItem& source,
                              std::uint32_t destinationId, std::uint32_t amount, bool merges);
    bool RequestSavedDestinations(std::uint32_t requestId, std::uint32_t characterId);
    bool CreateSavedDestination(std::uint32_t characterId, const SavedDestination& destination,
                                const protocol::InventoryItem* cost = nullptr);
    bool EditSavedDestination(std::uint32_t characterId, const protocol::SavedDestinationEdit& edit);
    void RequestShortcut(std::uint32_t persistentId, std::uint32_t worldId);
    void SaveShortcut(std::uint32_t persistentId, std::uint8_t mode, const ShortcutKeys& keys);
    void AddMentoringRelation(std::uint32_t characterId, const protocol::MentoringRelation& entry);
    void AddMentoringBalance(std::uint32_t characterId, std::uint32_t delta);
    void RequestFriendRoster(std::uint32_t characterId);
    void LookupFriend(std::uint32_t characterId, const std::string& name);
    void AddFriend(std::uint32_t characterId, const protocol::FriendRecord& entry);
    void RemoveFriends(std::uint32_t characterId, const protocol::FriendRemovals& removals);
    void RequestMailboxList(std::uint32_t characterId);
    void RequestMailboxBody(std::uint32_t characterId, const protocol::MailboxReference& mail);
    void RequestMailboxMutation(std::uint32_t characterId, std::uint32_t mailId, protocol::MailboxMutation action);
    bool ReserveMailboxClaim(std::uint32_t characterId, const protocol::MailboxReference& mail);
    std::uint32_t AllocateItemId();
    void AbortMailboxClaim(std::uint32_t characterId, std::uint32_t mailId);
    void AbortMailboxClaim(std::uint32_t characterId, const protocol::MailboxReference& mail);
    bool CommitMailboxClaim(std::uint32_t characterId, const std::string& characterName,
                            const protocol::MailboxReference& mail, const protocol::InventoryItem& item,
                            const protocol::InventoryItem* wallet, const protocol::InventoryItem* mergeTarget);
    bool CommitMailboxProceeds(std::uint32_t characterId, const protocol::MailboxReference& mail,
                               const protocol::InventoryItem& source, const protocol::InventoryItem* wallet);
    bool SendMail(std::uint32_t senderId, const std::string& sender, const std::string& recipient,
                  const protocol::MailSendDraft& draft, const protocol::MailSendAttachment& item);
    bool PublishMail(std::uint32_t senderId, const protocol::MailSendResult& result,
                     const protocol::InventoryItem& wallet, const protocol::InventoryItem* item = nullptr);
    void RejectMail(std::uint32_t senderId, const protocol::MailSendResult& result, std::uint8_t outcome);
    void CancelMail(std::uint32_t senderId, std::uint32_t mailId);
    std::uint16_t WriteBulletinSnapshot(std::uint8_t* packet, std::size_t capacity) const;
    unsigned PendingOutput() const { return socket_.PendingOutput(); }
    void Stop(HANDLE cancel);
    void Close();

private:
    struct WarRow {
        int guildId;
        int leaderId;
        std::string guildName;
        std::string leaderName;
    };

    struct CastleRow {
        std::uint32_t guildId;
        int tax;
        std::uint8_t taxRate;
        std::uint8_t gateLimit;
        std::vector<WarRow> wars;
    };

    bool InitializeState(std::uint8_t requestType, std::uint8_t replyType, HANDLE stop);
    bool RegisterVersion(const std::vector<std::uint8_t>& frame);
    void LoadBulletin(const std::vector<std::uint8_t>& frame);
    void DeliverRoster(const std::vector<std::uint8_t>& frame, bool deleted);
    void DeliverSavedDestinations(const std::vector<std::uint8_t>& frame);
    bool LoadCastleRow(const std::vector<std::uint8_t>& frame);
    std::function<bool(const GuildSnapshot&)> castleGuildInstaller_;
    bool LoadWarBatch(const std::vector<std::uint8_t>& frame);
    bool OnPeerFrame(const std::vector<std::uint8_t>& frame) override;
    void OnPeerDisconnected() override;

    CStartupPeer socket_;
    const CMainConfig* config_ = nullptr;
    CLog* log_ = nullptr;
    HWND window_ = nullptr;
    UINT stopCommand_ = 0;
    DispatchCallbacks callbacks_;
    std::atomic<std::uint32_t> lastItemId_{0};
    mutable std::mutex bulletinMutex_;
    std::vector<protocol::BulletinRow> bulletin_;
    std::map<int, CastleRow> castles_;
};

} // namespace mainsvrt
