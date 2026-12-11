#include "dbsvrt/services/GuildService.h"

#include <cstring>

namespace dbsvrt { namespace services {

GuildService::GuildService(database::CDB& db)
    : db_(db)
{
}

bool GuildService::GuildAllianceCreate(int allianceId, int date)
{
    const bool updated = db_.Execute("UPDATE Guild SET AID=%d WHERE GID=%d", allianceId, allianceId);
    const bool inserted = db_.Execute("INSERT INTO GuildAlliance VALUES (%d,0,0,0,0,0,0,0,%d)", allianceId, date);
    return updated && inserted;
}

bool GuildService::GuildAllianceJoin(int allianceId, int guildId, int slot)
{
    db_.Execute("UPDATE Guild SET AID=%d WHERE GID=%d", allianceId, guildId);

    switch (slot) {
    case 1:
        return db_.Execute("UPDATE GuildAlliance SET GID2=%d WHERE GID1=%d", guildId, allianceId);
    case 2:
        return db_.Execute("UPDATE GuildAlliance SET GID3=%d WHERE GID1=%d", guildId, allianceId);
    case 3:
        return db_.Execute("UPDATE GuildAlliance SET GID4=%d WHERE GID1=%d", guildId, allianceId);
    case 4:
        return db_.Execute("UPDATE GuildAlliance SET GID5=%d WHERE GID1=%d", guildId, allianceId);
    case 5:
        return db_.Execute("UPDATE GuildAlliance SET GID6=%d WHERE GID1=%d", guildId, allianceId);
    case 6:
        return db_.Execute("UPDATE GuildAlliance SET GID7=%d WHERE GID1=%d", guildId, allianceId);
    case 7:
        return db_.Execute("UPDATE GuildAlliance SET GID8=%d WHERE GID1=%d", guildId, allianceId);
    default:
        return false;
    }
}

bool GuildService::GuildAllianceDelete(int allianceId)
{
    const bool deleted = db_.ExecuteNoData("DELETE FROM GuildAlliance WHERE GID1=%d", allianceId);
    const bool updated = db_.Execute("UPDATE Guild SET AID=0 WHERE AID=%d", allianceId);
    return deleted && updated;
}

bool GuildService::GuildCastleSetTax(int castleId, int tax)
{
    return db_.Execute("UPDATE GuildCastle SET [Tax] = %d WHERE [CID] = %d", tax, castleId);
}

bool GuildService::GetSecedeDate(int playerId, int* secedeDate)
{
    if (secedeDate == nullptr) return false;
    *secedeDate = 0;
    db_.Reset();
    if (!db_.Execute("SELECT Date FROM GuildMember WHERE GID=0 AND PID=%d", playerId) || !db_.Fetch()) {
        return false;
    }
    *secedeDate = db_.GetInteger(1);
    return true;
}

bool GuildService::DeleteSecedeRecord(int playerId)
{
    return db_.Execute("DELETE FROM GuildMember WHERE PID=%d", playerId);
}

bool GuildService::GuildSameNameCount(const char* guildName, int* count)
{
    if (count == nullptr || guildName == nullptr) return false;
    *count = 0;
    // Original 41796E constructs an operation-local CDB. Bind the name as
    // data so SQL punctuation cannot change the intended lookup.
    database::CDB operationDb;
    const auto length = std::strlen(guildName);
    SQLLEN indicator = SQL_NTS;
    operationDb.BindParam(1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR,
                          length ? static_cast<SQLULEN>(length) : 1, 0,
                          const_cast<char*>(guildName), static_cast<SQLLEN>(length + 1), &indicator);
    if (!operationDb.Execute("SELECT COUNT(*) FROM Guild WHERE Name=?") || !operationDb.Fetch()) {
        *count = 2;
        return false;
    }
    *count = operationDb.GetInteger(1);
    return true;
}

bool GuildService::GuildCreate(int guildId, const char* guildName)
{
    static const char* kInsertGuildSql =
        "INSERT INTO Guild VALUES (%d,?,0,0,'','"
        "\xB1\xBA\xC1\xD6','\xBA\xCE\xB1\xBA\xC1\xD6','\xB9\xE9\xBA\xCE\xC0\xE5','"
        "\xBD\xCA\xBA\xCE\xC0\xE5','\xC1\xA4\xBD\xC4\xB1\xB8\xBC\xBA\xBF\xF8','"
        "\xC0\xD3\xBD\xC3\xB1\xB8\xBC\xBA\xBF\xF8',%d,%d,%d,%d,%d,0)";

    if (!guildName) return false;
    // Original 417A21 owns one CDB for all three unconditional attempts.
    database::CDB operationDb;
    const auto length = std::strlen(guildName);
    SQLLEN indicator = SQL_NTS;
    operationDb.BindParam(1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR,
                          length ? static_cast<SQLULEN>(length) : 1, 0,
                          const_cast<char*>(guildName), static_cast<SQLLEN>(length + 1), &indicator);
    const bool guildInserted = operationDb.Execute(kInsertGuildSql, guildId, 3, 1, 1, 0, 0);
    operationDb.Reset();
    const bool memberInserted = operationDb.Execute("INSERT INTO GuildMember VALUES (%d,%d,%d,1,0)", guildId, guildId, 1);
    const bool playerUpdated = operationDb.Execute("UPDATE Player SET GID=%d WHERE PID=%d", guildId, guildId);
    return guildInserted && memberInserted && playerUpdated;
}

bool GuildService::GuildConflux(int guildId, int playerId)
{
    // F5 417AD1..417B1B keeps both unconditional attempts on one local CDB.
    database::CDB operationDb;
    const bool memberInserted = operationDb.Execute("INSERT INTO GuildMember VALUES (%d,%d,%d,1,0)", guildId, playerId, 6);
    const bool playerUpdated = operationDb.Execute("UPDATE Player SET GID=%d WHERE PID=%d", guildId, playerId);
    return memberInserted && playerUpdated;
}

bool GuildService::GuildSeceder(int playerId, int secedeDate)
{
    // F5 417BC1..417C05 borrows one operation-local CDB across both attempts.
    database::CDB operationDb;
    const bool memberUpdated = operationDb.Execute("UPDATE GuildMember SET GID=0, Date=%d WHERE PID=%d", secedeDate, playerId);
    const bool playerUpdated = operationDb.Execute("UPDATE Player SET GID=0 WHERE PID=%d", playerId);
    return memberUpdated && playerUpdated;
}

bool GuildService::GuildAppointment(int playerId, int guildClass, int date)
{
    // F5 417C41..417C74 owns a separate statement for this operation.
    database::CDB db;
    return db.Execute("UPDATE GuildMember SET Class=%d, Date=%d WHERE PID=%d", guildClass, date, playerId);
}

bool GuildService::GuildDissolution(int guildId, int secedeDate)
{
    const bool guildDeleted = db_.Execute("DELETE FROM Guild WHERE GID=%d", guildId);
    const bool memberUpdated = db_.Execute("UPDATE GuildMember SET GID=0, Date=%d WHERE GID=%d", secedeDate, guildId);
    const bool playerUpdated = db_.Execute("UPDATE Player SET GID=0 WHERE GID=%d", guildId);
    return guildDeleted && memberUpdated && playerUpdated;
}

bool GuildService::GuildTitleChange(int guildId, int guildClass, const char* title)
{
    constexpr const char* columns[] = {"Leader", "SubLeader", "Centurion", "Ten", "Regular", "Temp"};
    if (!title || guildClass < 1 || guildClass > 6) return false;

    database::CDB db;
    const auto length = std::strlen(title);
    SQLLEN indicator = SQL_NTS;
    db.BindParam(1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR,
                 length ? static_cast<SQLULEN>(length) : 1, 0,
                 const_cast<char*>(title), static_cast<SQLLEN>(length + 1), &indicator);
    return db.Execute("UPDATE Guild SET [%s]=? WHERE GID=%d", columns[guildClass - 1], guildId);
}

bool GuildService::GuildTodayMessageChange(int guildId, const char* message)
{
    if (!message) return false;
    // Original 417E50 owns a local CDB; bind the wire text as data so a quote
    // cannot change the command or affect another guild's rows.
    database::CDB db;
    const auto length = std::strlen(message);
    SQLLEN indicator = SQL_NTS;
    db.BindParam(1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR,
                 length ? static_cast<SQLULEN>(length) : 1, 0,
                 const_cast<char*>(message), static_cast<SQLLEN>(length + 1), &indicator);
    return db.Execute("UPDATE Guild SET TodayMessage=? WHERE GID=%d", guildId);
}

bool GuildService::GuildAddExp(database::CDB& db, int guildId, int exp)
{
    return db.Execute("UPDATE Guild SET Exp=Exp+%d WHERE GID=%d", exp, guildId);
}

bool GuildService::GuildSetExp(int guildId, int exp)
{
    return db_.Execute("UPDATE Guild SET Exp=%d WHERE GID=%d", exp, guildId);
}

bool GuildService::GuildSetRankPermissions(int guildId, int subLeaderAble, int centurionAble, int tenAble, int regularAble, int tempAble)
{
    return db_.Execute(
        "UPDATE Guild SET SubLeaderAble=%d, CenturionAble=%d, TenAble=%d, RegularAble=%d, TempAble=%d WHERE GID=%d",
        subLeaderAble,
        centurionAble,
        tenAble,
        regularAble,
        tempAble,
        guildId);
}

bool GuildService::GuildAllianceSetDate(int allianceId, int date)
{
    return db_.Execute("UPDATE GuildAlliance SET Date=%d WHERE GID1=%d", date, allianceId);
}

bool GuildService::GuildWarInsert(int guildId1, int guildId2, int guildId3)
{
    return db_.Execute("INSERT INTO GuildWar VALUES (%d,%d,%d)", guildId1, guildId2, guildId3);
}

bool GuildService::GuildWarClear()
{
    return db_.ExecuteNoData("DELETE FROM GuildWar");
}

bool GuildService::GuildCastleSetGuild(int castleId, int guildId)
{
    return db_.Execute("UPDATE GuildCastle SET GID=%d WHERE CID=%d", guildId, castleId);
}

bool GuildService::GuildCastleSetTaxRate(int castleId, int taxRate)
{
    return db_.Execute("UPDATE GuildCastle SET TaxRate=%d WHERE CID=%d", taxRate, castleId);
}

bool GuildService::GuildCastleSetGateLimit(int castleId, int gateLimit)
{
    return db_.Execute("UPDATE GuildCastle SET GateLimit=%d WHERE CID=%d", gateLimit, castleId);
}

} } // namespace dbsvrt::services
