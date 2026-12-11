
#ifndef _CCREATEOBJECTACTION_H_
#define _CCREATEOBJECTACTION_H_

#include "CAction.h"

namespace TriggerSystem
{

    /**
     *	오브젝트 생성 액션
     *	
     * \date 2009-01-29
     * \developer oen 
     */
    class CCreateObjectAction
        : public CAction
    {
    public:
        virtual void set(lisp::var param);
        virtual bool excuteAction();
        virtual unsigned int type();

    private:

        int m_nObjectType;      //@ 오브젝트 타입
        int m_nObjectIndex;     //@ 오브젝트 인덱스
        int m_nObjectID;        //@ 오브젝트 ID ( 고유 값 )
        POSITION m_Position;    //@ 생성 위치
    };

    #include "CCreateObjectAction.inl"


} //end namespace

#endif