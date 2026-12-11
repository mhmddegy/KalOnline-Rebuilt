#include "mainsvrt/world/MonsterAi4.h"
#include "mainsvrt/protocol/MonsterAi4Packets.h"

bool RunMonsterAi4Tests()
{
    using namespace mainsvrt;
    CMonsterAi4Skill skill;
    skill.Enable(monster_ai4::lightningSkill, 1);
    skill.Select(100);
    if (skill.Advance(100, 100, 1000) != CMonsterAi4Skill::Step::Prepare ||
        skill.Advance(1099, 100, 1000) != CMonsterAi4Skill::Step::Wait ||
        skill.Advance(1100, 100, 1000) != CMonsterAi4Skill::Step::Ready ||
        skill.Advance(1101, 100, 1000) != CMonsterAi4Skill::Step::Execute) return false;
    skill.Finish(1101, 0);
    if (skill.Advance(1200, 2501, 1000) != CMonsterAi4Skill::Step::Wait ||
        skill.Advance(2501, 2501, 1000) != CMonsterAi4Skill::Step::Ready ||
        skill.Advance(2502, 2501, 1000) != CMonsterAi4Skill::Step::Execute) return false;
    unsigned draws = 0;
    const auto draw = [&] { ++draws; return 25u; };
    if (RollMonsterAi4LightningPower(1, 16, draw) != 10 || draws != 0 ||
        RollMonsterAi4LightningPower(200, 400, draw) != 175 || draws != 1) return false;
    auto lowDraw = [] { return 0u; };
    auto highDraw = [] { return 23u; };
    if (RollMonsterAi4SparkPower(1, 16, 1, lowDraw) != 13 ||
        RollMonsterAi4SparkPower(1, 16, 1, highDraw) != 36) return false;
    const auto capDraw = [] { return 100u; };
    if (RollMonsterAi4SparkPower(500, 2000, 1, capDraw) != 400) return false;
    if (RollMonsterAi4SparkPower(1, 100, -100, draw) != -1489 || draws != 1) return false;
    CMonsterAi4Skill physical;
    physical.Enable(monster_ai4::physical37, 1);
    physical.Select(100);
    if (physical.Index() != 37 || physical.Rank() != 1 ||
        physical.Advance(100, 100, 0) != CMonsterAi4Skill::Step::Prepare ||
        physical.Advance(101, 100, 0) != CMonsterAi4Skill::Step::Ready ||
        physical.Advance(102, 100, 0) != CMonsterAi4Skill::Step::Execute) return false;
    physical.Finish(102, 0);
    if (physical.Advance(103, 102, 0) != CMonsterAi4Skill::Step::Ready ||
        physical.Advance(104, 102, 0) != CMonsterAi4Skill::Step::Execute) return false;
    CMonsterAi4Skill spark;
    spark.Enable(monster_ai4::sparkSkill, 3);
    if (spark.Index() != 30 || spark.Rank() != 3) return false;
    const auto physicalFrame = protocol::EncodeMonsterAi4SkillResult(37, 22, 20, 0, 0);
    if (physicalFrame[3] != 37 || physicalFrame[13] != 10 || physicalFrame[14] || physicalFrame[15]) return false;
    const auto frame = protocol::EncodeMonsterAi4SkillResult(29, 22, 20, 0, 0);
    const auto sparkFrame = protocol::EncodeMonsterAi4SkillResult(30, 22, 20, 0, 0);
    return frame[0] == 19 && frame[2] == 63 && frame[3] == 29 && frame[4] == 22 &&
        frame[8] == 20 && frame[12] == 1 && frame[13] == 10 && frame[14] == 0 && frame[15] == 0 &&
        sparkFrame[3] == 30 && sparkFrame[13] == 5 && sparkFrame[14] == 0 && sparkFrame[15] == 0;
}
