
#ifndef _CCONDITION_H_
#define _CCONDITION_H_

#include "..\Common\CKalScript.h"
#include "CRtti.h"

namespace TriggerSystem
{
    enum
    {
        RTTI_CONDITION_SVR              = 00,  //@ 서버 피드백 조건
        RTTI_CONDITION_SEQUENCE_END     = 01,  //@ 시퀀스 종료 조건

    };

    /**
     *	트리거 발생 조건의 기본을 정의 한다.
     *	
     * \date 2009-01-29
     * \developer oen 
     */
    class CCondition
        : public CKalScript, public CRtti, public TSmartObject<CCondition>
    { 
    public:

        /// 시작 처리
        virtual void start() {}
        /// 끝 처리
        virtual void end() {}
        /// 발생 조건을 체크 한다.
        virtual bool isCondition() = 0;

    private:
    };

    typedef TSmartPointer<CCondition> CSmartCondition;

    #include "CCondition.inl"


} //end namespace

#endif