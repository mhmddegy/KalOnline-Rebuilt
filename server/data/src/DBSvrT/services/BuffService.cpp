#include "dbsvrt/services/BuffService.h"

namespace dbsvrt { namespace services {

BuffService::BuffService(database::CDB& db)
    : db_(db)
{
}

bool BuffService::SaveBuffRemain(int playerId, int type, int remain, int updateType)
{
    if (updateType == 0) {
        return db_.Execute("INSERT INTO BuffRemain VALUES( %d, %d, %d)", playerId, type, remain);
    }
    if (updateType == 1) {
        return db_.Execute("DELETE BuffRemain WHERE [PID] = %d AND [Type] = %d", playerId, type);
    }
    if (updateType == 2) {
        return db_.Execute("UPDATE BuffRemain SET [Remain] = %d WHERE [PID] = %d AND [Type] = %d", remain, playerId, type);
    }
    return true;
}

} } // namespace dbsvrt::services
