#include "dbsvrt/services/PlayerService.h"

namespace dbsvrt { namespace services {

PlayerService::PlayerService(database::CDB& db)
    : db_(db)
{
}

bool PlayerService::SaveAllProperty(const AllPropertyUpdate& update)
{
    const bool saved = db_.Execute(
        "UPDATE Player SET [Level] = %d, [Specialty] = %d, [Contribute] = %d, [Exp] = %I64d, [GRole] = %d, [Strength] = %d, [Health] = %d, [Intelligence] = %d, [Wisdom] = %d, [Dexterity] = %d, [CurHP] = %d, [CurMP] = %d, [PUPoint] = %d, [SUPoint] = %d, [Killed] = %d, [Map] = %d, [X] = %d, [Y] = %d, [Z] = %d, [Rage] = %d WHERE [PID] = %d",
        update.level,
        update.specialty,
        update.contribute,
        update.exp,
        update.guildRole,
        update.strength,
        update.health,
        update.intelligence,
        update.wisdom,
        update.dexterity,
        update.curHp,
        update.curMp,
        update.puPoint,
        update.suPoint,
        update.killed,
        update.map,
        update.x,
        update.y,
        update.z,
        update.rage,
        update.playerId);

    if (saved && update.levelChanged) {
        db_.Reset();
        db_.ExecuteNoData("UPDATE MLM SET [Level] = %d WHERE [RPID] = %d AND [Relation] <> %d", update.level, update.playerId, 0);
    }

    return saved;
}

bool PlayerService::SaveSpecialty(int playerId, int specialty, const SpecialtyAudit& audit)
{
    // Original0x414741: the local statement remains owned until after audit17.
    database::CDB operation;
    const bool saved = operation.Execute("UPDATE Player SET [Specialty] = [Specialty] | %d WHERE [PID] = %d", specialty, playerId);
    if (audit) audit();
    return saved;
}

bool PlayerService::SaveRevivalPoint(int playerId, int revivalId)
{
    return db_.ExecuteNoData("UPDATE Player SET [RevivalId] = %d WHERE [PID] = %d", revivalId, playerId);
}

bool PlayerService::UpdateProperty(int playerId, int propertyType, int value)
{
    switch (propertyType) {
    case 0:
        return db_.Execute("UPDATE Player SET [Strength] = %d WHERE [PID] = %d", value, playerId);
    case 1:
        return db_.Execute("UPDATE Player SET [Health] = %d WHERE [PID] = %d", value, playerId);
    case 2:
        return db_.Execute("UPDATE Player SET [Intelligence] = %d WHERE [PID] = %d", value, playerId);
    case 3:
        return db_.Execute("UPDATE Player SET [Wisdom] = %d WHERE [PID] = %d", value, playerId);
    case 4:
        return db_.Execute("UPDATE Player SET [Dexterity] = %d WHERE [PID] = %d", value, playerId);
    case 23:
        return db_.Execute("UPDATE Player SET [PUPoint] = %d WHERE [PID] = %d", value, playerId);
    case 24:
        return db_.Execute("UPDATE Player SET [SUPoint] = %d WHERE [PID] = %d", value, playerId);
    case 30:
        return db_.Execute("UPDATE Player SET [Contribute] = %d WHERE [PID] = %d", value, playerId);
    default:
        return false;
    }
}

} } // namespace dbsvrt::services
