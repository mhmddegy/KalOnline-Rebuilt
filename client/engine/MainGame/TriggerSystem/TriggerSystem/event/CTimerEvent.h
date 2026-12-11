
#ifndef _CTIMEREVENT_H_
#define _CTIMEREVENT_H_

#include "CEvent.h"

namespace TriggerSystem
{

    /**
     *	시간 경과 이벤트
     *	
     * \date 2009-01-29
     * \developer oen 
     */
    class CTimeEvent
        : public CEvent
    {
    public:

        virtual void start();
        virtual void end();
        virtual void set(lisp::var param);
        virtual bool isEvent();
        virtual unsigned int type();

    private:
        unsigned int m_unTime;      //@ 경과 시간
        unsigned int m_unStartTime; //@ 시작 시간
    };

    #include "CTimerEvent.inl"

} //end namespace

#endif