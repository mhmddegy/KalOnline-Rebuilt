
#ifndef _CPROPERTYOBJECTACTION_H_
#define _CPROPERTYOBJECTACTION_H_

#include "CAction.h"

namespace TriggerSystem
{

    /**
     *	오브젝트 속성 설정
     *	
     * \date 2009-01-29
     * \developer oen 
     */
    class CPropertyObjectAction
        : public CAction
    {
    public:
        virtual void set(lisp::var param);
        virtual bool excuteAction();
        virtual unsigned int type();

    private:

        int m_nObjectType;      //@ 오브젝트 타입
        int m_nObjectID;        //@ 오브젝트 ID
        int m_nProperty;        //@ 오브젝트 속성 상수
    };

    #include "CPropertyObjectAction.inl"


} //end namespace

#endif