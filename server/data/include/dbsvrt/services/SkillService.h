#pragma once

#include "dbsvrt/database/Database.h"

#include <functional>

namespace dbsvrt { namespace services {

class SkillService {
public:
    enum class AuditStage { Skill, Points };
    using Audit = std::function<void(AuditStage)>;

    explicit SkillService(database::CDB& db);

    bool InsertSkill(int playerId, int skillIndex, int skillPoint, const Audit& audit = {});
    bool SkillUp(int playerId, int skillIndex, int skillLevel, int skillPoint, const Audit& audit = {});
    bool SkillRedistribute(int playerId, int skillIndex, int skillLevel, int skillPoint, const Audit& audit = {});

private:
    database::CDB& db_;
};

} } // namespace dbsvrt::services
