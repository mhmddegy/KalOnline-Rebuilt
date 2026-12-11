#pragma once

#include "dbsvrt/database/Database.h"

namespace dbsvrt { namespace services {

class BuffService {
public:
    explicit BuffService(database::CDB& db);

    bool SaveBuffRemain(int playerId, int type, int remain, int updateType);

private:
    database::CDB& db_;
};

} } // namespace dbsvrt::services
