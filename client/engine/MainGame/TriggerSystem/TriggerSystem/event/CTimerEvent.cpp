
#include "stdafx.h"
#include "Event\CTimerEvent.h"

using namespace TriggerSystem;

void CTimeEvent::set(lisp::var param)
{
    m_unStartTime = 0;
    m_unTime = (int)param.pop();    
}

bool CTimeEvent::isEvent()
{
    if ( GetTickCount() > (m_unTime + m_unStartTime) )
    {
        return true;
    }

	return false;
}

void CTimeEvent::start()
{
    m_unStartTime = GetTickCount();
}

void CTimeEvent::end()
{

}