
#ifndef _CMOVEOBJECTACTION_H_
#define _CMOVEOBJECTACTION_H_

#include "CAction.h"

namespace TriggerSystem
{

    /**
     *	오브젝트 이동 액션
     *	
     * \date 2009-01-29
     * \developer oen 
     */
    class CMoveObjectAction
        : public CAction
    {
    public:
        virtual void set(lisp::var param);
        virtual bool excuteAction();
        virtual unsigned int type();

    private:

        int m_nObjectType;          //@ 오브젝트 타입
        int m_nObjectID;            //@ 오브젝트 ID
        POSITION m_FromPos;         //@ 시작 위치
        POSITION m_ToPos;           //@ 끝 위치
        int m_nSpeed;               //@ 이동 속도
    };

    #include "CMoveObjectAction.inl"


} //end namespace

#endif