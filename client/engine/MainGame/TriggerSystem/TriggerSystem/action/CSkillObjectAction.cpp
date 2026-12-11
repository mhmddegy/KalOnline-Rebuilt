
#include "stdafx.h"
#include "Action\CSkillObjectAction.h"

#ifdef _SOCKET_TEST
#   include "..\..\..\gamedata\GameCharacter.h"
#endif

using namespace TriggerSystem;

void CSkillObjectAction::set(lisp::var param)
{
    m_nObjectType = (int)param.pop();
    m_nObjectID = (int)param.pop();
    m_nSkillIndex = (int)param.pop();
    m_nTargetID = (int)param.pop();
}

bool CSkillObjectAction::excuteAction()
{

    return false;
}