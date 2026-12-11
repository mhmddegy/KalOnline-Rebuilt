
#ifndef _CTRIGGERMGR_H_
#define _CTRIGGERMGR_H_

#include "TSingleton.h"
#include "CTrigger.h"
#include "randomc.h"

#define g_pTriggerMgr TriggerSystem::CTriggerMgr::GetSingletonPtr()

namespace TriggerSystem
{    
    /**
     *	트리거 전체 관리
     *  현재 이벤트 트리거 외에 트리거는 없지만 향후 필요하다면
     *  처음 트리거를 모두 로딩하더라도 1차적으로 맵 별로 2차적으로 맵 안의 영역 별로 관리 되어야 한다.     
     *	
     * \date 2009-01-30 
     * \date 2009-02-03 스마트트리거 장착
     * \developer oen 
     */
    class CTriggerMgr
        : public TSingleton<CTriggerMgr>
    {
    public:

        CTriggerMgr();
        ~CTriggerMgr();

        typedef std::vector< CSmartTrigger > TYPE_TRIGGERS;
        typedef std::map< unsigned int, CTrigger* > TYPE_EXCUTETRIGGERS;

        //-------------------------------------------------------------------------------------------------
        //  생성소멸 관련 함수
        //-------------------------------------------------------------------------------------------------

        /// 초기화 한다.
        void init();
        /// 파괴 한다.
        void destrty();

        //-------------------------------------------------------------------------------------------------
        // 단위 트리거 관리
        //-------------------------------------------------------------------------------------------------

        /**
         *	트리거 생성
         *  생성 시 등록 되어 관리 되므로 외부에서 메모리를 관리할 필요가 없다.
         * \param nTriggerNum 트리거 넘버 ( Index )
         * \return 생성 된 트리거 포인트
         */
        CTrigger* createTrigger(int nTriggerNum);
        /// 활성 트리거 등록
        unsigned int registerTrigger(CTrigger* pTrigger);
        /// 활성 트리거 제거
        bool removeTrigger(unsigned int unID);

        //-------------------------------------------------------------------------------------------------
        // 실행 관련
        //-------------------------------------------------------------------------------------------------

        // 트리거 업데이트
        void update();

    protected:

        /// id 를 생성한다.
        unsigned int _generateID();

		/// 활성 트리거를 제거한다.
		void _removeTrigger(TYPE_EXCUTETRIGGERS::iterator& it);

    private:
        
        // 모든 트리거는 트리거 매니저에 의해 관리 된다.
        // 예비 트리거는 생성만 된 상태의 트리거 들이며 자동으로 매니저에 의해 메모리 관리 된다.
        // 활성 트리거는 생성 한 트리거를 매니저에 등록하게 되면 활성 트리거가 되며 트리거가 가동 된다.

        CRandomMersenne* m_pRanGen;             //@ 난수 생성기
        TYPE_TRIGGERS m_trigger;                //@ 예비 트리거 모음
        TYPE_EXCUTETRIGGERS m_excuteTrigger;    //@ 활성 트리거 모음
    };

    #include "CTriggerMgr.inl"


} //end namespace

#endif