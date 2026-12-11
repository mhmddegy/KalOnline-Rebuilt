#pragma once

#include "dbsvrt/database/Database.h"

#include <string>
#include <vector>

namespace dbsvrt { namespace services {

struct FriendEntry {
    int playerId;
    std::string name;
};

class FriendService {
public:
    explicit FriendService(database::CDB& db);

    bool AddFriend(int playerId, int friendPlayerId, const std::string& friendName);
    bool DeleteFriend(int playerId, int friendPlayerId);
    int FindActivePlayerIdByName(const std::string& name);
    std::vector<FriendEntry> ListFriends(int playerId, int limit);

private:
    database::CDB& db_;
};

} } // namespace dbsvrt::services
