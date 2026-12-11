
#ifndef _CDELETEOBJECTACTION_H_
#define _CDELETEOBJECTACTION_H_

#include "CAction.h"

namespace TriggerSystem
{

    /**
     *	오브젝트 제거 액션
     *	
     * \date 2009-01-29
     * \developer oen 
     */
    class CDeleteObjectAction
        : public CAction
    {
    public:
        virtual void set(lisp::var param);
        virtual bool excuteAction();
        virtual unsigned int type();

    private:

        int m_nObjectType;      //@ 오브젝트 타입
        int m_nObjectID;        //@ 오브젝트 ID
    };

    #include "CDeleteObjectAction.inl"


} //end namespace

#endif