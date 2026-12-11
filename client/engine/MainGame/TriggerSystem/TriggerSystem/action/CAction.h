
#ifndef _CACTION_H_
#define _CACTION_H_

#include "..\Common\CKalScript.h"
#include "CRtti.h"

namespace TriggerSystem
{
    enum
    {
        RTTI_ACTION_TEXT                = 00,   //@ 텍스트 출력
        RTTI_ACTION_CREATE_OBJECT       = 01,   //@ 오브젝트 생성
        RTTI_ACTION_SKILL_OBJECT        = 02,   //@ 오브젝트 스킬 사용
        RTTI_ACTION_MOVE_OBJECT         = 03,   //@ 오브젝트 이동
        RTTI_ACTION_PROPERTY_OBJECT     = 04,   //@ 오브젝트 속성 설정
        RTTI_ACTION_DELETE_OBJECT       = 05,   //@ 오브젝트 삭제
    };

    typedef struct
    {
        int nX;
        int nY;
        int nZ;
        int nDir;

    }POSITION;

    /**
     *	트리거 행동의 기본을 정의 한다.
     *	
     * \date 2009-01-29
     * \developer oen 
     */
    class CAction
        : public CKalScript, public CRtti, public TSmartObject<CAction>
    {
    public:

        /// 시작 처리
        virtual void start() {}
        /// 끝 처리
        virtual void end() {}
        
        /**
         *	액션을 실행 한다.
         * \return 계속 실행 하려면 true, 끝내려면 false
         */
        virtual bool excuteAction() = 0;
    };

    typedef TSmartPointer<CAction> CSmartAction;

    #include "CAction.inl"


} //end namespace

#endif