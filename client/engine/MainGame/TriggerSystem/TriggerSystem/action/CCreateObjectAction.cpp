
#include "stdafx.h"
#include "Action\CCreateObjectAction.h"

#ifdef _SOCKET_TEST
#   include "..\..\..\gamedata\GameCharacter.h"
#endif

using namespace TriggerSystem;

void CCreateObjectAction::set(lisp::var param)
{
    m_nObjectType = (int)param.pop();
    m_nObjectIndex = (int)param.pop();
    m_nObjectID = (int)param.pop();
    m_Position.nX = (int)param.pop();
    m_Position.nY = (int)param.pop();
    m_Position.nZ = (int)param.pop();
    m_Position.nDir = (int)param.pop();
}

bool CCreateObjectAction::excuteAction()
{

    return false;
}