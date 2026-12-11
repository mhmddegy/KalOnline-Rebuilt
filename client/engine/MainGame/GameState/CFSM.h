
#ifndef CFSM_H
#define CFSM_H

#include "CState.h"

namespace GameState
{
    /**
     *	유한 기계 상태 클래스
     *	
     * \date 2008-10-19
     * \developer oen 
     */
    class CFSM
    {
    public:
        CFSM();
        /// 가상 소멸자 !!!
        virtual ~CFSM() {}

        /// 매 프레임 갱신 함수
        virtual void update();
        
        /// 디바이스 갱신
        virtual void restoreDevice() {}
        virtual void invalidateDevice() {}

        /// 현재 상태를 체크한다.
        bool isState(CState& State);
        /// 해당 상태로 전이 시킨다.
        bool gotoState(CState& NewState);

        //---------------------------------------------------------------------------------------------------------------
        // 초기화 전이자들을 통해 전체적으로 처리할 사항들을 처리 할 수 있다.
        //---------------------------------------------------------------------------------------------------------------

        /// 초기화 전이 전 처리자
        virtual void beginStateInitial() {}
        /// 초기화 전이 처리자
        virtual void stateInitial() {}
        /// 초기화 전이 후 처리자
        virtual void endStateInitial() {}

    protected:
        CState* m_pCurrentState;				//@ 현재 상태
        CState* m_pNewState;					//@ 새로 변이할 상태
        TStateTemplate<CFSM> m_StateInitial;    //@ 전체 상태 초기화 FSM
    };

#include "CFSM.inl"

}

#endif
