
#include "stdafx.h"
#include "Condition\CSequenceEndCondition.h"

using namespace TriggerSystem;

void CSequenceEndCondition::set(lisp::var param)
{

}

bool CSequenceEndCondition::isCondition()
{
    return m_bEnd;
}

void CSequenceEndCondition::start()
{
    m_bEnd = false;
}

void CSequenceEndCondition::end()
{
    m_bEnd = true;
}
