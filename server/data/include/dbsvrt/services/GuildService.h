#pragma once

#include "dbsvrt/database/Database.h"

namespace dbsvrt { namespace services {

class GuildService {
public:
    explicit GuildService(database::CDB& db);

    bool GuildAllianceCreate(int allianceId, int date);
    bool GuildAllianceJoin(int allianceId, int guildId, int slot);
    bool GuildAllianceDelete(int allianceId);
    bool GuildCastleSetTax(int castleId, int tax);
    bool GetSecedeDate(int playerId, int* secedeDate);
    bool DeleteSecedeRecord(int playerId);
    bool GuildSameNameCount(const char* guildName, int* count);
    bool GuildCreate(int guildId, const char* guildName);
    bool GuildConflux(int guildId, int playerId);
    bool GuildSeceder(int playerId, int secedeDate);
    bool GuildAppointment(int playerId, int guildClass, int date);
    bool GuildDissolution(int guildId, int secedeDate);
    bool GuildTitleChange(int guildId, int guildClass, const char* title);
    bool GuildTodayMessageChange(int guildId, const char* message);
    static bool GuildAddExp(database::CDB& db, int guildId, int exp);
    bool GuildSetExp(int guildId, int exp);
    bool GuildSetRankPermissions(int guildId, int subLeaderAble, int centurionAble, int tenAble, int regularAble, int tempAble);
    bool GuildAllianceSetDate(int allianceId, int date);
    bool GuildWarInsert(int guildId1, int guildId2, int guildId3);
    bool GuildWarClear();
    bool GuildCastleSetGuild(int castleId, int guildId);
    bool GuildCastleSetTaxRate(int castleId, int taxRate);
    bool GuildCastleSetGateLimit(int castleId, int gateLimit);

private:
    database::CDB& db_;
};

} } // namespace dbsvrt::services
