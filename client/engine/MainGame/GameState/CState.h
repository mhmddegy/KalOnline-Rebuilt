
#ifndef CSTATE_H
#define CSTATE_H

namespace GameState
{
    /**
     *	기본 상태 클래스
     *  모든 상태가 가지고 있어야 할 공통 적인 사항을 정의한다.
     *	
     * \date 2008-10-19
     * \developer oen 
     */
    class CState
    {
	public:
		enum eResolution
		{
			R_800_600 = 0,
			R_1024_768,
			R_1280_960,
			R_1280_1024,

			R_MAX
		};

    public:
        /// 가상 소멸자!!!
        virtual ~CState() {}

        virtual void restoreDevice() {}
        virtual void invalidateDevice() {}    

        /// 상태 변이 전 순수 가상 처리자
        virtual void executeBeginState() = 0;
        /// 상태 변이 순수 가상 처리자
        virtual void executeState() = 0;
        /// 상태 변이 후 순수 가상 처리자
        virtual void executeEndState() = 0;

		/*
		게임 시작시 한번 현재 설정되어 구동된 해상도에 대해 설정해줘야 한다.
		*/

		eResolution SetCurResolution( eResolution eRes ) { m_eCurResolution = eRes; }
		eResolution GetCurResolution() { return m_eCurResolution; }

    protected:
    private:
		eResolution m_eCurResolution;
    };
    
    /**
     *	상태 정의 템플릿
     *  기본적인 상태를 정의한 템플릿
     *	
     * \date 2008-10-19
     * \developer oen 
     */
    template<typename TYPE>
    class TStateTemplate 
        : public CState
    {
    public:
        /// 생성자
        TStateTemplate() : m_pInstance(0),m_pfnBeginState(0),m_pfnState(0),m_pfnEndState(0) {}

        /// 상태 함수 포인트
        typedef void (TYPE::*PFNSTATE)(void);

        /// 각 처리 함수 설정
        void set(TYPE *pInstance,PFNSTATE pfnBeginState,PFNSTATE pfnState,PFNSTATE pfnEndState);

        /// 각 처리 가상 함수
        virtual void executeBeginState();
        virtual void executeState();
        virtual void executeEndState();

    protected:        
        TYPE* m_pInstance;			//@ FSM 인스턴스
        PFNSTATE m_pfnBeginState;	//@ 전 처리 함수 포인트
        PFNSTATE m_pfnState;		//@ 처리 함수 포인트
        PFNSTATE m_pfnEndState;		//@ 후 처리 함수 포인트
    };

#include "CState.inl"

}

#endif
