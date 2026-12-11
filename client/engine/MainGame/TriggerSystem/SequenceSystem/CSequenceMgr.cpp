
#include "stdafx.h"
#include "CSequenceMgr.h"
#include "Sequence\CKalEventSequence.h"
#include "Condition\CSvrCondition.h"

using namespace SequenceSystem;
using namespace TriggerSystem;

CSequenceMgr::~CSequenceMgr()
{
    m_sequence.clear();
}

//-------------------------------------------------------------------------------------
// 시퀀스 관리
//-------------------------------------------------------------------------------------

CSequence* CSequenceMgr::createSequence(int nSequenceNum)
{
    // 현재는 칼스크립트만 지원 한다.
    CSequence* pSequence = new CKalEventSequence;

    if (pSequence)
    {
        pSequence->setID(nSequenceNum);
        insertSequence(pSequence);
    }

    return pSequence;
}

int CSequenceMgr::insertSequence(CSequence* pSequence)
{
    if (pSequence)
    {
        int nID = pSequence->getID();
        m_sequence.insert( std::make_pair(nID, pSequence) );
        return nID;
    }

    return -1;
}

bool CSequenceMgr::deleteSequence(int nIndex)
{
    TYPE_SEQUENCES::iterator it = m_sequence.find(nIndex);

    if ( it != m_sequence.end() )
    {
        m_sequence.erase(it);
        return true;
    }

    return false;
}

//-------------------------------------------------------------------------------------
// 시퀀스 제어
//-------------------------------------------------------------------------------------

bool CSequenceMgr::excuteSequence(int nIndex)
{
    TYPE_SEQUENCES::iterator it = m_sequence.find(nIndex);

    if ( it != m_sequence.end() )
    {
        // 시퀀스를 실행 한다.
        it->second->excute();
        return true;
    }

    return false;
}

bool CSequenceMgr::removeSequence(int nIndex)
{
    TYPE_SEQUENCES::iterator it = m_sequence.find(nIndex);

    if ( it != m_sequence.end() )
    {
        // 시퀀스를 종료 한다.
        it->second->stop();
        return true;
    }

    return false;
}

CSequence* CSequenceMgr::getSequence(int nIndex)
{
    if (nIndex >= 0)
    {
        TYPE_SEQUENCES::iterator it = m_sequence.find(nIndex);

        if ( it != m_sequence.end() )
            return it->second;
    }

    return NULL;
}

void CSequenceMgr::setSequence(int nIndex, int nTriggerIndex, int nConditionIndex, bool bOnOff)
{
    CSequence* pSequence = getSequence(nIndex);

    if (pSequence)
    {
        CTrigger* pTrigger = pSequence->getTrigger(nTriggerIndex);

        if (pTrigger)
        {
            CCondition* pCondition = pTrigger->getCondition(nConditionIndex);

            // 서버 조건 타입 일때만 설정 할 수 있다.
            if (pCondition && pCondition->type() == RTTI_CONDITION_SVR)
                ( (CSvrCondition*)pCondition )->setCondition(bOnOff);
        }
    }
}

//-------------------------------------------------------------------------------------
// 기타
//-------------------------------------------------------------------------------------

void CSequenceMgr::update()
{
    // 현재 시퀀스가 프레임 단위로 하는 일은 없지만
    // 향후 필요시 사용 한다.

}