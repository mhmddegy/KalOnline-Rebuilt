
#include "stdafx.h"
#include "Sequence\CSequence.h"

using namespace SequenceSystem;
using namespace TriggerSystem;

CSequence::CSequence()
{
    m_nID = -1;
}

CSequence::~CSequence()
{
    m_trigger.clear();
}

//-------------------------------------------------------------------------------------
// 트리거 관리
//-------------------------------------------------------------------------------------

void CSequence::insertTrigger(CTrigger* pTrigger)
{
    m_trigger.push_back(pTrigger);
}

unsigned int CSequence::getSizeTrigger()
{
    return (unsigned int)m_trigger.size();
}

CTrigger* CSequence::getTrigger(int nIndex)
{
    if (m_trigger.size() < (size_t)nIndex)
        return NULL;

    return m_trigger[nIndex];
}