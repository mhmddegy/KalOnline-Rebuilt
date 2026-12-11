#include "dbsvrt/services/FriendService.h"

namespace {

void BindFriendName(dbsvrt::database::CDB& db, const std::string& name, SQLLEN& length)
{
    const SQLULEN columnSize = name.empty() ? 1 : static_cast<SQLULEN>(name.size());
    db.BindParam(1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR, columnSize, 0,
                 const_cast<char*>(name.c_str()), static_cast<SQLLEN>(name.size() + 1), &length);
}

} // namespace

namespace dbsvrt { namespace services {

FriendService::FriendService(database::CDB& db)
    : db_(db)
{
}

bool FriendService::AddFriend(int playerId, int friendPlayerId, const std::string& friendName)
{
    SQLLEN nameLength = SQL_NTS;
    database::CDB db;
    BindFriendName(db, friendName, nameLength);
    return db.ExecuteNoData("INSERT INTO Friend VALUES ( %d, %d, ?)", playerId, friendPlayerId);
}

bool FriendService::DeleteFriend(int playerId, int friendPlayerId)
{
    db_.Reset();
    return db_.ExecuteNoData("DELETE Friend WHERE [PID] = %d AND [FPID] = %d", playerId, friendPlayerId);
}

int FriendService::FindActivePlayerIdByName(const std::string& name)
{
    SQLLEN nameLength = SQL_NTS;
    database::CDB db;
    BindFriendName(db, name, nameLength);
    if (db.Execute("SELECT [PID] FROM Player WHERE [Name] = ? AND [UID] <> 0") && db.Fetch()) {
        return db.GetInteger(1);
    }
    return 0;
}

std::vector<FriendEntry> FriendService::ListFriends(int playerId, int limit)
{
    std::vector<FriendEntry> entries;
    db_.Reset();
    if (db_.Execute("SELECT TOP %d [FPID], [FName] FROM Friend WHERE [PID] = %d", limit, playerId)) {
        while (db_.Fetch()) {
            FriendEntry entry = {};
            entry.playerId = db_.GetInteger(1);
            entry.name = db_.GetString(2);
            entries.push_back(entry);
        }
    }
    return entries;
}

} } // namespace dbsvrt::services
