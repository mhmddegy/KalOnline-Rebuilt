
#include "stdafx.h"
#include "CGameState.h"
#include "..\KGameSys.h"

using namespace GameState;

//-------------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------

void CGameNone::executeBeginState() {}
void CGameNone::executeState() {}
void CGameNone::executeEndState() {}

//-------------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------

CGameNotice::CGameNotice()
{
	init();
}

CGameNotice::~CGameNotice()
{
	destroy();
}

void CGameNotice::init()
{
	m_pMainBG = NULL;
	m_pSubBG = NULL;
	m_pLine = NULL;
	m_pFrameLine = NULL;
	m_nSubX = 0;
	m_nSubY = 0;
	m_nSubWidth = 0;
	m_nSubHeight = 0;
	m_nLineTop = 0;
	m_nLinebottom = 0;
	m_nLineHeight = 0;
	m_nCinematicCaption = 0;
	m_bFrameLine = false;
}

void CGameNotice::destroy()
{
	SAFE_RELEASE( m_pMainBG );
	SAFE_RELEASE( m_pSubBG );
	SAFE_RELEASE( m_pLine );
	SAFE_RELEASE( m_pFrameLine );
}

void CGameNotice::executeBeginState()
{
	m_pMainBG = CTexture::LoadFullPath( "data\\UI\\background-image.bmp", CTexture::NO_CACHE );
	m_pSubBG = CTexture::LoadFullPath( "data\\UI\\UI-Login-popup-image.bmp", CTexture::NO_CACHE );
	m_pLine = CTexture::LoadFullPath( "data\\UI\\UI-server select-bar.bmp", CTexture::NO_CACHE );
	m_pFrameLine = CTexture::LoadFullPath( "data\\UI\\popup-frame-line.bmp", CTexture::NO_CACHE );

	restoreDevice();
}

void CGameNotice::executeState()
{
	// 메인 배경
	if ( m_pMainBG != NULL )
	{
		Render2D( 0, 0, KWindowCollector::GetViewWidth(), KWindowCollector::GetViewHeight(), m_pMainBG->m_pTexture );
	}

	// 상 하단 라인
	if ( m_pLine != NULL )
	{
		DWORD clr = D3DCOLOR_ARGB( 125, 0, 0, 0 );

		// 공지 화면 상단
		FillRectWithD3D( 0, 0, (float)( KWindowCollector::GetViewWidth() ), (float)( m_nCinematicCaption ), clr );
		Render2D( 0, m_nLineTop - ( m_nLineHeight / 2 ), KWindowCollector::GetViewWidth(), m_nLineHeight, m_pLine->m_pTexture );

		// 하단
		FillRectWithD3D( 0, (float)( m_nLinebottom ), (float)( KWindowCollector::GetViewWidth() ),
			(float)( KWindowCollector::GetViewHeight() ), clr );
		Render2D( 0, m_nLinebottom - ( m_nLineHeight / 2 ), KWindowCollector::GetViewWidth(), m_nLineHeight, m_pLine->m_pTexture );

	}

	// 가운데 데코
	if ( m_pSubBG != NULL )
	{
		Render2D( m_nSubX, m_nSubY, m_nSubWidth, m_nSubHeight, m_pSubBG->m_pTexture );
	}
}

void CGameNotice::executeEndState()
{
	destroy();
}

void CGameNotice::restoreDevice()
{
	m_nCinematicCaption = (int)( KWindowCollector::GetViewHeight() / 10.f );
	m_nLineHeight = 26;
	m_nLineTop = m_nCinematicCaption;
	m_nLinebottom = KWindowCollector::GetViewHeight() - m_nCinematicCaption;

	m_nSubWidth = 579;
	m_nSubHeight = KWindowCollector::GetViewHeight() - m_nCinematicCaption * 2 + 50; // 32은 상단 데코 정도

	m_nSubX = ( KWindowCollector::GetViewWidth() / 2 ) - ( m_nSubWidth / 2 );
	m_nSubY = m_nLineTop - 25;//( KWindowCollector::GetViewHeight() / 2 ) - ( m_nSubHeight / 2 );

	if ( KWindowCollector::GetViewHeight() == 768 )
	{
		m_nFrameLineY = m_nLinebottom - 60;
	}
	else if ( KWindowCollector::GetViewHeight() == 960 )
	{
		m_nFrameLineY = m_nLinebottom - 130;
	}
	else if ( KWindowCollector::GetViewHeight() == 1024 )
	{
		m_nFrameLineY = m_nLinebottom - 160;
	}
}

void CGameNotice::invalidateDevice()
{
}

//-------------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------

CGameIntro::CGameIntro()
{
    init();
}

CGameIntro::~CGameIntro()
{
    destroy();
}

void CGameIntro::init()
{
	m_pMainBG = NULL;
	m_pSubBG = NULL;
	m_pLine = NULL;
	m_nSubX = 0;
	m_nSubY = 0;
	m_nSubWidth = 0;
	m_nSubHeight = 0;
	m_nLineTop = 0;
	m_nLinebottom = 0;
	m_nLineHeight = 0;
	m_nCinematicCaption = 0;
}

void CGameIntro::destroy()
{
	SAFE_RELEASE( m_pMainBG );
	SAFE_RELEASE( m_pSubBG );
	SAFE_RELEASE( m_pLine );
}

void CGameIntro::executeBeginState()
{
    if ( m_pMainBG == NULL )
    {
        m_pMainBG = CTexture::LoadFullPath( "data\\UI\\background-image.bmp", CTexture::NO_CACHE );
    }

	if ( m_pSubBG == NULL )
	{
		m_pSubBG = CTexture::LoadFullPath( "data\\UI\\UI-server select-back.bmp", CTexture::NO_CACHE );
	}

	if ( m_pLine == NULL )
	{
		m_pLine = CTexture::LoadFullPath( "data\\UI\\UI-server select-bar.bmp", CTexture::NO_CACHE );
	}

	restoreDevice();
}

void CGameIntro::executeState()
{
	// 메인 배경
    if ( m_pMainBG != NULL )
    {
        Render2D( 0, 0, KWindowCollector::GetViewWidth(), KWindowCollector::GetViewHeight(), m_pMainBG->m_pTexture );
    }

	// 상 하단 라인
	if ( m_pLine != NULL )
	{
		DWORD clr = D3DCOLOR_ARGB( 125, 0, 0, 0 );

		// 서버 선택 상단
		FillRectWithD3D( 0, 0, (float)( KWindowCollector::GetViewWidth() ), (float)( m_nCinematicCaption ), clr );
		Render2D( 0, m_nLineTop - ( m_nLineHeight / 2 ), KWindowCollector::GetViewWidth(), m_nLineHeight, m_pLine->m_pTexture );

		// 서버 선택 하단
		FillRectWithD3D( 0, (float)( m_nLinebottom ), (float)( KWindowCollector::GetViewWidth() ),
			(float)( KWindowCollector::GetViewHeight() ), clr );
		Render2D( 0, m_nLinebottom - ( m_nLineHeight / 2 ), KWindowCollector::GetViewWidth(), m_nLineHeight, m_pLine->m_pTexture );
	}

	// 가운데 데코
	if ( m_pSubBG != NULL )
	{
		Render2D( m_nSubX, m_nSubY, m_nSubWidth, m_nSubHeight, m_pSubBG->m_pTexture );
	}
}

void CGameIntro::executeEndState()
{
    destroy();
}

void CGameIntro::restoreDevice()
{
	m_nCinematicCaption = (int)( KWindowCollector::GetViewHeight() / 10.f );
	m_nLineHeight = 26;
	m_nLineTop = m_nCinematicCaption;
	m_nLinebottom = KWindowCollector::GetViewHeight() - m_nCinematicCaption;

	// 이런건 CTexture::Load시에 CTexture랩퍼가 다 들고 있어야 하는데 -_- 나중에 리뉴얼;;
	m_nSubWidth = 279;
//	m_nSubHeight = 632;
	m_nSubHeight = m_nLinebottom - m_nLineTop + m_nLineHeight + 21;

	m_nSubX = ( KWindowCollector::GetViewWidth() / 2 ) - ( m_nSubWidth / 2 );
	m_nSubY = ( KWindowCollector::GetViewHeight() / 2 ) - ( m_nSubHeight / 2 );
}

void CGameIntro::invalidateDevice()
{
}

//-------------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------
CGamePlay::CGamePlay()
{
	init();
}

CGamePlay::~CGamePlay()
{
	destroy();
}

void CGamePlay::init()
{
}

void CGamePlay::destroy()
{
}

void CGamePlay::executeBeginState()
{

}

void CGamePlay::executeState()
{

}

void CGamePlay::executeEndState()
{
    destroy();
}

void CGamePlay::restoreDevice()
{
}

void CGamePlay::invalidateDevice()
{
}

//-------------------------------------------------------------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------
CGameInfo::CGameInfo()
{
	init();
}

CGameInfo::~CGameInfo()
{
	destroy();
}

void CGameInfo::init()
{
	m_pSubBG = NULL;
	m_pLine = NULL;
	m_nSubX = 0;
	m_nSubY = 0;
	m_nSubWidth = 0;
	m_nSubHeight = 0;
	m_nLineTop = 0;
	m_nLinebottom = 0;
	m_nLineHeight = 0;
	m_nCinematicCaption = 0;
}

void CGameInfo::destroy()
{
	SAFE_RELEASE( m_pSubBG );
	SAFE_RELEASE( m_pLine );
}

void CGameInfo::executeBeginState()
{
	if ( m_pSubBG == NULL )
	{
		m_pSubBG = CTexture::LoadFullPath( "data\\UI\\UI-server select-back.bmp", CTexture::NO_CACHE );
	}

	if ( m_pLine == NULL )
	{
		m_pLine = CTexture::LoadFullPath( "data\\UI\\UI-server select-bar.bmp", CTexture::NO_CACHE );
	}

	restoreDevice();
}

void CGameInfo::executeState()
{
	// 상 하단 라인
	if ( m_pLine != NULL )
	{
		DWORD clr = D3DCOLOR_ARGB(125, 0, 0, 0);

		// 캐릭터 선택화면 상단
		FillRectWithD3D( 0, 0, (float)( KWindowCollector::GetViewWidth() ), (float)( m_nCinematicCaption ), clr );
		Render2D( 0, m_nLineTop - ( m_nLineHeight / 2 ), KWindowCollector::GetViewWidth(), m_nLineHeight, m_pLine->m_pTexture );

		// 캐릭터 선택 화면 하단
		FillRectWithD3D( 0, (float)( m_nLinebottom ), (float)( KWindowCollector::GetViewWidth() ),
			(float)( KWindowCollector::GetViewHeight() ), clr );
		Render2D( 0, m_nLinebottom - ( m_nLineHeight / 2 ), KWindowCollector::GetViewWidth(), m_nLineHeight, m_pLine->m_pTexture );
	}

	// 가운데 데코
	if ( m_pSubBG != NULL )
	{
		Render2D( m_nSubX, m_nSubY, m_nSubWidth, m_nSubHeight, m_pSubBG->m_pTexture );
	}
}

void CGameInfo::executeEndState()
{
    destroy();
}

void CGameInfo::restoreDevice()
{
	m_nCinematicCaption = KWindowCollector::GetViewHeight() / 10;
	m_nLineTop = m_nCinematicCaption;
	m_nLinebottom = KWindowCollector::GetViewHeight() - m_nCinematicCaption;
	m_nLineHeight = 26;

	// 이런건 CTexture::Load시에 CTexture랩퍼가 다 들고 있어야 하는데 -_- 나중에 리뉴얼;;
	m_nSubWidth = 279;
//	m_nSubHeight = 632;
	m_nSubHeight = m_nLinebottom - m_nLineTop + m_nLineHeight + 21;

	m_nSubX = KWindowCollector::GetViewWidth() - m_nSubWidth - 15;
	m_nSubY = ( KWindowCollector::GetViewHeight() / 2 ) - ( m_nSubHeight / 2 );
}

void CGameInfo::invalidateDevice()
{
}