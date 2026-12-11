
#ifndef CGAMESTATE_H
#define CGAMESTATE_H

#include "CFSM.h"
#include "..\XSystem.h"
#include "..\Control.h"

namespace GameState
{
	class CGameNone
		: public CState
	{
	public:
		virtual void executeBeginState();
		virtual void executeState();
		virtual void executeEndState();

	protected:
	private:
	};

	class CGameNotice
		: public CState
	{
	public:

		CGameNotice();
		~CGameNotice();

		void init();
		void destroy();

		/// 상태 변이 전 처리자
		virtual void executeBeginState();
		/// 상태 변이 처리자
		virtual void executeState();
		/// 상태 변이 후 처리자
		virtual void executeEndState();

		virtual void restoreDevice();
		virtual void invalidateDevice();

		void SetFrameLine( bool bFrameLine ) { m_bFrameLine = bFrameLine; }

	protected:
	private:

		CTexture* m_pMainBG;
		CTexture* m_pSubBG;
		CTexture* m_pLine;
		CTexture* m_pFrameLine;

		// 서브 배경
		int m_nSubX;
		int m_nSubY;
		int m_nSubWidth;
		int m_nSubHeight;

		// 상하단 라인
		int m_nLineTop;
		int m_nLinebottom;
		int m_nLineHeight;
		int m_nCinematicCaption;

		// 프레임 내부 라인
		int m_nFrameLineY;
		bool m_bFrameLine;
	};

    class CGameIntro
        : public CState
    {
    public:

        CGameIntro();
        ~CGameIntro();

        void init();
        void destroy();

        /// 상태 변이 전 처리자
        virtual void executeBeginState();
        /// 상태 변이 처리자
        virtual void executeState();
        /// 상태 변이 후 처리자
        virtual void executeEndState();

		virtual void restoreDevice();
		virtual void invalidateDevice();

    protected:
    private:

        CTexture* m_pMainBG;    //@ 배경 텍스처
		CTexture* m_pSubBG;		//@ 서버 선택 배경 텍스처
		CTexture* m_pLine;		//@ 상/하단 라인

		// 서브 배경
		int m_nSubX;
		int m_nSubY;
		int m_nSubWidth;
		int m_nSubHeight;

		// 상하단 라인
		int m_nLineTop;
		int m_nLinebottom;
		int m_nLineHeight;
		int m_nCinematicCaption;
    };

    class CGamePlay
        : public CState
    {
    public:
		CGamePlay();
		~CGamePlay();

		void init();
		void destroy();

        virtual void executeBeginState();
        virtual void executeState();
        virtual void executeEndState();
		virtual void restoreDevice();
		virtual void invalidateDevice();

    protected:
    private:
    };

    class CGameInfo
        : public CState
    {
    public:
		CGameInfo();
		~CGameInfo();

		void init();
		void destroy();

        virtual void executeBeginState();
        virtual void executeState();
        virtual void executeEndState();
		virtual void restoreDevice();
		virtual void invalidateDevice();

    protected:
    private:
		CTexture* m_pSubBG;		//@ 서버 선택 배경 텍스처
		CTexture* m_pLine;		//@ 상/하단 라인

		// 서브 배경
		int m_nSubX;
		int m_nSubY;
		int m_nSubWidth;
		int m_nSubHeight;

		// 상하단 라인
		int m_nLineTop;
		int m_nLinebottom;
		int m_nLineHeight;
		int m_nCinematicCaption;
    };
}

#endif
