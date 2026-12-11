
#include "stdafx.h"
#include "Action\CPropertyObjectAction.h"

#ifdef _SOCKET_TEST
#   include "..\..\..\gamedata\GameCharacter.h"
#endif

using namespace TriggerSystem;

void CPropertyObjectAction::set(lisp::var param)
{
    m_nObjectType = (int)param.pop();
    m_nObjectID = (int)param.pop();
    m_nProperty = (int)param.pop();
}

bool CPropertyObjectAction::excuteAction()
{

    return false;
}