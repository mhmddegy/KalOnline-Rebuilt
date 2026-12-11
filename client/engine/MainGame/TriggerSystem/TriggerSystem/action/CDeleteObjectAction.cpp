
#include "stdafx.h"
#include "Action\CDeleteObjectAction.h"

#ifdef _SOCKET_TEST
#   include "..\..\..\gamedata\GameCharacter.h"
#endif

using namespace TriggerSystem;

void CDeleteObjectAction::set(lisp::var param)
{
    m_nObjectType = (int)param.pop();
    m_nObjectID = (int)param.pop();
}

bool CDeleteObjectAction::excuteAction()
{

    return false;
}