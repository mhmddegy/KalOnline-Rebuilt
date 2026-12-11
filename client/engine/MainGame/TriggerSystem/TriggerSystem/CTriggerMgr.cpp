
#include "stdafx.h"
#include "CTriggerMgr.h"

using namespace TriggerSystem;

CTriggerMgr::CTriggerMgr()
{
    init();
}

CTriggerMgr::~CTriggerMgr()
{
    destrty();
}

//-------------------------------------------------------------------------------------------------
//  생성소멸 관련 함수
//-------------------------------------------------------------------------------------------------

void CTriggerMgr::init()
{
    m_pRanGen = new CRandomMersenne( (int)time(0) );
    m_trigger.clear();
    m_excuteTrigger.clear();
}

void CTriggerMgr::destrty()
{
    m_trigger.clear();
    m_excuteTrigger.clear();
    SAFE_DELETE(m_pRanGen);
}

//-------------------------------------------------------------------------------------------------
// 단위 트리거 관리
//-------------------------------------------------------------------------------------------------

CTrigger* CTriggerMgr::createTrigger(int nTriggerNum)
{
    CTrigger* pTrigger = new CTrigger;

    if (pTrigger)
    {
        m_trigger.push_back(pTrigger);
    }

    return pTrigger;
}

unsigned int CTriggerMgr::registerTrigger(CTrigger* pTrigger)
{
    if (pTrigger)
    {
        unsigned int unID = _generateID();
        pTrigger->setID(unID);
        // 트리거가 등록 될 때 start 함수를 호출 시작 처리를 하도록 한다.
        pTrigger->preUpdate();
        m_excuteTrigger.insert( std::make_pair(unID, pTrigger) );
        return unID;
    }
    
    return 0;
}

bool CTriggerMgr::removeTrigger(unsigned int unID)
{
    if (unID)
    {        
        TYPE_EXCUTETRIGGERS::iterator it = m_excuteTrigger.find(unID);

        if ( it != m_excuteTrigger.end() )
        {
			_removeTrigger(it);
            return true;
        }
    }

    return false;
}

//-------------------------------------------------------------------------------------------------
// 실행 관련
//-------------------------------------------------------------------------------------------------

void CTriggerMgr::update()
{
    for ( TYPE_EXCUTETRIGGERS::iterator it = m_excuteTrigger.begin(); it != m_excuteTrigger.end(); )
    {
		// 업데이트가 종료되면 자동으로 활성 트리거에서 제거 된다.
		if ( !it->second->update() )
		{
			_removeTrigger(it);
			continue;
		}

        ++it;
    }
}

//-------------------------------------------------------------------------------------------------
// 기타
//-------------------------------------------------------------------------------------------------

unsigned int CTriggerMgr::_generateID()
{
    // 32 비트 난수를 생성 한다.
    return m_pRanGen->BRandom();
}

void CTriggerMgr::_removeTrigger(TYPE_EXCUTETRIGGERS::iterator& it)
{
	// 트리거가 제거 될 때 end 함수를 호출 끝처리를 하도록 한다.
	it->second->postUpdate();
	it = m_excuteTrigger.erase(it);
}