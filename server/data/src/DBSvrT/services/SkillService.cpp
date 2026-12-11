#include "dbsvrt/services/SkillService.h"

namespace dbsvrt { namespace services {

SkillService::SkillService(database::CDB& db)
    : db_(db)
{
}

bool SkillService::InsertSkill(int playerId, int skillIndex, int skillPoint, const Audit& audit)
{
    // Original0x4142E1: this operation owns its statement through both audits.
    database::CDB operation;
    const bool inserted = operation.Execute("INSERT INTO Skill VALUES ( %d, %d, 1)", playerId, skillIndex);
    if (audit) audit(AuditStage::Skill);
    operation.Reset();
    const bool updated = operation.Execute("UPDATE Player SET [SUPoint] = %d WHERE [PID] = %d", skillPoint, playerId);
    if (audit) audit(AuditStage::Points);
    return inserted && updated;
}

bool SkillService::SkillUp(int playerId, int skillIndex, int skillLevel, int skillPoint, const Audit& audit)
{
    // Original0x4143B1: independent from item/PID workers on this socket.
    database::CDB operation;
    (void)skillLevel;
    const bool updatedSkill = operation.Execute(
        "UPDATE Skill SET [Level] = [Level] + 1 WHERE [PID] = %d AND [Index] = %d",
        playerId,
        skillIndex);

    if (audit) audit(AuditStage::Skill);
    bool updatedPlayer = true;
    if (skillIndex != 11) {
        operation.Reset();
        updatedPlayer = operation.Execute("UPDATE Player SET [SUPoint] = %d WHERE [PID] = %d", skillPoint, playerId);
        if (audit) audit(AuditStage::Points);
    }

    return updatedSkill && updatedPlayer;
}

bool SkillService::SkillRedistribute(int playerId, int skillIndex, int skillLevel, int skillPoint, const Audit& audit)
{
    // Original0x415091: keep one local statement through both synchronous audits.
    database::CDB operation;
    bool updatedSkill = false;
    if (skillLevel) {
        updatedSkill = operation.Execute(
            "UPDATE Skill SET [Level] = %d WHERE [PID] = %d AND [Index] = %d",
            skillLevel,
            playerId,
            skillIndex);
    } else {
        updatedSkill = operation.Execute("DELETE Skill WHERE [PID] = %d AND [Index] = %d", playerId, skillIndex);
    }

    if (audit) audit(AuditStage::Skill);
    operation.Reset();
    const bool updatedPlayer = operation.Execute("UPDATE Player SET [SUPoint] = %d WHERE [PID] = %d", skillPoint, playerId);
    if (audit) audit(AuditStage::Points);
    return updatedSkill && updatedPlayer;
}

} } // namespace dbsvrt::services
