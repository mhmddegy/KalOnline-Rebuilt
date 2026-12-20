#pragma once
#include "mainsvrt/protocol/PlayerRename.h"

#include "mainsvrt/protocol/PairedPvp.h"

#include "mainsvrt/world/PlayerRegistry.h"
#include "mainsvrt/world/GuildRegistry.h"

#include <winsock2.h>

#include "mainsvrt/net/ClientHandshake.h"
#include "mainsvrt/net/CompletionPort.h"
#include "mainsvrt/peers/ClientSessionMessages.h"
#include "mainsvrt/protocol/CharacterRoster.h"
#include "mainsvrt/protocol/CharacterBuffs.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/protocol/Mailbox.h"
#include "mainsvrt/protocol/MailboxSend.h"
#include "mainsvrt/protocol/MonsterScenePackets.h"
#include "mainsvrt/protocol/PartyPackets.h"
#include "mainsvrt/system/ServerRandom.h"
#include "mainsvrt/system/Calendar.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/world/MonsterGenerator.h"
#include "mainsvrt/world/WorldPopulation.h"
#include "mainsvrt/world/SealEvent.h"

#include <array>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>

namespace mainsvrt {

struct PhysicalAttackStats;
enum class CocoonGrowthSource;

class CLog;
class CIOWaitLoop;
class CIOCompletionTimer;
class CAuthPeer;
class CDatabasePeer;
class CItemGroups;
class CQuestDefinitions;
struct QuestCondition;
struct QuestAction;
class CServiceActors;
struct ServiceActor;
class CSkillDefinitions;
class CWorldMaps;
struct CharacterProfile;
struct SkillResetEvent;
struct SkillResetPlan;
struct CharacterProperties;
struct StatRespecEffect;
enum class RewardBoxKind;
struct PlayerTrade;
struct MonsterExperienceOwner;
struct GeneratedItemRequest;
struct WeaponEnhancementPlan;

namespace protocol {
struct ActiveSkillRequest;
struct ChatMessage;
struct GuildInvitationReply;
struct GuildAllianceCommand;
struct GuildCreationCooldownReply;
struct GuildCreationNameReply;
struct GuildAppointmentCommand;
struct GuildTitleCommand;
struct SponsorEventReply;
struct AuthRewardDelivery;
struct FriendRecord;
struct InventoryItem;
struct EquipmentOperation;
struct MovementDelta;
struct ShadowFangRequest;
}

class CClientListener final : private CIOCompletionTarget {
public:
    struct ConnectionCounts {
        unsigned current;
        unsigned peak;
    };
    using TickSource = DWORD (WINAPI*)();

    CClientListener(CIOCompletionPort& port, CLog& log, const CMainConfig& config,
                    CAuthPeer& auth, CDatabasePeer& database, const CWorldMaps& maps,
                    const CItemDefinitions& itemDefinitions, const CServiceActors& serviceActors,
                    const CSkillDefinitions& skillDefinitions, const CMonsterDefinitions& monsterDefinitions,
                    const CItemGroups& itemGroups,
                    TickSource tickSource = GetTickCount, const CQuestDefinitions* quests = nullptr, CalendarSources calendarSources = {});
    CClientListener(const CClientListener&) = delete;
    CClientListener& operator=(const CClientListener&) = delete;
    ~CClientListener();

    void SeedHandshake(std::uint32_t seconds);
    int ProtocolSeed() const noexcept;
    void SetProtocolSeed(int seed) noexcept;
    bool Open(int port, CIOWaitLoop& waitLoop);
    void EnableSessions();
    bool InstallCastleGuild(const GuildSnapshot& snapshot);
    void OnAuthLogin(const AuthLoginResult& result);
    void OnAuthUnavailable();
    void OnAuthRegistered();
    void OnAuthKick(std::uint32_t sessionId);
    void OnAuthReward(const protocol::AuthRewardDelivery& reward);
    void OnDbCharacterRoster(const DbCharacterRoster& roster);
    void OnDbCharacterCreation(const protocol::CharacterCreationResult& result);
    void OnDbCharacterLoad(const DbCharacterLoadResult& result);
    void OnDbRosterMutation(const protocol::RosterMutationResult& result);
    void OnDbSavedDestinations(DbSavedDestinations result);
    void OnDbSavedDestinationCreateResult(const DbSavedDestinationCreateResult& result);
    void OnDbMailboxReply(const DbMailboxReply& result);
    void OnDbFriendRoster(const DbFriendRoster& result);
    void OnDbFriendLookup(const DbFriendLookup& result);
    void OnDbShortcutReply(const DbShortcutReply& reply);
    void OnDbGuildInvitation(const protocol::GuildInvitationReply& reply);
    void OnDbGuildCreationCooldown(const protocol::GuildCreationCooldownReply& reply);
    void OnDbGuildCreationName(const protocol::GuildCreationNameReply& reply);
    void OnDbPlayerRename(const protocol::PlayerRenameReply& reply);
    void OnDbGuildRename(const protocol::GuildRenameReply& reply);
    void OnSponsorEventReply(const protocol::SponsorEventReply& reply);
    ConnectionCounts Counts() const;
    std::int32_t CurrencyChange() const noexcept;
    std::size_t WorldPopulation() const;
    void BroadcastNotice(const char* text);
    void BroadcastShutdownCountdown(protocol::CountdownUnit unit, std::uint8_t remaining);
    void BroadcastServerStopping();
    void Stop();
    void Close();

private:
    struct Connection;
    struct Party {
        std::array<std::uint32_t, protocol::maxPartyMembers> members{};
        std::size_t count = 0;
        int maximumLevel = 0;
    };
    struct GuildTrialMember {
        std::uint32_t playerId = 0, sessionId = 0;
        std::uint8_t rank = 0;
        std::string name;
    };
    struct GuildTrial {
        std::vector<GuildTrialMember> members;
        std::array<std::string,6> titles;
        bool cooldownApproved = false;
    };
    CCalendar calendar_;
    static constexpr DWORD monsterAiInterval = 30;

    void OnAcceptEvent();
    bool ScheduleCalendar(CIOWaitLoop& waitLoop, DWORD delay);
    void OnCalendarTimer(CIOWaitLoop& waitLoop);
    void SendPopulationCensus();
    void DecayCombatRoles();
    void SendKeepalives();
    bool ScheduleRecovery();
    void RecordCurrencyChange(std::int32_t amount) noexcept;
    void OnRecoveryTimer(std::uint64_t generation);
    bool RecoverVitals(Connection& client);
    bool HandleCookingRequest(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool CancelCooking(Connection& client);
    bool RecoverCooking(Connection& client, std::uint32_t now);
    bool DebitCookingItem(Connection& client, std::uint32_t itemId, std::uint32_t amount);
    bool HandleRevivalRequest(Connection& client);
    bool HandleLinkedRevival(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool RemoveLinkedRevivalWeakness(Connection& client, CharacterProfile& character);
    bool HandleRevivalPointSelection(Connection& client, std::uint8_t row,
                                     const std::uint8_t* data, std::size_t size);
    bool BeginRevival(Connection& client);
    bool HandleKeepaliveReply(Connection& client, std::uint32_t tick);
    void OnCompletion(bool success, DWORD transferred, OVERLAPPED* overlapped) noexcept override;
    void OnClientCompletion(Connection& client, bool success, DWORD transferred, OVERLAPPED* operation);
    bool Receive(Connection& client);
    bool ConsumeFrames(Connection& client);
    bool DispatchClientPacket(Connection& client, std::uint8_t row, const std::uint8_t* frame, std::size_t size);
    bool HandleLogin(Connection& client, std::uint8_t row, const std::uint8_t* data, const std::uint8_t* end);
    bool HandleCharacterSelection(Connection& client, std::uint8_t row, const std::uint8_t* data);
    bool InstallLoadedGuild(const CharacterProfile& profile);
    bool AssociateLoadedGuild(Connection& client);
    void LeaveLoadedGuild(Connection& client);
    bool BeginGuildTrial(Connection& client);
    bool HandleGuildTrialConsent(Connection& client,std::uint8_t consent);
    bool HandleGuildTrialName(Connection& client,std::string name);
    bool SendGuildTrialPacket(Connection& client,const std::vector<std::uint8_t>& packet);
    std::shared_ptr<Connection> FindGuildTrialMember(std::uint32_t trialId,std::uint32_t sessionId) const;
    void CancelGuildTrial(std::uint32_t trialId,Connection* departing = nullptr);
    bool HandleGuildRequest(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleGuildSecession(Connection& client);
    bool HandleGuildTodayMessage(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleGuildExperience(Connection& client, std::uint8_t selector);
    bool HandleGuildRemovalCommand(Connection& client,const std::string& targetName);
    bool HandleGuildDissolution(Connection& client,bool menuRequest);
    bool HandleGuildAppointmentCommand(Connection& client, const protocol::GuildAppointmentCommand& command);
    bool ApplyGuildLevelChanges(Connection& actor,const std::vector<GuildLevelUpdate>& updates);
    bool QueueCurrentGuildSight(Connection& owner);
    bool QueueClearedGuildSight(Connection& owner);
    bool HandleGuildTitleChangeCommand(Connection& client, const protocol::GuildTitleCommand& command);
    bool HandleGuildConnectTell(Connection& client,bool enabled);
    bool HandleGuildTodayMessageRead(Connection& client);
    bool HandleGuildInvitationCommand(Connection& client,const std::string& targetName);
    bool HandleGuildInvitationAnswer(Connection& client,std::uint8_t row,const std::uint8_t* data,std::size_t size);
    bool HandleGuildAllianceProposal(Connection& client,const protocol::GuildAllianceCommand& command);
    bool HandleGuildAllianceAnswer(Connection& client,std::uint8_t row,const std::uint8_t* data,std::size_t size);
    bool HandleCharacterCreation(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleRosterMutation(Connection& client, protocol::RosterMutation operation, std::uint32_t characterId);
    bool HandleWorldEntry(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool ApplyMovement(Connection& client, const protocol::MovementDelta& delta, bool endpoint, bool* skillRelocated);
    bool HandleMovement(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size,
                        bool endpoint);
    bool HandleNormalAttack(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandlePlayerNormalAttack(Connection& client, std::uint32_t targetId);
    bool HandlePlayerPhysicalSkill(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandlePairedPvpRequest(Connection& client, std::uint32_t targetId);
    bool HandlePairedPvpAnswer(Connection& client, std::uint8_t answer, std::uint32_t targetId);
    bool VisitPairedPvp(Connection& client);
    bool FinishPairedPvp(Connection& client,
        protocol::main_to_client::paired_pvp::Mode selfMode=protocol::main_to_client::paired_pvp::Mode::Lost,
        protocol::main_to_client::paired_pvp::Mode peerMode=protocol::main_to_client::paired_pvp::Mode::Won,
        protocol::main_to_client::paired_pvp::Mode nearbyMode=protocol::main_to_client::paired_pvp::Mode::NearbyEnded);
    bool QueuePairedPvpState(Connection& client, const CharacterProfile& profile, std::uint32_t actorId);
    bool BroadcastPairedPvp(Connection& owner, const CharacterProfile& profile,
                           const std::vector<std::uint8_t>& packet);
    bool CanHandlePlayerKillerDeath(const Connection& victim) const;
    bool DropPlayerKillerItem(Connection& victim);
    bool ApplyNeutralPlayerDeath(Connection& attacker, Connection& victim, std::uint32_t now);
    bool HandleActiveSkill(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleMageStoneShield(Connection& client, std::uint8_t index);
    bool HandleMageStrengthen(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandleMageAuraDefense(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandleMagePurge(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandleArcherPoison(Connection& client, const protocol::ActiveSkillRequest& request, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleRunSkill(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleKnightTaunt(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandleKnightDash(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandleKnightSacrifice(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandleKnightProtect(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandleArcherFatalChance(Connection& client);
    bool HandleWildSkill(Connection& client, std::uint8_t index);
    bool HandleKnightReinforceDefense(Connection& client, std::uint8_t index);
    bool HandleKnightBerserk(Connection& client, std::uint8_t index);
    bool HandleKnightChangeVitality(Connection& client, std::uint8_t index);
    bool HandleKnightShieldResilience(Connection& client, std::uint8_t index);
    bool HandleKnightChant(Connection& client, std::uint8_t index);
    bool AttachChant(Connection& client, protocol::StateMarkerType type, std::int32_t rank);
    bool RemoveChant(Connection& client, protocol::StateMarkerType type);
    bool ClearPartyChantOnDeparture(Connection& client, Party& party);
    bool HandleMageFire(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandleMageWideFire(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandleMageHealing(Connection& client,std::uint8_t index,std::uint8_t row,const std::uint8_t* data,std::size_t size);
    bool HandleEnchantWeapon(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandleHaste(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandleFrostBlast(Connection& client, const protocol::ActiveSkillRequest& request);
    bool ClearFreezeOnDamage(Connection& target);
    bool HandleProtectRange(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandleMagePlayerFire(Connection& client, const protocol::ActiveSkillRequest& request);
    bool HandleSkillPreparation(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleKnightShieldSmash(Connection& client, const protocol::ActiveSkillRequest& request);
    void ClearEntryProtection(Connection& client, std::uint32_t now);
    bool SupportsMonsterCombat(const Monster& monster, int attackerLevel,
                               const CMonsterDefinitions::Definition*& definition) const;
    static void FaceMonster(Connection& attacker, const Monster& target);
    bool ApplyMonsterAttack(Connection& attacker, Monster& target, const CMonsterDefinitions::Definition* definition,
                            std::uint32_t hpLoss, int contributionPercent = 0, bool fatal = false,
                            bool physical = true);
    bool HandleMonsterDefeat(Connection* attacker, Monster& monster,
                               const CMonsterDefinitions::Definition* definition, bool fatal);
    bool AwardMonsterExperience(Connection* attacker, const Monster& monster, int baseExperience,
                                MonsterExperienceOwner& dropOwner);
    std::int32_t AwardPartyMonsterExperience(Party& party, const Monster& monster, int baseExperience,
        std::uint32_t contribution, bool doubleFromEvent, Connection* attacker, bool& attackerQueued);
    bool VisitPartyCocoonGrowth(std::uint64_t partyId, const Monster& monster, Connection* attacker);
    bool GrantExperience(Connection& client, std::uint64_t award);
    bool IncreaseCharacterLevel(Connection& client);
    bool HandleChat(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleActionRelay(Connection& client, std::uint8_t opcode, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleDirectChat(Connection& client, const protocol::ChatMessage& message);
    bool QueueGuildChat(Connection& client, const protocol::ChatMessage& message, bool alliance);
    bool HandlePaidChatAnnouncement(Connection& client, const protocol::ChatMessage& message, bool global);
    bool HandlePartyInvitation(Connection& client, std::uint32_t targetId);
    bool HandlePartyAnswer(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool JoinParty(Connection& leader, Connection& applicant);
    bool LeaveParty(Connection& client, bool notifyClient = true);
    bool HandlePartyMemberRemoval(Connection& client, std::uint32_t targetId);
    void ClearPartyInvitations(Connection& client);
    bool QueuePartyMessage(Connection& client, std::uint8_t code);
    bool QueuePartyNameNotice(Connection& recipient, std::uint8_t code, const Connection& subject);
    bool QueuePartyRoster(Connection& recipient, const Party& party);
    bool QueuePartyChat(Connection& client, const protocol::ChatMessage& message);
    bool QueuePartyMemberHealth(Connection& client, std::uint32_t maximumHp);
    void RemoveGeneratedMonster(const Monster& monster);
    bool HandleBehead(Connection& client, const protocol::ActiveSkillRequest& request);
    bool QueuePartyMemberLevel(Connection& client);
    int MaximumPartyLevel(const Party& party);
    bool QueuePartyPacket(const Party& party, const std::uint8_t* packet, DWORD size,
                          const Connection* sender = nullptr);
    std::size_t CollectPartyMembers(const Party& party, std::array<protocol::PartyMember, protocol::maxPartyMembers>& rows);
    bool SchedulePartyTimer(std::uint64_t id);
    void OnPartyTimer(std::uint64_t id);
    bool HandleCharacterRestart(Connection& client, std::uint8_t row, std::uint8_t mode);
    bool HandleSavedDestinationEdit(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool CreateSavedDestination(Connection& client, std::string name);
    bool OfferSavedDestinationTravel(Connection& client, const SavedDestination& destination);
    bool QueueTravelOffer(Connection& client, const SavedDestination& destination);
    bool HandleTravelAcknowledgment(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    void HandleShortcutRequest(const Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool QueueExitPermission(Connection& client, std::uint8_t replyOpcode);
    bool QueueBulletin(Connection& client);
    bool QueueLoginAnswer(Connection& client, std::uint8_t answer);
    bool QueueRestoreResult(Connection& client, std::uint8_t outcome);
    bool QueueSkillSnapshot(Connection& client, const CharacterProfile& profile);
    bool QueueQuestSnapshot(Connection& client, CharacterProfile& profile);
    bool QueueLoadedCharacter(Connection& client);
    bool QueueLoadedEquipment(Connection& client);
    bool HandleEquipment(Connection& client, std::uint32_t itemId, bool putOn);
    bool HandleCocoonEquipment(Connection& client, protocol::InventoryItem& item, bool putOn);
    bool ApplyCocoonWear(Connection& client, std::uint8_t grade, std::uint8_t species, bool apply, bool loading = false);
    bool ApplyCocoonModifiers(Connection& client, const ItemModifier* modifiers, std::size_t count, bool apply, bool loading);
    bool HandleCocoonTransformation(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleCocoonSkill(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleCocoonShadowFang(Connection& client, const protocol::ShadowFangRequest& request, std::int32_t rageCost);
    bool HandleCocoonTempest(Connection& client, std::int32_t rageCost, std::uint32_t interval, bool announceFailure);
    bool HandleCocoonMonsterSkill(Connection& client, const protocol::ActiveSkillRequest& request,
                                 std::int32_t cost, std::uint32_t interval, bool announceFailure);
    bool EndCocoonTransformation(Connection& client);
    bool RecoverCocoonTransformation(Connection& client, std::uint32_t now);
    bool VisitCocoonGrowth(Connection& client, CocoonGrowthSource source);
    bool ApplyItemModifier(Connection& client, CharacterProfile& profile, const ItemModifier& modifier, bool apply,
                           bool loading = false);
    bool ApplyItemModifierMap(Connection& client, const ItemModifierMap& modifiers, bool apply);
    bool ApplyEnforcedWeaponOptions(Connection& client, std::uint32_t itemInfo, bool putOn);
    bool ApplyLoadedEnforcedOptions(Connection& client, CharacterProfile& profile);
    bool ApplyPrefixModifiers(Connection& client, const protocol::InventoryItem& item, bool apply);
    bool ApplyOrnamentModifiers(Connection& client, const protocol::InventoryItem& item, bool apply);
    bool HandleOrnamentEquipment(Connection& client, protocol::InventoryItem& item, bool putOn);
    bool HandleArmorEquipment(Connection& client, protocol::InventoryItem& item, bool putOn);
    bool UpdateArmorEquipment(Connection& client, protocol::InventoryItem& item, const ArmorDefinition& definition, bool putOn);
    bool UpdateWeaponEquipment(Connection& client, protocol::InventoryItem& item,
                              const CItemDefinitions::Weapon& definition, bool putOn);
    bool HandlePropertyAllocation(Connection& client, std::uint8_t property);
    bool HandleSkillProgression(Connection& client, std::uint8_t index, bool upgrade, bool automatic=false);
    bool HandleSpecialtyChange(Connection& client,std::uint8_t row,const std::uint8_t* data,std::size_t size);
    bool HandleRewardBoxRequest(Connection& client,std::uint8_t row,const std::uint8_t* data,std::size_t size,RewardBoxKind kind);
    bool HandleMoraRequest(Connection& client,std::uint8_t row,const std::uint8_t* data,std::size_t size);
    bool HandleClientEvent(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleDiceEvent(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleAppearanceEvent(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleSponsorEvent(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleEventExchange(Connection& client);
    void GrantEventReward(Connection& client, const GeneratedItemRequest& request, bool& queued);
    bool HandleSkillReset(Connection& client,bool bulk,std::uint8_t row,const std::uint8_t* data,std::size_t size);
    bool ApplySkillResetPassive(Connection& client,const SkillResetEvent& event);
    bool ApplySkillResetPlan(Connection& client,const SkillResetPlan& plan);
    bool QueueKnightPhysicalPassiveProperties(Connection& client, const PhysicalAttackStats& stats);
    bool QueueArcherPhysicalPassiveProperties(Connection& client, const PhysicalAttackStats& stats);
    bool HandleItemUse(Connection& client, std::uint32_t itemId);
    bool HandleItemDrop(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleItemDestruction(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleEquipmentOperation(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleWeaponEnhancement(Connection& client, const protocol::EquipmentOperation& request,
                                 const WeaponEnhancementPlan& plan);
    bool HandleItemTargetOperation(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleItemEnforceMix(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleTradeRequest(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleTradeAnswer(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleTradeOffers(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleTradeConfirmation(Connection& client);
    bool CancelTrade(Connection& client, bool explicitCancel);
    bool FinishTrade(const std::shared_ptr<PlayerTrade>& trade, std::uint8_t mode);
    bool TransferTradeOffers(Connection& source, Connection& destination);
    bool ValidateTradeOffers(const Connection& client) const;
    bool QueueTradeMessage(Connection& client, std::uint8_t code, bool control = false);
    bool HandlePrivateShopEdit(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool SetPrivateShopOpen(Connection& client, std::uint8_t mode);
    bool HandlePrivateShopQuery(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandlePrivateShopPurchase(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool QueuePrivateShopQuery(Connection& seller, Connection& viewer, std::uint8_t mode);
    bool QueuePrivateShopMessage(Connection& client, std::uint8_t code, bool control = false);
    bool TransferPrivateShopItem(Connection& source, Connection& recipient, std::uint32_t item, std::int32_t quantity);
    bool RecoverResting(Connection& client, std::uint32_t now);
    bool RecoverRunning(Connection& client);
    bool SetRunning(Connection& client, bool enabled);
    bool SpendRunMana(Connection& client, std::int32_t cost);
    bool SetResting(Connection& client, std::uint8_t mode);
    bool HandleQuestRequest(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool ProceedQuest(Connection& client, std::uint32_t key, bool linked = false);
    bool MeetsQuestCondition(const Connection& client, const QuestCondition& condition) const;
    bool ExecuteQuestAction(Connection& client, const QuestAction& action);
    bool SaveQuestFlag(Connection& client, std::uint32_t key, bool cleared);
    static std::uint32_t GeneralState(const Connection& client) noexcept;
    bool SetGeneralState(Connection& client, std::uint32_t mask, bool enabled);
    bool RecoverGeneralState(Connection& client, std::uint32_t now);
    bool HandleNpcInteraction(Connection& client, std::uint32_t actorId, bool quote);
    bool HandleNpcAction(Connection& client, std::uint32_t actorId);
    bool ActivateNpcScenario(Connection& client, const ServiceActor& actor);
    bool ActivateNpcSeal(Connection& client, const ServiceActor& actor);
    void PublishNpcSeal(const ServiceActor& actor, bool active);
    void PublishNpcScenario(const ServiceActor& actor, bool active);
    void VisitNpcScenarios();
    void VisitSealEvents(std::uint32_t now);
    void PublishSealMapState(int map, std::uint8_t state, std::uint8_t notice);
    void PublishSealStageActors(bool central, std::uint32_t bits, bool add);
    bool HandleNpcBuy(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleNpcSale(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    int InsertOwnedItem(Connection& client, protocol::InventoryItem item, std::uint8_t reason, bool& outputReady, bool generatedCurrency = false, std::uint32_t* insertedItemId = nullptr, bool allowCarriedGeneral = false);
    bool ChangeOwnedItem(Connection& client, std::uint32_t itemId, std::int32_t change, std::uint8_t reason, bool allowCarriedGeneral = false);
    bool ConsumeOwnedItem(Connection& client, std::uint32_t itemId, std::uint32_t amount, std::uint8_t reason);
    bool HandleStatRespec(Connection& client);
    bool ApplyStatRespecEffect(Connection& client, const StatRespecEffect& effect, bool apply);
    bool HandleGroundItemPickup(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool QueueStorageSnapshot(Connection& client);
    bool HandleStorageTransfer(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size,
                               bool withdrawal);
    bool DepositStorageItems(Connection& client, std::uint8_t row, const std::uint8_t* data,
                             std::size_t size, std::uint8_t count);
    bool WithdrawStorageItems(Connection& client, std::uint8_t row, const std::uint8_t* data, std::uint8_t count);
    bool ReturnToCharacterSelection(Connection& client, std::uint8_t message);
    bool RefreshCharacterRoster(Connection& client);
    void RequestSavedDestinations(Connection& client);
    std::uint32_t AllocateWorldId();
    bool RegisterCharacterIdentity(Connection& client);
    bool QueueWorldScene(Connection& client);
    bool QueueVisibleScene(Connection& client);
    bool QueueMapState(Connection& client);
    bool BroadcastPlayerSightPacket(Connection& owner, const std::uint8_t* packet, DWORD size,
                                    std::uint32_t x, std::uint32_t y);
    void BroadcastPlayerRemoval(std::uint32_t id, std::uint32_t x, std::uint32_t y);
    bool QueueMovementScene(Connection& client, std::uint32_t oldX, std::uint32_t oldY,
                            const protocol::MovementDelta& delta, bool endpoint, bool skillRelocation = false);
    bool QueueVisibleServiceActor(Connection& recipient, std::uint32_t actorId);
    bool QueueVisibleMonster(Connection& recipient, std::uint32_t monsterId);
    bool QueueVisibleGroundItem(Connection& recipient, std::uint32_t sceneId);
    bool QueueVisibleSceneObject(Connection& recipient, SceneResident resident);
    bool QueueSceneObjectRemoved(Connection& recipient, SceneResident resident);
    bool ScheduleMonsterGeneration();
    void OnMonsterGeneration(std::uint64_t generation);
    bool ScheduleMonsterRecovery();
    void OnMonsterRecovery(std::uint64_t generation);
    bool ScheduleMonsterAi(DWORD delay);
    void OnMonsterAiTimer(std::uint64_t generation);
    void UpdateMonsterAi(Monster& monster);
    bool ExecuteMonsterAi4Skill(Monster& monster, Connection& victim, std::uint32_t now);
    bool ExecuteMonsterAi3Skill(Monster& monster, std::uint32_t now);
    void MoveRoamingMonster(Monster& monster, const CMonsterDefinitions::Definition& definition,
                            std::uint32_t now);
    void MoveChasingMonster(Monster& monster, const CharacterProperties& target,
                             const CMonsterDefinitions::Definition& definition, std::uint32_t now);
    bool CanMonsterTraverse(const Monster& monster, MonsterPoint point, MonsterCollision collision) const noexcept;
    bool MoveMonsterAndBroadcast(Monster& monster, MonsterPoint delta,
                                 protocol::main_to_client::monster_movement::Mode mode, bool stopped);
    static bool IsNormalMonsterTarget(const Connection& client);
    void SelectMonsterTarget(Monster& monster, std::uint32_t worldId);
    static void ClearMonsterTarget(Monster& monster);
    void SwingMonsterMelee(Monster& monster, Connection& victim, const CMonsterDefinitions::Definition& definition,
                           std::uint32_t now, std::int64_t dx, std::int64_t dy);
    bool RecordMonsterHostility(Monster& monster, std::uint32_t worldId, std::uint32_t damage);
    bool SpawnMonster(const CMonsterDefinitions::Area& area, int x, int y);
    bool SpawnSealBoss(bool* placed = nullptr);
    CSealBossSummons::SpawnResult SpawnSealSummonedMonster(Monster& boss, int index, std::int32_t x, std::int32_t y);
    void VisitSealBossSummons(Monster& boss);
    void VisitEggLifecycle(Monster& monster, std::uint32_t now);
    void VisitEggSummons(Monster& parent);
    CSealBossSummons::SpawnResult SpawnEggChild(Monster& parent, int index, std::int32_t x, std::int32_t y);
    bool ExecuteSealBossAreaSkill(Monster& boss, Connection* target, int skill, std::uint8_t rank, bool pulse = false);
    void BroadcastWorldSightPacket(std::uint32_t x, std::uint32_t y, const std::uint8_t* packet, DWORD size);
    void DropMonsterItems(const Monster& monster, const CMonsterDefinitions::Definition& definition,
                          const MonsterExperienceOwner& owner);
    void PlaceMonsterDrop(const Monster& monster, protocol::InventoryItem item, GroundItemOwner owner);
    bool DistributePartyGroundItem(Connection& picker, Party& party, const GroundItem& ground);
    enum class GroundItemTimer { Expiry, ReleaseOwnership };
    bool ScheduleGroundItemTimer(std::uint32_t sceneId, GroundItemTimer timer);
    void OnGroundItemTimer(std::uint32_t sceneId, std::uint64_t generation, GroundItemTimer timer,
                           std::uint64_t placementSequence);
    void RetireGroundItem(const GroundItem& ground, bool expired = false);
    bool QueueNearbyPlayer(Connection& recipient, const Connection& subject);
    void RemoveFromWorld(Connection& client);
    std::shared_ptr<Connection> FindWorldCharacter(std::uint32_t worldId) const;
    std::shared_ptr<Connection> FindRegisteredCharacter(std::uint32_t worldId) const;
    void RequestFriendRoster(const Connection& client);
    bool HandleFriendRequest(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleMentoringRequest(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    void UpdateMentoringPresence(Connection& client, bool online);
    void UpdateMentoringLevel(Connection& client);
    bool QueueFriendPresence(Connection& client);
    bool AddFriendByName(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool CompleteFriendAdd(Connection& client, const protocol::FriendRecord& entry, bool online);
    std::shared_ptr<Connection> FindLoadedCharacter(std::uint32_t characterId) const;
    std::shared_ptr<Connection> FindLoadedCharacterByName(const char* name) const;
    void RequestMailboxList(Connection& client);
    bool HandleMailboxRequest(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool SendMailboxDraft(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool SendPlainDraft(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size,
                        const protocol::MailSendDraft& draft);
    bool SendAttachmentDraft(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size,
                             const protocol::MailSendDraft& draft);
    bool QueueMailDraft(Connection& client, const std::string& recipient, const protocol::MailSendDraft& draft,
                        const protocol::MailSendAttachment& item);
    void DeliverMailboxSendResult(const DbMailboxReply& reply);
    bool CompleteMailboxSend(Connection& client, const protocol::MailSendResult& result);
    bool SettleMailboxSend(Connection& client, const protocol::MailSendResult& result, std::uint8_t& outcome);
    bool HandleMailboxClaimRequest(Connection& client, const protocol::MailboxReference& mail);
    bool QueueMailboxNotice(Connection& client, std::uint8_t status, std::uint32_t mailId);
    void DeliverMailboxList(Connection& client, const DbMailboxReply& reply);
    void DeliverMailboxReadReply(Connection& client, const DbMailboxReply& reply);
    void DeliverMailboxClaimReply(const DbMailboxReply& reply);
    bool DeliverOwnedMailboxClaim(Connection& client, const protocol::MailboxReference& reservation,
                                 const DbMailboxReply& reply);
    bool DeliverMailboxProceeds(Connection& client, protocol::MailboxReference& mail, const DbMailboxReply& reply);
    bool RejectMailboxClaimAtCapacity(Connection& client, const protocol::MailboxReference& mail);
    void SaveEnteredCharacter(Connection& client);
    void AttachStateMarker(const Connection& client, protocol::StateMarkerType type, std::uint32_t remaining);
    bool RemoveStateMarkers(Connection& client, bool removeMovementBuff = false, bool removePaidBuffs = false);
    bool RemovePaidDeathBuffs(Connection& client);
    bool AttachPaidDeathBuff(Connection& client, protocol::StateMarkerType type, std::uint32_t remaining);
    bool HandlePaidDeathBuffPurchase(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool RemoveMovementBuff12(Connection& client, CharacterProfile& character, std::int32_t magnitude);
    bool RemoveAttackBuff(Connection& client, CharacterProfile& character, protocol::StateMarkerType type, std::int32_t magnitude);
    bool RemoveRestBuff(Connection& client, CharacterProfile& character, protocol::StateMarkerType type);
    bool RemoveRestBuffs(Connection& client);
    bool AttachGroupTwoBuff(Connection& client, protocol::StateMarkerType type, std::uint32_t durationMs, std::int32_t magnitude);
    bool ApplyGroupTwoBuff(Connection& client, protocol::StateMarkerType type, std::int32_t magnitude, bool apply, std::int32_t secondaryMagnitude = 0);
    bool RemoveGroupTwoBuff(Connection& client, protocol::StateMarkerType type);
    bool ConsumeProtection58(Connection& client);
    bool RemoveGroupTwoBuffs(Connection& client);
    bool VisitStateMarkers(Connection& client);
    bool HandlePlayerRename(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool HandleGuildRename(Connection& client, std::uint8_t row, const std::uint8_t* data, std::size_t size);
    bool AttachEpochCooldown(Connection& client, CharacterProfile& character, protocol::StateMarkerType type);
    bool QueuePlayerRenameNotice(Connection& client, protocol::main_to_client::playerRename::Result result, const std::string& name);
    bool RemovePlayerRenameCooldown(Connection& client, CharacterProfile& character, std::uint32_t expiry);
    bool RemoveExtendedStateMarker(Connection& client, CharacterProfile& character, protocol::StateMarkerType type, std::uint32_t expiry);
    bool ActivateLoadedStateMarkers(Connection& client, CharacterProfile& character);
    void SaveStateMarkers(const Connection& client);
    void SavePlayerEvents(const Connection& client);
    void ReleaseCharacter(Connection& client);
    bool CloseSession(Connection& client, CClientHandshake::CloseReason closeReason, std::uint8_t logoutReason);
    void LogoutClient(Connection& client, std::uint8_t reason = protocol::logout_reason::connectionClosed,
                      bool notifyPartyDeparture = true);
    void BroadcastCharacterPacket(const std::uint8_t* packet, DWORD size);
    bool QueueOutput(Connection& client, const std::uint8_t* bytes, DWORD size, bool encode = false);
    bool Send(Connection& client);
    void CloseClient(Connection& client, bool abortive);
    void Retire(Connection& client, bool abortive = true);

    CIOCompletionPort& port_;
    CLog& log_;
    const CMainConfig& config_;
    CAuthPeer& auth_;
    CDatabasePeer& database_;
    const CWorldMaps& maps_;
    const CItemDefinitions& itemDefinitions_;
    const CServiceActors& serviceActors_;
    const CSkillDefinitions& skillDefinitions_;
    const CMonsterDefinitions& monsterDefinitions_;
    const CItemGroups& itemGroups_;
    const CQuestDefinitions* quests_;
    const TickSource tickSource_;
    CWorldPopulation world_;
    CServerRandom random_;
    CMonsterGenerator monsterGenerator_;
    std::uint64_t monsterGeneration_ = 0;
    std::uint64_t groundGeneration_ = 0;
    std::uint64_t groundPlacementSequence_ = 0;
    std::uint64_t recoveryGeneration_ = 0;
    std::unique_ptr<CIOCompletionTimer> recoveryTimer_;
    std::atomic<int> protocolSeed_{0};
    std::atomic<std::uint32_t> currencyChange_{0};
    std::uint32_t serverStarted_ = 0;

    CIOWaitLoop* waitLoop_ = nullptr;
    mutable std::mutex mutex_;
    std::condition_variable drained_;
    SOCKET socket_ = INVALID_SOCKET;
    WSAEVENT acceptEvent_ = WSA_INVALID_EVENT;
    std::unordered_map<std::uint32_t, std::shared_ptr<Connection>> clients_;
    CPlayerRegistry playerRegistry_;
    std::uint32_t nextPairedPvpId_ = 0; //4E1FFC, incremented under listener mutex, DWORD wrap.
    GuildRegistry guildRegistry_; // Serialized by mutex_; online links are session IDs.
    std::unordered_map<std::uint32_t,GuildTrial> guildTrials_;
    std::map<std::uint32_t, std::uint32_t> npcScenarioDeadlines_;
    std::array<CSealEvent, 256> sealEvents_{};
    std::map<std::uint32_t, std::uint32_t> sealActorStates_;
    std::uint8_t npcSealMask_ = 0;
    std::shared_ptr<CSealBossSummons> retiredSealBoss_;
    std::unordered_map<std::uint32_t, std::uint32_t> loadedCharacterSessions_;
    std::map<std::string, std::uint32_t, std::less<>> loadedCharacterNames_;
    std::unordered_map<std::uint32_t, std::uint32_t> worldCharacterSessions_;
    std::unordered_map<std::uint64_t, Party> parties_;
    struct PendingMailboxClaim {
        std::uint32_t characterId;
        std::uint32_t worldId;
        protocol::MailboxReference mail;
    };
    std::unordered_map<std::uint32_t, PendingMailboxClaim> mailboxClaims_;
    struct PendingMailSend {
        std::uint32_t worldId;
        std::string recipientName;
        std::uint8_t category;
        protocol::MailSendAttachment item;
    };
    std::unordered_map<std::uint32_t, std::deque<PendingMailSend>> mailboxSends_;
    std::array<std::uint32_t, 256> recentMailSendIds_{};
    std::size_t nextMailSendId_ = 0;
    std::uint32_t nextSessionId_ = 0;
    std::uint64_t nextAcceptanceOrder_ = 0;
    std::uint32_t nextWorldId_ = 0;
    std::uint64_t nextPartyId_ = 0;
    bool sessionsEnabled_ = false;
    int admittedClients_ = 0;
    unsigned peakConnections_ = 0;
};

} // namespace mainsvrt
