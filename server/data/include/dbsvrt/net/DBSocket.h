#pragma once

#include "dbsvrt/database/Database.h"
#include "dbsvrt/net/IOSocket.h"
#include "dbsvrt/protocol/Packet.h"
#include "dbsvrt/services/BuffService.h"
#include "dbsvrt/services/FriendService.h"
#include "dbsvrt/services/GuildService.h"
#include "dbsvrt/services/ItemService.h"
#include "dbsvrt/services/MailAttachmentService.h"
#include "dbsvrt/services/MailSendService.h"
#include "dbsvrt/services/PlayerService.h"
#include "dbsvrt/services/QuestService.h"
#include "dbsvrt/services/SkillService.h"
#include "dbsvrt/system/Logger.h"

namespace dbsvrt { namespace net {

class CSocket : public CIOSocket {
    friend class CSyncPacket;
    friend class CCmdPacket;

public:
    explicit CSocket(system::Logger& logger);
    CSocket(system::Logger& logger, in_addr address);

    void Process(const protocol::DBPACKET* packet, std::size_t packetSize);
    void DelPlayer(int playerId, int accountId, int requestId);
    void LoadPlayer(int playerId, int loadGuildId, int accountId, int requestId, int guildDetailFlag);
    void SaveAllProperty(const void* payload, std::size_t payloadSize);
    void DeleteItem(int itemId, int logId1, int logValue1, int logValue2, int logType, int logValue3, int logValue4, int logId2);
    void PutOnItem(int itemId);
    void PutOffItem(int itemId);
    void InsertItem(int itemId, int index, int prefix, int info, int number, int maxEnd, int setGem, int playerId, int logType);
    void UpdateItemPID(int itemId, int oldPlayerId, int newPlayerId, int index, int number, int logType);
    void UpdateItemNum(int itemId, int playerId, int index, int number, int logType);
    void InsertSkill(int playerId, int skillIndex, int skillPoint);
    void SkillUp(int playerId, int skillIndex, int skillLevel, int skillPoint);
    void PutInStorage(int itemId, int playerId, int accountId, int updateType, int number);
    void PutOutStorage(int itemId, int playerId, int updateType, int number);
    void InsertQuestFlag(int playerId, int quest, int flag, int clear);
    void UpdateQuestFlag(int playerId, int quest, int flag, int clear);
    void SaveSpecialty(int playerId, int specialty);
    void UpdateProperty(int playerId, int propertyType, const void* payload, std::size_t payloadSize);
    void UpdateItemXValue(int itemId, int playerId, int propertyType, int xValue, int clearInfoFlag);
    void UpdateItemCurEnd(int itemId, int playerId, int curEnd);
    void UpdateItemPrefix(int itemId, int playerId, int newPrefix, int clearInfoFlag);
    void UpdateTransformItem(int itemId, int playerId, int exp, int level, int levelUp);
    void UpdateItemInfo(int itemId, int playerId, int info, int setFlag, const void* payload, std::size_t payloadSize);
    void UpdateItemUpgrade(int itemId, int playerId, int valueType, int value);
    void ProcessFriend(int mode, int playerId, const void* payload, std::size_t payloadSize);
    void MailUpdate(int playerId, int mode, const void* payload, std::size_t payloadSize);
    void Login(int requestId, int accountId);
    void NewPlayer(const void* payload, std::size_t payloadSize);
    void InitCodepage(int codepage);
    void SaveRevivalPt(int playerId, int revivalId);
    void EventSave(int playerId, int count, const void* payload, std::size_t payloadSize);
    void CheckEventPlayerName(int requestId, int eventCode, const void* payload, std::size_t payloadSize);
    void GuildCreateSecedeCheck(int playerId, int count, const void* payload, std::size_t payloadSize);
    void GuildSecedeCheck(int playerId, int targetPlayerId, int guildId);
    void GuildSameNameCheck(int playerId, const char* guildName);
    void GuildCreate(int guildId, const char* guildName);
    void GuildConflux(int guildId, int playerId);
    void GuildSecederDelete(int playerId);
    void GuildAppointment(int playerId, int guildClass, int date);
    void GuildTitleChange(int guildId, int guildClass, const char* title);
    void GuildTodayMessageChange(int guildId, const char* message);
    void GuildAddExp(int guildId, int playerId, int exp);
    void GuildSetRankPermissions(int guildId, int subLeaderAble, int centurionAble, int tenAble, int regularAble, int tempAble);
    void CheckNewPlayer(int requestId, int resultContext, int accountId, const char* classText, const char* name);
    void LoadPlayerByName(int requestId, int resultContext, int accountId, const char* name, const char* displayName);
    void CreatePlayer(int requestId, int accountId, const void* payload, std::size_t payloadSize);
    void InsertPKBulletin(const char* guildName, const char* catchName, const char* assassinName);
    void LoadPKBulletin();
    void LoadGuildCastle();
    void WarInit();
    void GuildSetExp(const char* guildName, int exp);
    void GuildAllianceSetDate(int allianceId, int date);
    void GuildWarInsert(int guildId1, int guildId2, int guildId3);
    void GuildWarClear();
    void GuildCastleSetTaxRate(int castleId, int taxRate);
    void GuildCastleSetGuild(int castleId, int guildId);
    void GuildCastleSetGateLimit(int castleId, int gateLimit);
    void ProcessMLM(int mode, int playerId, const void* payload, std::size_t payloadSize);
    void ProcessShortcut(int mode, int playerId, const void* payload, std::size_t payloadSize);
    void CheckGuildStandard(int requestId, int guildId, int standardHighBits);
    void UpdateGuildStandard(int requestId, int guildId, int standard);
    void LoadTeleport(int requestId, int playerId);
    void ProcessTeleport(int playerId, int mode, const char* locName, const void* payload, std::size_t payloadSize);
    void ChangePlayerName(int requestId, int playerId, const char* oldName, const char* newName);
    void ChangeGuildName(int requestId, int guildId, const char* oldName, const char* newName);
    void InsertStatistics(int knight, int mage, int archer, int totalUser, int fishTrap, int privateShop, int currency);
    void UpdatePlayerFaceHair(int playerId, int face, int hair);
    void NoopCDBCommand(int value1, int value2, int value3);
    void LoadEventPID(int playerId, int requestId);
    void UpdateEventPID(int playerId, int eventId);
    int RestoreDeletedPlayer(int accountId, int playerId);
    void RestoreRestUserItem(int playerId);
    void SkillRedistribute(int playerId, int skillIndex, int skillLevel, int skillPoint);
    void GuildAllianceCreate(int allianceId, int date);
    void GuildAllianceJoin(int allianceId, int guildId, int slot);
    void SaveBuffRemain(int playerId, int type, int remain, int updateType);
    void GuildAllianceDelete(int allianceId);
    void GuildCastleSetTax(int castleId, int tax);

protected:
    void OnCreate() override;
    void OnRead(CIOBuffer& buffer) override;
    void OnClose() override;
    void LogErr(const char* format, ...) override;

private:
    static u8 SynchronousKey(const protocol::DBPACKET* packet);
    void ProcessStorageStackTransfer(const protocol::DBPACKET& first, const protocol::DBPACKET& second);
    void LogStorageStackFrame(const protocol::StorageStackFrame& frame);
    void GuildDissolution(int guildId, int secedeDate);
    void GuildSeceder(int playerId, int secedeDate);
    void WriteOriginalPacket(u8 opcode, const char* format, ...);
    void LogDb(int group, int action, int playerId, int targetId, int itemId, int value1, int value2, int value3, int value4);
    void LogPacket(int type, int size, const char* buffer);

    database::CDB db_;
    system::Logger& logger_;
    services::BuffService buffService_;
    services::FriendService friendService_;
    services::GuildService guildService_;
    services::PlayerService playerService_;
    services::ItemService itemService_;
    services::MailAttachmentService mailAttachments_;
    services::MailSendService mailSend_;
    services::QuestService questService_;
    services::SkillService skillService_;
    in_addr address_;
    int codepage_;

    static int s_lastInsertedItemId_;
};

} } // namespace dbsvrt::net
