
#ifndef _CTRIGGER_H_
#define _CTRIGGER_H_

#include "..\Common\CKalScript.h"
#include "..\Common\TSmartPoint.h"

#include "Action\CAction.h"
#include "Condition\CCondition.h"
#include "Event\CEvent.h"

namespace TriggerSystem
{
    /**
     *	단위 트리거
     *  트리거는 게임내의 다양한 작용 반작용을 의미 한다.
     *	
     * \date 2009-01-29
     * \date 2009-02-03 스마트 이벤트, 컨디션, 액션 장착
     * \developer oen 
     */
    class CTrigger
        : public CKalScript, public TSmartObject<CTrigger>
    {
    public:

        CTrigger();
        ~CTrigger();

        /// 액션은 발동 유무를 가지고 있어야 하므로 구조체로 저장되어 진다.
        typedef struct
        {
            CSmartAction m_action;  //@ 액션
            bool m_bExcute;         //@ 실행 유무 ( true : 실행 false : 실행하지 않음 )

        }ACTION_INFO;

        typedef std::vector<CSmartEvent> TYPE_EVENTS;
        typedef std::vector<CSmartCondition> TYPE_CONDITIONS;
        typedef std::map<unsigned int, ACTION_INFO> TYPE_ACTIONS;

        //-------------------------------------------------------------------------------------------------
        //  생성소멸 관련 함수
        //-------------------------------------------------------------------------------------------------

        /// 초기화 한다.
        void init();
        /// 파괴 한다.
        void destroy();

        //-------------------------------------------------------------------------------------------------
        // 정보 입력 함수
        //-------------------------------------------------------------------------------------------------

        /// 트리거 정보를 입력한다.
        virtual void set(lisp::var param);

        //-------------------------------------------------------------------------------------------------
        // 요소 생성 함수
        //-------------------------------------------------------------------------------------------------

        /// 이벤트 생성 팩토리
        CEvent* createEvent(unsigned int unType);
        /// 조건 생성 팩토리
        CCondition* createCondition(unsigned int unType);
        /// 액션 생성 팩토리
        CAction* createAction(unsigned int unType);

        //-------------------------------------------------------------------------------------------------
        // 실행 관련 함수
        //-------------------------------------------------------------------------------------------------

        /// 이벤트 체크
        bool isEvent();
        /// 조건 체크
        bool isCondition();

        /**
         *	액션 실행
         * \return 실행 할 액션이 있을 때 true, 없을 때 false
         */
        bool excuteAction();

        /// 업데이트 전 처리 ( 트리거가 발동 될 때 단 한번 호출 된다. )
        void preUpdate();
		/// 업데이트 ( true : 실행 false : 제거 )
		bool update();
        /// 업데이트 끝 처리 ( 트리거가 종료 될 때 단 한번 호출 된다. )
        void postUpdate();

        //-------------------------------------------------------------------------------------------------
        // 요소 관리 함수
        //-------------------------------------------------------------------------------------------------

        /// 이벤트 삽입
        CEvent* insertEvent(CEvent* pEvent);
        /// 이벤트 출력
        CEvent* getEvent(unsigned int nIndex);

        /// 발생 조건 삽입
        CCondition* insertCondition(CCondition* pCondition);
        /// 발생 조건 출력
        CCondition* getCondition(unsigned int nIndex);

        /// 액션 삽입
        CAction* insertAction(CAction* pAction);
        /// 액션 출력
        CAction* getAction(unsigned int nIndex);

        //-------------------------------------------------------------------------------------------------
        // 기타 인터페이스 함수
        //-------------------------------------------------------------------------------------------------

        /// 고유 id를 입력
        void setID(unsigned int unId);
        /// 고유 id를 출력
        unsigned int getID();

    protected:

    private:
        
        unsigned int m_unID;                //@ 트리거 고유 id
        
        TYPE_EVENTS m_event;                //@ 이벤트
        TYPE_CONDITIONS m_condition;        //@ 조건
        TYPE_ACTIONS m_action;              //@ 액션
    };

    typedef TSmartPointer<CTrigger> CSmartTrigger;

    #include "CTrigger.inl"


} //end namespace

#endif