#include "mainsvrt/world/MonsterAi3.h"

bool RunMonsterAi3Tests()
{
    using namespace mainsvrt;
    CMonsterAi3Runtime skill;
    skill.Enable(monster_ai3::area19, 1);
    unsigned draws = 0;
    const auto accept = [&] { ++draws; return 0u; };
    skill.Select(1000, accept);
    if (!skill.Active() || draws != 1 || skill.Rank() != 1) return false;
    if (skill.Advance(1000, 1000, 1000) != CMonsterAi3Runtime::Step::Prepare ||
        skill.Advance(1999, 1000, 1000) != CMonsterAi3Runtime::Step::Wait ||
        skill.Advance(2000, 1000, 1000) != CMonsterAi3Runtime::Step::Ready ||
        skill.Advance(2001, 1000, 1000) != CMonsterAi3Runtime::Step::Execute) return false;
    skill.Finish(2001, 0);
    skill.Select(11999, accept);
    if (skill.Active() || draws != 1) return false;
    // 18 is selected when its clock expires; since it is absent, no skill is admitted.
    skill.Select(12000, accept);
    if (skill.Active() || draws != 2) return false;
    skill.Select(19000, accept);
    if (!skill.Active() || draws != 3) return false;
    CMonsterAi3Runtime skill18;
    skill18.Enable(monster_ai3::area18, 2);
    unsigned roll = 0;
    const auto choose18 = [&] { return ++roll <= 2 ? 99u : 0u; };
    skill18.Select(1000, choose18);
    if (!skill18.Active() || skill18.Index() != 18 || skill18.Rank() != 2 || roll != 3) return false;
    CMonsterAi3Runtime skill20;
    skill20.Enable(monster_ai3::area20, 1);
    unsigned groundRoll = 0;
    skill20.Select(1000, [&] { return ++groundRoll == 1 ? 99u : 0u; });
    if (!skill20.Active() || skill20.Index() != 20 || groundRoll != 2) return false;
    // Each manager entry retains its own rank and cooldown. A selected but
    // cooling entry does not fall through to a lower-priority candidate.
    CMonsterAi3Runtime multi;
    multi.Enable(monster_ai3::direct17, 1);
    multi.Enable(monster_ai3::area18, 4);
    multi.Enable(monster_ai3::area19, 3);
    multi.Enable(monster_ai3::area20, 2);
    multi.Select(1000, accept);
    if (!multi.Active() || multi.Index() != 19 || multi.Rank() != 3) return false;
    multi.Finish(1000, 100000);
    multi.Select(12000, accept);
    if (!multi.Active() || multi.Index() != 18 || multi.Rank() != 4) return false;
    multi.Finish(12000, 0);
    multi.Select(19000, accept);
    if (multi.Active()) return false;
    multi.Select(23000, accept);
    if (!multi.Active() || multi.Index() != 18 || multi.Rank() != 4) return false;
    CMonsterAi3Runtime skill17;
    skill17.Enable(monster_ai3::direct17, 1);
    const auto reject = [] { return 99u; };
    skill17.Select(1000, reject);
    if (skill17.Active()) return false;
    skill17.Select(120999, reject);
    if (skill17.Active()) return false;
    skill17.Select(121000, [] { return 0u; });
    return skill17.Active() && skill17.Index() == 17 &&
        MonsterAi3AreaPower(1, 1, 1, 1) == 1 && MonsterAi3AreaPower(10, 25, 77, 100) == 139 &&
        MonsterAi3GroundPower(1, 1) == 4 && MonsterAi3GroundPower(10, 25) == 91;
}
