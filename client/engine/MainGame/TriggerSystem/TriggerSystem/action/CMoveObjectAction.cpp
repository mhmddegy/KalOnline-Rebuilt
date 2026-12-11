
#include "stdafx.h"
#include "Action\CMoveObjectAction.h"

#ifdef _SOCKET_TEST
#   include "..\..\..\gamedata\GameCharacter.h"
#endif

using namespace TriggerSystem;

void CMoveObjectAction::set(lisp::var param)
{
    m_nObjectType = (int)param.pop();
    m_nObjectID = (int)param.pop();
    m_FromPos.nX = (int)param.pop();
    m_FromPos.nY = (int)param.pop();
    m_FromPos.nZ = (int)param.pop();
    m_ToPos.nX = (int)param.pop();
    m_ToPos.nY = (int)param.pop();
    m_ToPos.nZ = (int)param.pop();
    m_ToPos.nDir = (int)param.pop();
    m_nSpeed = (int)param.pop();
}

bool CMoveObjectAction::excuteAction()
{

    return false;
}