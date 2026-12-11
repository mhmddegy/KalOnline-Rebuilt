
#ifndef CGAMESTATEMGR_H
#define CGAMESTATEMGR_H

#include "TSingleton.h"
#include "CGameState.h"

namespace GameState
{
    //-------------------------------------------------------------------------------------------------------------
    // 게임 상태 상수  
    //-------------------------------------------------------------------------------------------------------------

    enum GAME_STATE
    {
        GAME_STATE_NONE,
        GAME_STATE_COMPANY_LOG,     //@ 회사 로그 상태  ( 현재는 없다 )
        GAME_STATE_NOTICE,          //@ 공지 뷰 상태
        GAME_STATE_SELSERVER,       //@ 서버 선택 상태
        GAME_STATE_LOGIN,           //@ 로그인 상태
        GAME_STATE_CHAR_GENERATION, //@ 캐릭터 생성 상태
        GAME_STATE_LOADING,         //@ 로딩 상태
        GAME_STATE_GAME,            //@ 게임 상태
        GAME_STATE_END,             //@ 게임 종료

        GAME_STATE_QUANTITY,        //@ 게임 상태 수
    };


    /// GameFSM 전역 접근 매크로
#   define g_pGameStateFSM GameState::CGameStateFSM::GetSingletonPtr()

    /**
     *	유한 게임 상태
     *  게임의 상태를 변경 할 수 있다.
     *	
     * \date 2008-10-17
     * \developer oen 
     */
    class CGameStateFSM
        : public CFSM, public TSingleton<CGameStateFSM>
    {
    public:
        CGameStateFSM();
        ~CGameStateFSM();

        //-------------------------------------------------------------------------------------------------------------
        // 외부 인터 페이스
        //-------------------------------------------------------------------------------------------------------------

        /// 게임 상태를 변경한다.
        void switchingState(GAME_STATE eState);
        /// 현재 게임 상태를 출력한다.
        GAME_STATE getState();
		/// 해당 상태를 출력한다.
		CState* getState(GAME_STATE eState);

        /// 디바이스 갱신
        virtual void restoreDevice();
        virtual void invalidateDevice();

    protected:

        /// 초기화 한다.
        void initState();
        /// 삭제 한다.
        void deleteState();

        /// 상태를 삽입 한다.
        void insertState(GAME_STATE eState, CState* pState);

    private:

        GAME_STATE m_eCurrentState;                     //@ 현재 상태
        std::hash_map<GAME_STATE, CState*> m_mapState;  //@ 게임 상태들
    };

#include "CGameStateFSM.inl"

}

#endif
