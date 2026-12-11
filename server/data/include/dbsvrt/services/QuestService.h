#pragma once

#include "dbsvrt/database/Database.h"

namespace dbsvrt { namespace services {

class QuestService {
public:
    explicit QuestService(database::CDB& db);

    bool InsertQuestFlag(int playerId, int quest, int flag, int clear);
    bool UpdateQuestFlag(int playerId, int quest, int flag, int clear);

private:
    database::CDB& db_;
};

} } // namespace dbsvrt::services
