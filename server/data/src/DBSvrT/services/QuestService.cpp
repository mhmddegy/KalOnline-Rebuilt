#include "dbsvrt/services/QuestService.h"

namespace dbsvrt { namespace services {

QuestService::QuestService(database::CDB& db)
    : db_(db)
{
}

bool QuestService::InsertQuestFlag(int playerId, int quest, int flag, int clear)
{
    return db_.Execute(
        "INSERT INTO Quest ([PID], [Quest], [Flag], [Clear]) VALUES ( %d, %d, %d, %d)",
        playerId,
        quest,
        flag,
        clear);
}

bool QuestService::UpdateQuestFlag(int playerId, int quest, int flag, int clear)
{
    return db_.Execute(
        "UPDATE Quest SET [Flag] = %d, [Clear] = %d WHERE [PID] = %d AND [Quest] = %d",
        flag,
        clear,
        playerId,
        quest);
}

} } // namespace dbsvrt::services
