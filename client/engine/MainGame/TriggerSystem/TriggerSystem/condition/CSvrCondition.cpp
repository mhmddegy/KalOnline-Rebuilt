
#include "stdafx.h"
#include "Condition\CSvrCondition.h"

using namespace TriggerSystem;

void CSvrCondition::set(lisp::var param)
{

#ifdef _SOCKET_TEST
    // 클라이언트 처리
    m_bOnOff = false;
#else
    // 서버 처리
    m_nSequenceIndex = (int)param.pop();
    m_nTriggerIndex = (int)param.pop();
    m_nConditionIndex = (int)param.pop();
    m_bOnOff = ( (int)param.pop() == 1 );
#endif

}

bool CSvrCondition::isCondition()
{
#ifndef _SOCKET_TEST
    // 서버는 시퀀스, 트리거, 컨디션 인덱스, OnOff 를 클라이언트에 날린다.

#endif

    return m_bOnOff;
}

void CSvrCondition::start()
{
#ifdef _SOCKET_TEST
    m_bOnOff = false;
#endif
}

void CSvrCondition::end()
{
    
}
