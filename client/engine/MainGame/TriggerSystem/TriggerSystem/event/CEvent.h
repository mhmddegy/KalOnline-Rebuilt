
#ifndef _CEVENT_H_
#define _CEVENT_H_

#include "..\Common\CKalScript.h"
#include "CRtti.h"

namespace TriggerSystem
{
	enum
	{
		RTTI_EVENT_TIMER = 0,  //@ 타이머 ( 시간 경과 )
		
	};

    /**
     *	트리거 이벤트의 기본을 정의 한다.
     *	
     * \date 2009-01-29
     * \developer oen 
     */
    class CEvent
        : public CKalScript, public CRtti, public TSmartObject<CEvent>
    {
    public:
		
        /// 시작 처리
        virtual void start() {}
        /// 끝 처리
        virtual void end() {}
        /// 이벤트를 실행 시켜야 하는지 체크한다.
        virtual bool isEvent() = 0;
    };

    typedef TSmartPointer<CEvent> CSmartEvent;

    #include "CEvent.inl"

} //end namespace

#endif