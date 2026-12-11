
#include "stdafx.h"
#include "CTrigger.h"
#include "Event\CTimerEvent.h"
#include "Condition\CSvrCondition.h"
#include "Condition\CSequenceEndCondition.h"
#include "Action\CTextAction.h"
#include "Action\CCreateObjectAction.h"
#include "Action\CSkillObjectAction.h"
#include "Action\CMoveObjectAction.h"
#include "Action\CPropertyObjectAction.h"
#include "Action\CDeleteObjectAction.h"

using namespace TriggerSystem;

CTrigger::CTrigger()
{    
    init();
}

CTrigger::~CTrigger()
{    
    destroy();
}

//-------------------------------------------------------------------------------------------------
//  생성소멸 관련 함수
//-------------------------------------------------------------------------------------------------

void CTrigger::init()
{
    m_unID = 0;
}

void CTrigger::destroy()
{
    m_event.clear();
    m_condition.clear();
    m_action.clear();
}

//-------------------------------------------------------------------------------------------------
// 정보 입력 함수
//-------------------------------------------------------------------------------------------------

void CTrigger::set(lisp::var param)
{
    int nType = 0;

    for ( ; param.consp() ; )
    {
        lisp::var list = param.pop();
        LPCSTR attribute = list.pop();

        if (stricmp(attribute, "event") == 0)
        {
            // 내부적으로 여러개의 이벤트를 입력 한다.
            for ( ; list.consp() ; )
            {
                lisp::var list2 = list.pop();

                // 타입을 가장 먼저 읽는다.
                if ( ( nType = (int)list2.pop() ) >= 0 )
                {
                    CEvent* pPtr = createEvent(nType);

                    if (pPtr)
                        pPtr->set(list2);
                }
            }
        }
        else if (stricmp(attribute, "condition") == 0)
        {
            for ( ; list.consp() ; )
            {
                lisp::var list2 = list.pop();

                if ( ( nType = (int)list2.pop() ) >= 0 )
                {
                    CCondition* pPtr = createCondition(nType);

                    if (pPtr)
                        pPtr->set(list2);
                }
            }
        }
        else if (stricmp(attribute, "action") == 0)
        {
            for ( ; list.consp() ; )
            {
                lisp::var list2 = list.pop();

                if ( ( nType = (int)list2.pop() ) >= 0 )
                {
                    CAction* pPtr = createAction(nType);

                    if (pPtr)
                        pPtr->set(list2);
                }
            }
        }
    }
}

//-------------------------------------------------------------------------------------------------
// 요소 생성 함수
//-------------------------------------------------------------------------------------------------

CEvent* CTrigger::createEvent(unsigned int unType)
{
    switch (unType)
    {
    case RTTI_EVENT_TIMER:
        return insertEvent(new CTimeEvent);


    }

    return NULL;
}

CCondition* CTrigger::createCondition(unsigned int unType)
{
    switch (unType)
    {
    case RTTI_CONDITION_SVR:
        return insertCondition(new CSvrCondition);
    case RTTI_CONDITION_SEQUENCE_END:
        return insertCondition(new CSequenceEndCondition);

    }

    return NULL;
}

CAction* CTrigger::createAction(unsigned int unType)
{
    switch (unType)
    {
    case RTTI_ACTION_TEXT:
        return insertAction(new CTextAction);
    case RTTI_ACTION_CREATE_OBJECT:
        return insertAction(new CCreateObjectAction);
    case RTTI_ACTION_SKILL_OBJECT:
        return insertAction(new CSkillObjectAction);
    case RTTI_ACTION_MOVE_OBJECT:
        return insertAction(new CMoveObjectAction);
    case RTTI_ACTION_PROPERTY_OBJECT:
        return insertAction(new CPropertyObjectAction);
    case RTTI_ACTION_DELETE_OBJECT:
        return insertAction(new CDeleteObjectAction);
    }

    return NULL;
}

//-------------------------------------------------------------------------------------------------
// 실행 관련 함수
//-------------------------------------------------------------------------------------------------

bool CTrigger::isEvent()
{
    // 모든 조건을 검사한다.
    for (TYPE_EVENTS::iterator it = m_event.begin(); it != m_event.end(); ++it)
    {
        if ( !(*it)->isEvent() )
            return false;
    }

    return true;
}

bool CTrigger::isCondition()
{
    // 모든 조건을 검사한다.    
    for (TYPE_CONDITIONS::iterator it = m_condition.begin(); it != m_condition.end(); ++it)
    {
        if ( !(*it)->isCondition() )
            return false;
    }

    return true;
}

bool CTrigger::excuteAction()
{
    // 실행 할 액션이 있을 때 true, 없을 때 false
    bool bAction = false;

    // 모든 액션들을 순차적으로 실행 한다.    
    for (TYPE_ACTIONS::iterator it = m_action.begin(); it != m_action.end(); ++it)
    {        
        if (it->second.m_bExcute)
        {
            it->second.m_bExcute = it->second.m_action->excuteAction();
            // 하나라도 true 가 있다면 true 로 설정
            bAction = true;
        }
    }

    // false 를 리턴하면 트리거 매니저에서 트리거가 삭제 된다. ( 관리가 해제 된다. )
    return bAction;
}

void CTrigger::preUpdate()
{
    // 모든 요소들에게 시작을 알린다.
    for (TYPE_EVENTS::iterator it = m_event.begin(); it != m_event.end(); ++it)
        (*it)->start();
    for (TYPE_CONDITIONS::iterator it = m_condition.begin(); it != m_condition.end(); ++it)
        (*it)->start();
    for (TYPE_ACTIONS::iterator it = m_action.begin(); it != m_action.end(); ++it)
    {
        // 현재 모든 액션들을 활성화 시킨다.
        it->second.m_bExcute = true;
        it->second.m_action->start();
    }
}

bool CTrigger::update()
{
	if ( isEvent() && isCondition() )
	{
		if ( !excuteAction() )
			return false;
	}

	return true;
}

void CTrigger::postUpdate()
{
    // 모든 요소들에게 종료를 알린다.
    for (TYPE_EVENTS::iterator it = m_event.begin(); it != m_event.end(); ++it)
        (*it)->end();
    for (TYPE_CONDITIONS::iterator it = m_condition.begin(); it != m_condition.end(); ++it)
        (*it)->end();
    for (TYPE_ACTIONS::iterator it = m_action.begin(); it != m_action.end(); ++it)
    {
        // 현재 모든 액션들을 비 활성화 시킨다.
        it->second.m_action->end();
    }

	// 특수하게 종료 후 처리되는 요소들이 있으므로
	// 한번더 업데이트 로직을 처리한다.
	update();
}

//-------------------------------------------------------------------------------------------------
// 요소 관리 함수
//-------------------------------------------------------------------------------------------------

CEvent* CTrigger::insertEvent(CEvent* pEvent)
{
    if (pEvent != NULL)
        m_event.push_back(pEvent);

    return pEvent;
}

CCondition* CTrigger::insertCondition(CCondition* pCondition)
{
    if (pCondition != NULL)
        m_condition.push_back(pCondition);

    return pCondition;
}

CAction* CTrigger::insertAction(CAction* pAction)
{
    if (pAction != NULL)
    {
        ACTION_INFO ai;
        ai.m_action = pAction;
        ai.m_bExcute = true;
        m_action.insert( std::make_pair( m_action.size(), ai ) );
    }

    return pAction;
}

CEvent* CTrigger::getEvent(unsigned int nIndex)
{
    if (m_event.size() > nIndex)
        return m_event[nIndex];

    return NULL;
}

CCondition* CTrigger::getCondition(unsigned int nIndex)
{
    if (m_condition.size() > nIndex)
        return m_condition[nIndex];

    return NULL;
}

CAction* CTrigger::getAction(unsigned int nIndex)
{
    TYPE_ACTIONS::iterator it = m_action.find(nIndex);

    if ( it != m_action.end() )
    {
        return it->second.m_action;
    }

    return NULL;
}