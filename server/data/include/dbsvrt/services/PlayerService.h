#pragma once

#include "dbsvrt/database/Database.h"
#include "dbsvrt/compat/Types.h"

#include <functional>

namespace dbsvrt { namespace services {

struct AllPropertyUpdate {
    int playerId = 0;
    int level = 0;
    int specialty = 0;
    int contribute = 0;
    i64 exp = 0;
    int guildRole = 0;
    int strength = 0;
    int health = 0;
    int intelligence = 0;
    int wisdom = 0;
    int dexterity = 0;
    int curHp = 0;
    int curMp = 0;
    int puPoint = 0;
    int suPoint = 0;
    int killed = 0;
    int map = 0;
    int x = 0;
    int y = 0;
    int z = 0;
    int rage = 0;
    int levelChanged = 0;
};

class PlayerService {
public:
    using SpecialtyAudit = std::function<void()>;

    explicit PlayerService(database::CDB& db);

    bool SaveAllProperty(const AllPropertyUpdate& update);
    bool SaveSpecialty(int playerId, int specialty, const SpecialtyAudit& audit = {});
    bool SaveRevivalPoint(int playerId, int revivalId);
    bool UpdateProperty(int playerId, int propertyType, int value);

private:
    database::CDB& db_;
};

} } // namespace dbsvrt::services
