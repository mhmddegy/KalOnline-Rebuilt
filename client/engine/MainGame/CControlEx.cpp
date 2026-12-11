#include "StdAfx.h"
#include "Control.h"
#include "CControlEx.h"
#include "HyperElement.h"
#include "GameData/GameUser.h"
#include "KGameSys.h"
#include "KGameSysex.h"
#include "roam.h"
#include "KSocket.h"
#include "HyperView.h"
#include "D3DFramework/D3DFont.h"

//		KControlDecorator
HPEN	KControlDecorator::m_hEdge0;
HPEN	KControlDecorator::m_hEdge1;
HPEN	KControlDecorator::m_hEdge2;
HPEN	KControlDecorator::m_hEdge3;
HFONT	KControlDecorator::m_hFont;
HFONT	KControlDecorator::m_hFont10;
HFONT	KControlDecorator::m_hEventFont;

KControlDecorator::CBitmap KControlDecorator::m_vBitmap[ RES_COUNT];
bool KControlDecorator::m_bInitialized = false;

KControlDecorator GControlDecorator;

KControlDecorator::KControlDecorator()
{
}

void KControlDecorator::EnsureInitialized()
{
	if( m_bInitialized)
		return;

	m_bInitialized = true;
	KGameSys::InitializeClientCodePage();

	m_hFont = Control::CreateFont( Control::CodePageToLanguage(KGameSys::m_nACP), FONTHEIGHT);
	m_hFont10 = Control::CreateFont( Control::CodePageToLanguage(KGameSys::m_nACP), SMALLFONTHEIGHT);
	m_hEventFont = Control::CreateFont( Control::CodePageToLanguage(KGameSys::m_nACP), EVENTFONTHEIGHT, FW_BOLD );

	m_hEdge0 = CreatePen( PS_SOLID, 0, EDGE0COLOR);
	m_hEdge1 = CreatePen( PS_SOLID, 0, EDGE1COLOR);
	m_hEdge2 = CreatePen( PS_SOLID, 0, EDGE2COLOR);
	m_hEdge3 = CreatePen( PS_SOLID, 0, EDGE3COLOR);

	m_vBitmap[ RES_TITLE_LEFT].Load( "pattern_title_left");
	m_vBitmap[ RES_TITLE_CENTER].Load( "pattern_title_center");
	m_vBitmap[ RES_TITLE_RIGHT].Load( "pattern_title_right");

	m_vBitmap[ RES_BUTTON_LEFT].Load( "pattern_button_left");
	m_vBitmap[ RES_BUTTON_CENTER].Load( "pattern_button_center");
	m_vBitmap[ RES_BUTTON_RIGHT].Load( "pattern_button_right");

	m_vBitmap[ RES_SCROLL_TAB].Load( "scroll_tab");
	m_vBitmap[ RES_ARROW_UP].Load( "button_arrow_up");
	m_vBitmap[ RES_ARROW_DOWN].Load( "button_arrow_down");

	m_vBitmap[ RES_ARROW_LEFT].Load( "button_arrow_left");
	m_vBitmap[ RES_ARROW_RIGHT].Load( "button_arrow_right");

	m_vBitmap[ RES_STATUS_LEFT].Load( "status_left");
	m_vBitmap[ RES_STATUS_RIGHT].Load( "status_right");

	m_vBitmap[ RES_DESTINFO_LEFT].Load( "destinfo_left");
	m_vBitmap[ RES_DESTINFO_RIGHT].Load( "destinfo_right");

	m_vBitmap[ RES_QUICKSLOT_TOP].Load( "quickslot_top");
	m_vBitmap[ RES_QUICKSLOT_BOTTOM].Load( "quickslot_bottom");

	m_vBitmap[ RES_MAINBAR_LEFT].Load( "main_left");
	m_vBitmap[ RES_MAINBAR_RIGHT].Load( "main_right");

	m_vBitmap[ RES_HPBAR_L].Load( "hpl");
	m_vBitmap[ RES_HPBAR_C].Load( "hpc");
	m_vBitmap[ RES_HPBAR_R].Load( "hpr");

	m_vBitmap[ RES_MPBAR_L].Load( "mpl");
	m_vBitmap[ RES_MPBAR_C].Load( "mpc");
	m_vBitmap[ RES_MPBAR_R].Load( "mpr");

	m_vBitmap[ RES_XPBAR_L].Load( "xpl");
	m_vBitmap[ RES_XPBAR_C].Load( "xpc");
	m_vBitmap[ RES_XPBAR_R].Load( "xpr");

	m_vBitmap[ RES_DECOBAR_L].Load( "pattern_deco_left");
	m_vBitmap[ RES_DECOBAR_C].Load( "pattern_deco_center");
	m_vBitmap[ RES_DECOBAR_R].Load( "pattern_deco_right");

	m_vBitmap[ RES_ENCHANTBAR_L].Load( "enchantl");
	m_vBitmap[ RES_ENCHANTBAR_C].Load( "enchantc");
	m_vBitmap[ RES_ENCHANTBAR_R].Load( "enchantr");

	m_vBitmap[ RES_ANGER_L].Load( "ag_left");
	m_vBitmap[ RES_ANGER_R].Load( "ag_right");
	m_vBitmap[ RES_ANGER_C].Load( "ag_center");

	m_vBitmap[ RES_LUCKYBAG_L ].Load( "luckybagl");
	m_vBitmap[ RES_LUCKYBAG_C ].Load( "luckybagc");
	m_vBitmap[ RES_LUCKYBAG_R ].Load( "luckybagr");

	m_vBitmap[ RES_LUCKYBAGS_L ].Load( "silverluckybagl");
	m_vBitmap[ RES_LUCKYBAGS_C ].Load( "silverluckybagc");
	m_vBitmap[ RES_LUCKYBAGS_R ].Load( "silverluckybagr");

	// sea 2006-01-18 점령전 2차 패치 프로그래스 바 보라색 추가 
	m_vBitmap[ RES_VIOLETBAR_L].Load( "enchantl_violet");
	m_vBitmap[ RES_VIOLETBAR_C].Load( "enchantc_violet");
	m_vBitmap[ RES_VIOLETBAR_R].Load( "enchantr_violet");

	m_vBitmap[ RES_ORANGEBAR_L].Load( "enchantl_orange");
	m_vBitmap[ RES_ORANGEBAR_C].Load( "enchantc_orange");
	m_vBitmap[ RES_ORANGEBAR_R].Load( "enchantr_orange");

	m_vBitmap[ RES_RILESKILLBAR_R].Load( "pileskill_r");
	m_vBitmap[ RES_LOCK].Load( "lock");
	m_vBitmap[ RES_UNLOCK].Load( "unlock");




	m_vBitmap[RES_RED_MINUS].Load("scoreredminus");
	m_vBitmap[RES_BLUE_MINUS].Load("scoreblueminus");
	m_vBitmap[ RES_UI_BK_2].Load( "uibk_2");



}

BOOL KControlDecorator::Clipping( int &v0, int &v1, int vMin, int vMax)
{
	if( v1 < v0)
		std::swap( v0, v1);
	if( vMax < vMin)
		std::swap( vMin, vMax);

	if( v0 < vMin)
		v0 = vMin;
	if( v1 > vMax)
		v1 = vMax;

	return v0 < v1;
}

KControlDecorator::~KControlDecorator()
{
	if( !m_bInitialized)
		return;
	DeleteObject( m_hEdge0);
	DeleteObject( m_hEdge1);
	DeleteObject( m_hEdge2);
	DeleteObject( m_hEdge3);

	DeleteFont( m_hFont);
	DeleteFont( m_hFont10);
	DeleteFont( m_hEventFont);
}

void KControlDecorator::DrawFrame( HDC hDC, LPRECT pRect, LPRECT pClip, DWORD dwFlag)
{
	EnsureInitialized();
	if( dwFlag & KDF_LEFT)	DrawVLine( hDC, pRect->top+1, pRect->bottom-1, pRect->left, pClip, TRUE);	// left
	if( dwFlag & KDF_TOP)	DrawHLine( hDC, pRect->left+1, pRect->right-1, pRect->top, pClip, TRUE);	// top
	if( dwFlag & KDF_RIGHT)	DrawVLine( hDC, pRect->top+1, pRect->bottom-1, pRect->right-1, pClip, TRUE);	// right
	if( dwFlag & KDF_BOTTOM)DrawHLine( hDC, pRect->left+1, pRect->right-1, pRect->bottom-1, pClip, TRUE); // bottom
}

void KControlDecorator::DrawEdge( HDC hdc, LPRECT pRect, LPRECT pRectClip, BOOL bSingle, BYTE byColorType)
{
	EnsureInitialized();
	RECT rc;
	CopyRect( &rc, pRect);

	HPEN hPen;
	if( byColorType == 0)
		hPen = (HPEN) SelectObject( hdc, GControlDecorator.m_hEdge0);
	else if( byColorType == 1)
		hPen = (HPEN) SelectObject( hdc, GControlDecorator.m_hEdge3);

	Control::DrawBox( hdc, &rc, pRectClip);

	if( !bSingle) {
		InflateRect( &rc, -1, -1);
		SelectObject( hdc, GControlDecorator.m_hEdge1);
		Control::DrawBox( hdc, &rc, pRectClip);

		InflateRect( &rc, -1, -1);
		SelectObject( hdc, GControlDecorator.m_hEdge2);
		Control::DrawBox( hdc, &rc, pRectClip);
	}

	SelectObject( hdc, hPen);
}

void KControlDecorator::DrawVLine( HDC hDC, int y0, int y1, int x, LPRECT pClip, BOOL bSingle)
{
	EnsureInitialized();
	int v0, v1;
	if (x < pClip->left || x >= pClip->right)
		return;
	if( !Clipping( v0 = y0, v1 = y1, pClip->top, pClip->bottom))
		return;

	HPEN hPen = ( HPEN) SelectObject( hDC, GControlDecorator.m_hEdge0);
	
	if( x >= pClip->left && x < pClip->right){
		MoveToEx( hDC, x, v0, NULL);
		LineTo( hDC, x, v1);
	}

	if( !bSingle) {
		SelectObject( hDC, GControlDecorator.m_hEdge2);
		if( (x-1) >= pClip->left && (x-1) < pClip->right){
			MoveToEx( hDC, (x-1), v0, NULL);
			LineTo( hDC, (x-1), v1);
		}

		if( (x+1) >= pClip->left && (x+1) < pClip->right){
			MoveToEx( hDC, (x+1), v0, NULL);
			LineTo( hDC, (x+1), v1);
		}
	}

	SelectObject( hDC, hPen);
}

void KControlDecorator::DrawHLine( HDC hDC, int x0, int x1, int y, LPRECT pClip, BOOL bSingle)
{
	EnsureInitialized();
	int v0, v1;
	if (y < pClip->top || y >= pClip->bottom)
		return;
	if( !Clipping( v0 = x0, v1 = x1, pClip->left, pClip->right))
		return;

	HPEN hPen = ( HPEN) SelectObject( hDC, GControlDecorator.m_hEdge0);
	
	if( y >= pClip->top && y < pClip->bottom){
		MoveToEx( hDC, v0, y, NULL);
		LineTo( hDC, v1, y);
	}
	if( !bSingle) {
		SelectObject( hDC, GControlDecorator.m_hEdge2);
		if( (y-1) >= pClip->top && (y-1) < pClip->bottom){
			MoveToEx( hDC, v0, (y-1), NULL);
			LineTo( hDC, v1, (y-1));
		}

		if( (y+1) >= pClip->top && (y+1) < pClip->bottom){
			MoveToEx( hDC, v0, (y+1), NULL);
			LineTo( hDC, v1, (y+1));
		}
	}
	SelectObject( hDC, hPen);
}

int KControlDecorator::GetTitleHeight()
{
	return GetSize( RES_TITLE_LEFT).cy;
}

int KControlDecorator::GetButtonHeight()
{
	return GetSize( RES_BUTTON_LEFT).cy;
}

int KControlDecorator::GetScrollWidth()
{
	return GetSize( RES_SCROLL_TAB).cx;
}

//! 이미 저장되어 있는 버튼 패턴으로 생성 드로우한다.
void KControlDecorator::DrawButtonPattern( HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey)
{
	int vPattern[ 3] = { RES_BUTTON_LEFT, RES_BUTTON_CENTER, RES_BUTTON_RIGHT};
	DrawPatternBitmapH( hDest, vPattern, pRect, pClip, nColorKey);
}

void KControlDecorator::DrawTitlePattern( HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey)
{
	int vPattern[ 3] = { RES_TITLE_LEFT, RES_TITLE_CENTER, RES_TITLE_RIGHT};
	DrawPatternBitmapH( hDest, vPattern, pRect, pClip, nColorKey);
}

void KControlDecorator::DrawHPBarPattern( HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey)
{
	int vPattern[ 3] = { RES_HPBAR_L, RES_HPBAR_C, RES_HPBAR_R};
    DrawPatternBitmapH( hDest, vPattern, pRect, pClip, nColorKey);
}

void KControlDecorator::DrawMPBarPattern( HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey)
{
	int vPattern[ 3] = { RES_MPBAR_L, RES_MPBAR_C, RES_MPBAR_R};	
    DrawPatternBitmapH( hDest, vPattern, pRect, pClip, nColorKey);
}

void KControlDecorator::DrawXPBarPattern( HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey)
{
	int vPattern[ 3] = { RES_XPBAR_L, RES_XPBAR_C, RES_XPBAR_R};

	DrawPatternBitmapH( hDest, vPattern, pRect, pClip, nColorKey);
}

void KControlDecorator::DrawEnchantBarPattern(HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey)
{
	int vPattern[ 3] = { RES_ENCHANTBAR_L, RES_ENCHANTBAR_C, RES_ENCHANTBAR_R};

	DrawPatternBitmapH( hDest, vPattern, pRect, pClip, nColorKey);
}

void KControlDecorator::DrawLuckyBagBarPattern(HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey)
{		// 복주머니 열때 
	int vPattern[ 3] = { RES_LUCKYBAG_L , RES_LUCKYBAG_C , RES_LUCKYBAG_R };
	DrawPatternBitmapH( hDest, vPattern, pRect, pClip, nColorKey);
}

void KControlDecorator::DrawSilverLuckyBagBarPattern(HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey)
{		// 복주머니 열때 
	int vPattern[ 3] = { RES_LUCKYBAGS_L , RES_LUCKYBAGS_C , RES_LUCKYBAGS_R };
	DrawPatternBitmapH( hDest, vPattern, pRect, pClip, nColorKey);
}


//***********************************************************************************************//
// - 2006-01-18  ----------------------------------------------------------------------------
// sea 
// 세부 사항 : 프로그래스 (또는 프로덕션) 바의 색깔을 보라색으로 
//***********************************************************************************************//

void KControlDecorator::DrawEnchantVioletBarPattern(HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey)
{
	int vPattern[ 3] = { RES_VIOLETBAR_L, RES_VIOLETBAR_C, RES_VIOLETBAR_R};
	DrawPatternBitmapH( hDest, vPattern, pRect, pClip, nColorKey);
}


void KControlDecorator::DrawEnchantOrangeBarPattern(HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey)
{
	int vPattern[ 3] = { RES_ORANGEBAR_L, RES_ORANGEBAR_C, RES_ORANGEBAR_R};
	DrawPatternBitmapH( hDest, vPattern, pRect, pClip, nColorKey);
}


void KControlDecorator::DrawPatternBitmapH( HDC hDest, int vPattern[], LPRECT pRect, LPRECT pClip, int nColorKey)
{
	// ASSERT( ( pRect->bottom - pRect->top ) == GetSize( vPattern[ 0]).cy );

	int nCenterSpace = pRect->right - pRect->left - GetSize( vPattern[ 0]).cx - GetSize( vPattern[ 2]).cx;

	if( nCenterSpace > 0)
	{
		int nCenterPatternWidth = GetSize( vPattern[ 1]).cx;
		int nCount = int( ceilf( float( nCenterSpace) / float( nCenterPatternWidth)));

		RECT rc = { pRect->left + GetSize( vPattern[ 0]).cx, 
			pRect->top, 
			pRect->left + GetSize( vPattern[ 0]).cx + nCenterPatternWidth,
			pRect->bottom };

		for( int i = 0 ; i < nCount; ++i)
		{
			DrawBitmap( hDest, GetBitmap( vPattern[ 1]), &rc, pClip, nColorKey);
			OffsetRect( &rc, nCenterPatternWidth, 0);
		}
	}

	RECT rcl = { pRect->left, pRect->top, pRect->left + GetSize( vPattern[ 0]).cx, pRect->bottom};
	DrawBitmap( hDest, GetBitmap( vPattern[ 0]), &rcl, pClip, nColorKey);

	RECT rcr = { pRect->right - GetSize( vPattern[ 2]).cx, pRect->top, pRect->right, pRect->bottom};
	DrawBitmap( hDest, GetBitmap( vPattern[ 2]), &rcr, pClip, nColorKey);
}



void KControlDecorator::DrawBitmap( HDC hDest, int x, int y, int nImageIndex, LPRECT pClip, int nColorKey)
{
	SIZE size = GetSize( nImageIndex);
	RECT rc = { x, y, x + size.cx, y + size.cy};

	DrawBitmap( hDest, GetBitmap( nImageIndex), &rc, pClip, nColorKey);
}

void KControlDecorator::DrawBitmap( HDC hDest, HBITMAP hSrcBmp, LPRECT pRect, LPRECT pClip, int nColorKey)
{
    ASSERT(hSrcBmp != NULL && "비트맵이 없습니다.");

	RECT rcClip;
	IntersectRect(&rcClip, pRect, pClip);
	if ( !IsRectEmpty(&rcClip) && hSrcBmp != 0) 
	{
		HDC hdcMemory = CreateCompatibleDC( hDest);
		ASSERT(hdcMemory);
		HBITMAP hBitmap = (HBITMAP) SelectObject(hdcMemory, hSrcBmp);

		int	nWidth = rcClip.right - rcClip.left;
		int nHeight = rcClip.bottom - rcClip.top;

		if ( nColorKey == (UINT) -1)
		{			
			BitBlt( hDest, rcClip.left, rcClip.top, rcClip.right - rcClip.left, rcClip.bottom - rcClip.top, 
			hdcMemory, rcClip.left - pRect->left, rcClip.top - pRect->top, SRCCOPY);
		}
		else
			Control::TransparentBlt( hDest, rcClip.left, rcClip.top, nWidth , nHeight, hdcMemory, rcClip.left - pRect->left, rcClip.top - pRect->top, nColorKey);

		SelectObject( hdcMemory, hBitmap);
		DeleteDC( hdcMemory);
	}
}

void KControlDecorator::DrawBitmap_StretchBlt( HDC hDest, HBITMAP hSrcBmp, LPRECT pRect, LPRECT pClip, int nColorKey, int nZoom)
{
	RECT rcClip;
	IntersectRect(&rcClip, pRect, pClip);
	if ( !IsRectEmpty(&rcClip) && hSrcBmp != 0) 
	{
		HDC hdcMemory = CreateCompatibleDC( hDest);
		ASSERT(hdcMemory);
		HBITMAP hBitmap = (HBITMAP) SelectObject(hdcMemory, hSrcBmp);

		int	nWidth = rcClip.right - rcClip.left;
		int nHeight = rcClip.bottom - rcClip.top;

		if( nZoom == -1)
		{
			StretchBlt( hDest, rcClip.left, rcClip.top, nWidth, nHeight,
						hdcMemory, rcClip.left - pRect->left, rcClip.top - pRect->top, nWidth*2, nHeight*2, SRCCOPY);
		}
		else
		{
			StretchBlt( hDest, rcClip.left, rcClip.top, nWidth, nHeight,
						hdcMemory, rcClip.left - pRect->left, rcClip.top - pRect->top, nWidth/nZoom, nHeight/nZoom, SRCCOPY);
		}

		SelectObject( hdcMemory, hBitmap);
		DeleteDC( hdcMemory);
	}
}


void KControlDecorator::CBitmap::Load( LPCTSTR lpBitmapName
                                      )
{
	Reset();

	char szPath[MAX_PATH+1];

#ifdef GAME
	wsprintf(szPath, "Data\\HyperText\\%s.bmp", lpBitmapName);
#else
	wsprintf(szPath, "../roam/Data/HyperText/%s.bmp", lpBitmapName);
#endif


	HBITMAP hBmp= (HBITMAP) LoadImage(0, szPath, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

#ifdef _DEBUG
	ASSERT( hBmp != 0);
	if( hBmp == 0)
		TRACE( "KControlDecorator::CBitmap::Load( '%s') failed\n", szPath);
#endif

	if( hBmp)
	{
		BITMAP bm;
		GetObject( hBmp, sizeof(BITMAP), &bm);

		m_size.cx = bm.bmWidth;
		m_size.cy = bm.bmHeight;
		m_hBitmap = hBmp;
	}
}

HBITMAP KControlDecorator::GetBitmap( int nResIndex)
{
	EnsureInitialized();
	ASSERT( nResIndex < RES_COUNT);
	return m_vBitmap[ nResIndex].GetBitmap();
}

SIZE KControlDecorator::GetSize( int nResIndex)
{
	EnsureInitialized();
	ASSERT( nResIndex < RES_COUNT);
	return m_vBitmap[ nResIndex].GetSize();
}

// CSlotEffect

CSlotEffect g_SlotEffect;

CSlotEffect::CSlotEffect()
{

}
CSlotEffect::~CSlotEffect()
{
}

void CSlotEffect::Init()
{
	XSystem::SetPath( 0, "");
	char szFileName[MAX_PATH];
	sprintf( szFileName, "Data\\HyperText\\sloteffect000.GTX");
	m_pEffTexture[ EFF_SLOT_00].m_pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);
}

void CSlotEffect::Free()
{
	for( int i=0; i<EFF_COUNT; i++)
		SAFE_RELEASE( m_pEffTexture[ i].m_pTexture);
}

CTexture* CSlotEffect::GetSlotEffTexture( int nIndex) 
{
	return m_pEffTexture[ nIndex].m_pTexture;
}

// CControlEx

namespace CControlEx
{

	void BltBitmap( HDC hdc, HDC hdcMem, RECT& rRect, HBITMAP hBitmap, int nColorKey)
	{
		int width = rRect.right - rRect.left;
		int height = rRect.bottom - rRect.top;

		HBITMAP hBitmapTmp = (HBITMAP) SelectObject(hdcMem, hBitmap);
		if ( nColorKey == (UINT) -1)
			BitBlt(hdc, rRect.left, rRect.top, width, height, hdcMem, 0, 0, SRCCOPY);
		else
			Control::TransparentBlt(hdc, rRect.left, rRect.top, width, height, 
			hdcMem, 0, 0, nColorKey);
		SelectObject(hdcMem, hBitmapTmp);
	}


	// CScroll
    CScroll::CScroll(void)
	{
		m_nColorKey = ( UINT) -1;
		m_nBar = -1;
		m_bScrollBlt = TRUE;

		Reset();


	}

	CScroll::~CScroll(void)
	{
		Reset();
	}

	void CScroll::Reset()
	{
		m_nColorKey = (UINT) -1;
		m_nBar = -1;

		CControl::Reset();
	}

	void CScroll::OnPaint(HDC hdc, LPRECT prcClip)
	{
		m_rcClip.bottom = m_rcClip.top + m_sizeWindow.cy;

		UpdateScrollState();

		CRect rcClip;
		if (!rcClip.IntersectRect(&m_rcClip, prcClip))
			return;
/*
//#ifdef COSMO_TEST
		if( !m_bScrollBlt)
			return;
//#endif
*/
		HDC hdcMemory = CreateCompatibleDC(hdc);
		ASSERT(hdcMemory);


		int nButtonHeight = KControlDecorator::GetSize( KControlDecorator::RES_ARROW_UP).cy;


		RECT rcup = { m_rcClip.left, m_rcClip.top, m_rcClip.left + KControlDecorator::GetScrollWidth(), m_rcClip.top + nButtonHeight};
		CControlEx::BltBitmap( hdc, hdcMemory, rcup, KControlDecorator::GetBitmap( KControlDecorator::RES_ARROW_UP), -1);

		RECT rcdown = { m_rcClip.left, m_rcClip.bottom - nButtonHeight, m_rcClip.left + KControlDecorator::GetScrollWidth(), m_rcClip.bottom};
		CControlEx::BltBitmap( hdc, hdcMemory, rcdown, KControlDecorator::GetBitmap( KControlDecorator::RES_ARROW_DOWN), -1);
		if( m_nBar != -1)
		{
			int nScrollBarHeight = KControlDecorator::GetSize( KControlDecorator::RES_SCROLL_TAB).cy;

			RECT rcbar = { m_rcClip.left, m_rcClip.top + m_nBar, m_rcClip.left + KControlDecorator::GetScrollWidth(), m_rcClip.top + m_nBar + nScrollBarHeight};
			CControlEx::BltBitmap( hdc, hdcMemory, rcbar, KControlDecorator::GetBitmap( KControlDecorator::RES_SCROLL_TAB), -1);
		}
		else
		{
			int nScrollTabHeight = KControlDecorator::GetSize( KControlDecorator::RES_SCROLL_TAB).cy;
			HBITMAP hBitmap = (HBITMAP) SelectObject(hdcMemory, KControlDecorator::GetBitmap( KControlDecorator::RES_SCROLL_TAB));
			int nEnd = m_rcClip.bottom - m_rcClip.top - nButtonHeight * 2;
			int nHalf = nScrollTabHeight / 2;
			for( int i = 0; i < nEnd; ++i)
			{
				if( i < nHalf)
					Control::TransparentBlt( hdc, m_rcClip.left, m_rcClip.top + nButtonHeight + i, KControlDecorator::GetScrollWidth(), 1, hdcMemory, 0, i, 0);
				else if( ( nEnd - i) > nHalf)
					Control::TransparentBlt( hdc, m_rcClip.left, m_rcClip.top + nButtonHeight + i, KControlDecorator::GetScrollWidth(), 1, hdcMemory, 0, nHalf, 0);
				else
					Control::TransparentBlt( hdc, m_rcClip.left, m_rcClip.top + nButtonHeight + i, KControlDecorator::GetScrollWidth(), 1, hdcMemory, 0, nScrollTabHeight + i - nEnd, 0);

			}

			SelectObject( hdcMemory, hBitmap);
		}


		DeleteDC(hdcMemory);

		CControl::OnPaint( hdc, prcClip);
	}

	BOOL CScroll::UpdateScrollState()
	{
		if( m_pctrParent)
		{
			int nButtonHeight = KControlDecorator::GetSize(KControlDecorator::RES_ARROW_UP).cy;
			int nScrollBarHeight = KControlDecorator::GetSize(KControlDecorator::RES_SCROLL_TAB).cy;

			int barmovable = m_sizeWindow.cy - ( nButtonHeight * 2 + nScrollBarHeight);

			int nFull, nPage, nPos;
			if( m_pctrParent->GetScrollInfoVert( nFull, nPage, nPos))
			{
				float f = float( nPos) / float( nFull - nPage);
				m_nBar = int( float( barmovable ) * f) + nButtonHeight;
				return TRUE;
			}
			else
			{
				m_nBar = -1;
				return FALSE;
			}
		}

		return FALSE;
	}

	void CScroll::OnLButtonDown(POINT pt, WPARAM wParam)
	{
		if( m_pctrParent)
		{
			pt.y -= m_ptWindow.y;

			int nButtonHeight = KControlDecorator::GetSize( KControlDecorator::RES_ARROW_UP).cy;
			int nScrollBarHeight = KControlDecorator::GetSize( KControlDecorator::RES_SCROLL_TAB).cy;

			if( pt.y < nButtonHeight)
				m_pctrParent->OnVScroll( SB_LINEUP);
			else if( pt.y < m_nBar) 
				m_pctrParent->OnVScroll( SB_PAGEUP);
			else if( pt.y < ( m_nBar + nScrollBarHeight))
				SetCapture();
			else if( pt.y < ( m_rcClip.bottom - nButtonHeight - m_ptWindow.y))
				m_pctrParent->OnVScroll( SB_PAGEDOWN);
			else 
				m_pctrParent->OnVScroll( SB_LINEDOWN);
		}
	}

	void CScroll::OnLButtonUp(POINT pt, WPARAM wParam)
	{
		ReleaseCapture();	
	}

	void CScroll::OnMouseMove(POINT pt, WPARAM wParam)
	{
		if( m_pctrParent && this == GetCapture())
		{
			pt.y -= m_ptWindow.y;

			int nButtonHeight = KControlDecorator::GetSize( KControlDecorator::RES_ARROW_UP).cy;
			int nScrollBarHeight = KControlDecorator::GetSize( KControlDecorator::RES_SCROLL_TAB).cy;

			int offset = nButtonHeight + nScrollBarHeight/2;
			if( pt.y < offset)
				m_pctrParent->OnVScroll( SB_TOP);
			else if ( pt.y > ( m_rcClip.bottom - offset))
				m_pctrParent->OnVScroll( SB_BOTTOM);
			else
			{
				int nFull, nPage, nPos;
				if( m_pctrParent->GetScrollInfoVert( nFull, nPage, nPos))
				{
					float f = float( pt.y - offset) / float( m_sizeWindow.cy - offset*2);
					int track = int( float( nFull - nPage) * f);
					m_pctrParent->OnVScroll( SB_THUMBTRACK | ( track << 16));
				}
			}
		}
	}

	void CScroll::SetScrollBlt( BOOL bBlt)
	{
		m_bScrollBlt = bBlt;
	}


	////////////////////////////////////////////////////////////////////////////////////////////////////
	// CScrollFrame
	////////////////////////////////////////////////////////////////////////////////////////////////////
	CScrollFrame::CScrollFrame(void)
	{
		Reset();
	}

	CScrollFrame::~CScrollFrame(void)
	{
		Reset();
	}

	void CScrollFrame::Reset()
	{
		m_nCellHeight = 0;
		m_nPage = 0;
		m_nFull = 0;
		m_nScroll = 0;

		CControl::Reset();
	}

	BOOL CScrollFrame::Create( CControl *pctrParent, LPRECT prcWindow, int nStyle)
	{
		ASSERT( !( nStyle & VSCROLL));
		BOOL bOK = CControl::Create( pctrParent, prcWindow, nStyle);
		if( !bOK)
			return FALSE;

		RECT rcScroll;
		CopyRect( &rcScroll, prcWindow);
		rcScroll.left = rcScroll.right - KControlDecorator::GetScrollWidth();
		m_ctrlScroll.Create( this, &rcScroll);

		return TRUE;
	}

	void CScrollFrame::OnPaint(HDC hdc, LPRECT prcClip)
	{
		m_rcClip.left = m_ptWindow.x;
		m_rcClip.top = m_ptWindow.y;
		m_rcClip.right = m_ptWindow.x + m_sizeWindow.cx;
		m_rcClip.bottom = m_ptWindow.y + m_sizeWindow.cy;

		RECT rect;
		CopyRect( &rect, &m_rcClip);
		if( IntersectRect( &rect, &rect, prcClip) && !m_bDisabled)
			CControl::OnPaint( hdc, &rect);
	}

	void CScrollFrame::OnVScroll(WPARAM wParam)
	{
		switch (LOWORD(wParam)) {
			case SB_LINEUP:
				VScroll(-m_nCellHeight);
				break;
			case SB_LINEDOWN:
				VScroll(m_nCellHeight);
				break;
			case SB_PAGEUP:
				VScroll( -m_nCellHeight * 3);
				break;
			case SB_PAGEDOWN:
				VScroll( m_nCellHeight * 3);
				break;

			case SB_TOP:
				VScroll(m_nCellHeight - m_sizeWindow.cy);
				break;

			case SB_BOTTOM:
				VScroll(m_sizeWindow.cy - m_nCellHeight);
				break;

			case SB_THUMBTRACK:
				VScroll( HIWORD( wParam) - m_nScroll);
				break;
		}
	}

	void CScrollFrame::VScroll(int dy)
	{
		int scroll = m_nScroll;

		if( m_nCellHeight == 0)
			return;

		scroll += dy;
		if( scroll < 0)
			scroll = 0;
		if( scroll > ( m_nFull - m_nPage))
			scroll = ( m_nFull - m_nPage);

		scroll = scroll - ( scroll % m_nCellHeight);

		for (CLink *pLink = m_linkChild.m_pNext; pLink != &m_linkChild; pLink = pLink->m_pNext) {
			CControl *pControl = LINK_POINTER(pLink, CControl, m_linkParent);

			if( pControl != &m_ctrlScroll) {
				POINT pt = pControl->m_ptWindow;
				pt.y -= scroll - m_nScroll;
				pControl->OnMove( pt);
			}
		}

		m_nScroll = scroll;

		InvalidateRectScreen( &m_rcClip);
	}

	CListElementSimpleString::CListElementSimpleString( LPCTSTR pString, int nColor, bool bMark ) 
		: m_nColor( nColor)
		, m_bValidated( FALSE)
		, m_nLine( 0)
		, m_nWidth( 0) 
	{
		strncpy( m_vString, pString, MAXLEN);
		m_vString[ MAXLEN] = '\0';
		
	}

	CListElementSimpleString::~CListElementSimpleString()
	{
	}

	////////////////////////////////////////////////////////////////////////////////////////////////////
	// CListBox
	////////////////////////////////////////////////////////////////////////////////////////////////////

	CListBox::CListBox(void)
	{
		//	m_pList = NULL;
		m_nScrollPos = 0;
		m_nCurSel = -1;
		m_bReadOnly = FALSE;
		m_nMaxElement = 50;
		//	m_pInter = NULL;
		m_bNoScroll = FALSE;
		m_bNoFrame = FALSE;
		m_bySetCurser = 0;



		Reset();
		AllClear();
	}

	CListBox::~CListBox(void)
	{

		Reset();
	}

	void CListBox::Reset()
	{
		m_pParent = NULL;
		m_hFont = 0;
		m_nColor = RGB(255, 255, 255);
		CControl::Reset();
	}

	void CListBox::AddString( LPCTSTR pStr, int nColor, bool bMark ) 
	{
		m_list.push_back( CListElementSimpleString( pStr, nColor, bMark ) );

		if( -1 != m_nMaxElement) 
			if( int ( m_list.size() ) > m_nMaxElement)m_list.erase( m_list.begin());
	}

	void CListBox::AllClear() 
	{
		m_list.clear();
	}

	void CListBox::OnMouseWheel(WPARAM wParam)
	{
		short dy = HIWORD(wParam);
		if (dy >= 0) {
			dy = (dy + WHEEL_DELTA - 1)/WHEEL_DELTA;
			VScroll(-(m_nFontHeight * dy));
		}
		else {
			dy = -dy;
			dy = (dy + WHEEL_DELTA - 1)/WHEEL_DELTA;
			VScroll(m_nFontHeight * dy);
		}
#ifdef GAME
		if( m_pParent && m_pParent->m_pDC)
		{
			m_pParent->InvalidateRect();			
		}
#endif
	}

	void CListElementSimpleString::OnPaint( HDC hdc, LPRECT prcClip, int x, int y, bool sel)
	{
		RECT rcClip = { x, y, prcClip->right - prcClip->left + x, y + GetHeight()};

		if (IntersectRect( &rcClip, &rcClip, prcClip)) 
        {
            // 선택된 영역은 배경 도 그려준다! (리스트박스의 경우)
			if (sel)
			{
				COLORREF nColor = SetTextColor(hdc, m_nColor);

				COLORREF nColorBk = SetBkColor(hdc, RGB( 118, 74, 42)); // RGB( 48, 89, 135)
				int nBkMode = SetBkMode( hdc, OPAQUE);                
				OnPaintText( hdc, x, y, ETO_CLIPPED | ETO_OPAQUE, &rcClip);
				SetBkMode( hdc, nBkMode);
				SetTextColor( hdc, nColor);
				SetBkColor(hdc, nColorBk);
			}
			else
			{
				COLORREF nColor = SetTextColor(hdc, m_nColor);
				OnPaintText( hdc, x, y, ETO_CLIPPED, &rcClip);
				SetTextColor(hdc, nColor);
			}
		}
	}

	void CListElementSimpleString::OnPaintText( HDC hdc, int x, int y, UINT flag , RECT* pClip)
	{
		LPINT pDxWidth = m_vDxWidth;
		int nWindowWidth = m_nWidth;
		LPSTR	str = m_vString;
		POINT pt = { 0, 0};
		POINT ptSave = pt;

		int nCodePage = KGameSys::m_nACP;

		for (LPSTR lpString = m_vString; *lpString; ) 
        {
			if ((pt.x += *pDxWidth) > nWindowWidth) 
            {
				RECT rc = { ptSave.x + x, ptSave.y + y, ptSave.x + x + m_nWidth, ptSave.y + y + LINEHEIGHT};

				if( IntersectRect( &rc, &rc, pClip)) 
                {
					Control::ExtTextOut(hdc, ptSave.x + x, ptSave.y + y, flag, &rc, str, (int)(lpString - str), NULL);
				}
				str = lpString;
				pt.x = *pDxWidth;
				pt.y += LINEHEIGHT;
				ptSave.x = 0; 
				ptSave.y = pt.y;
			}

			pDxWidth++;
			if (Control::IsDBCSLeadByteEx(nCodePage, *lpString)) 
				lpString += 2;
			else
				lpString++;
		}

		RECT rc = { ptSave.x + x, ptSave.y + y, ptSave.x + x + m_nWidth, ptSave.y + y + LINEHEIGHT};

		if( IntersectRect( &rc, &rc, pClip) && lpString != str) 
        {
			Control::ExtTextOut(hdc, ptSave.x + x, ptSave.y + y, flag, &rc, str, (int)(lpString - str), NULL);
		}
	}

	int CListElementSimpleString::GetHeight( void)
	{
		return m_nHeight;
	}

	void CListElementSimpleString::Layout( HDC hdc, int nWidth)
	{
		if( !m_bValidated)
		{
			m_nWidth = nWidth;
			int	nCount = strlen( m_vString);

			LPWSTR pGlyphs = (LPWSTR) _alloca(nCount * sizeof(WCHAR));
			LPINT pDxWidth = m_vDxWidth; // (LPINT) _alloca(nCount * sizeof(int));

			GCP_RESULTS result;
			memset(&result, 0, sizeof(GCP_RESULTS));
			result.lStructSize = sizeof(GCP_RESULTS);
			result.lpGlyphs = pGlyphs;
			result.nGlyphs = nCount;
			result.lpDx = pDxWidth;
			Control::GetCharacterPlacement(hdc, m_vString, nCount, 0, &result, GetFontLanguageInfo(hdc));

			int nCodePage = KGameSys::m_nACP;

			int nFull = 0;
			for(LPCSTR lpString = m_vString;  *lpString != 0; ) {
				nFull += *pDxWidth++;
				if (Control::IsDBCSLeadByteEx(nCodePage, *lpString))
					lpString+=2;
				else
					lpString++;
			}

			m_nLine = nFull / nWidth;
			if( 0 != ( nFull % nWidth) )
				m_nLine++;


			m_nHeight = m_nLine * LINEHEIGHT;

			m_bValidated = TRUE;
		}
	}

	void CListBox::OnPaint( HDC hdc, LPRECT prcClip)
	{
        // 폰트 선택
		HFONT hFont = (HFONT) SelectObject(hdc, m_hFont);

        // 리스트를 돌면서 레이 아웃 계산
		for( t_list::iterator it = m_list.begin(); it != m_list.end(); ++it)
			(*it).Layout( hdc, m_sizeWindow.cx - KControlDecorator::GetScrollWidth());		

		if ( m_bySetCurser == 1 )
		{
			SetCurser_Bottom();
			m_bySetCurser = 0;
		}
		else if ( m_bySetCurser == 2 )
			m_bySetCurser = 0;
		
		int nOffset = 0;

        // 영역 잡음
		RECT rcClip = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy };

		int full, page, cur;

        // 스크롤 공간만큼을 영역에서 제거
		if ( GetScrollInfoVert( full, page, cur ) )
			rcClip.right -= KControlDecorator::GetScrollWidth();

        // 클립 영역 추출
		IntersectRect( &rcClip, &rcClip, prcClip );


        // 폰트 컬러 설정
		COLORREF nColor = SetTextColor(hdc, m_nColor);
		int nBkMode = SetBkMode(hdc, TRANSPARENT);

        // addstring 된 자식들을 그려준다!
		for ( t_list::iterator it = m_list.begin(); it != m_list.end(); ++it )
		{
			bool bSel = ( m_nCurSel == ( it - m_list.begin() ) );


			(*it).OnPaint( 
				hdc, 
				&rcClip, 
				m_ptWindow.x,
				m_ptWindow.y - m_nScrollPos + nOffset, bSel
				);

            // 높이를 누적시킨 값을 오프셋으로 처리
			if( (*it).GetHeight() > 0 && (*it).GetHeight() < 100)
				nOffset += (*it).GetHeight();
		}

		SetBkMode(hdc, nBkMode);
		SetTextColor(hdc, nColor);
		SelectObject(hdc, hFont);


		if( !m_bDisabled && !m_bNoScroll)
			CControl::OnPaint( hdc, prcClip);
	}


	void CListBox::OnVScroll(WPARAM wParam)
	{
		m_bySetCurser = 2;
		switch ( LOWORD( wParam ) )
		{
			case SB_LINEUP:
				VScroll(-m_nFontHeight);
				break;
			case SB_LINEDOWN:
				VScroll(m_nFontHeight);
				break;
			case SB_PAGEUP:
				VScroll( -m_nFontHeight * 3);
				break;
			case SB_PAGEDOWN:
				VScroll( m_nFontHeight * 3);
				break;

			case SB_TOP:
				VScroll(m_nFontHeight - m_sizeWindow.cy);
				break;

			case SB_BOTTOM:
				m_bySetCurser = 1;
				VScroll(m_sizeWindow.cy - m_nFontHeight);
				break;

			case SB_THUMBTRACK:
				VScroll( HIWORD( wParam) - m_nScrollPos);
				break;
		}		

		InvalidateRect();
	}

	void CListBox::SetCurser_Bottom()
	{
		int nFull, nPage, nCur;
		if( GetScrollInfoVert( nFull, nPage, nCur))		
			m_nScrollPos = ( nFull - nPage)+m_nFontHeight;		
		else
			m_nScrollPos = 0;
	}

	BOOL CListBox::GetScrollInfoVert( int& nFull, int& nPage, int& nCur)
	{
		nFull = 0;
		nPage = m_sizeWindow.cy;

		for( t_list::iterator it = m_list.begin(); it != m_list.end(); ++it)
		{
			int nHeight = (*it).GetHeight();
			if( nHeight > 0 && nHeight < 100)
				nFull += (*it).GetHeight();
		}

		if( nFull <= nPage)
		{
			m_nScrollPos = 0;
			return FALSE;
		}

		if( m_nScrollPos > ( nFull - nPage))
			m_nScrollPos = nFull - nPage;

		nCur = m_nScrollPos;

		return TRUE;
	}

	void CListBox::VScroll( int dy)
	{
		int nFull, nPage, nCur;
		if( GetScrollInfoVert( nFull, nPage, nCur))
		{
			m_nScrollPos += dy;

			if( m_nScrollPos < 0)
				m_nScrollPos = 0;
			else if( m_nScrollPos > ( nFull - nPage) )
				m_nScrollPos = ( nFull - nPage)+m_nFontHeight;
		}
		else
			m_nScrollPos = 0;

#ifdef GAME
		if( m_pParent && m_pParent->m_pDC)
		{
		//	m_pParent->InvalidateRect();
			m_pParent->OnMessage( CControl::CM_SCROLL_MOVE, this);
		}
#endif
	}

	void CListBox::OnLButtonDown(POINT pt, WPARAM wParam)
	{
		if( m_bReadOnly)
		{
			if( m_pctrParent)
				m_pctrParent->OnMessage( CControl::CM_LIST_CLICK, this);
			return;
		}

		int tmp = m_nCurSel;
		m_nCurSel = -1;

		pt.y += m_nScrollPos;

		int offset = pt.y - m_ptWindow.y;

		if( offset < 0)
			return;	
        int acc = 0;
		for( t_list::iterator it = m_list.begin(); it != m_list.end(); ++it)
		{
			if( (*it).GetHeight() > 0 && (*it).GetHeight() < 100)
                acc += (*it).GetHeight();

			if( offset < acc)
			{
				m_nCurSel = int( it - m_list.begin());
				break;
			}
		}

#ifdef GAME
		if( tmp != m_nCurSel && m_pParent && m_pParent->m_pDC) {
			if (m_pParent)
				m_pParent->OnMessage( CM_LIST_SELCHANGE, this);

			m_pParent->InvalidateRect();
		}
		else if( m_pParent && m_pParent->m_pDC) {
			if (m_pParent)
				m_pParent->OnMessage( CM_LIST_CLICK, this);

			m_pParent->InvalidateRect();
		}
#endif
	}



	void CListBox::OnLButtonUp(POINT pt, WPARAM wParam)
	{
	}

	void CListBox::OnLButtonDblClk( POINT pt, WPARAM wParam)
	{
		if( m_bReadOnly)
		{
			if( m_pctrParent)
				m_pctrParent->OnMessage( CControl::CM_LIST_DBCLICK, this);
			return;
		}

		int tmp = m_nCurSel;
		m_nCurSel = -1;

		pt.y += m_nScrollPos;

		int offset = pt.y - m_ptWindow.y;
		if( offset < 0)
			return;	

        int acc = 0;
		for( t_list::iterator it = m_list.begin(); it != m_list.end(); ++it)
		{
			if( (*it).GetHeight() > 0 && (*it).GetHeight() < 100)
                acc += (*it).GetHeight();

			if( offset < acc)
			{
				m_nCurSel = int( it - m_list.begin());
				break;
			}
		}

#ifdef GAME
		if( tmp != m_nCurSel && m_pParent && m_pParent->m_pDC) {
			if (m_pParent)
				m_pParent->OnMessage( CM_LIST_SELCHANGE, this);

			m_pParent->InvalidateRect();
		}
		else if( m_pParent && m_pParent->m_pDC) {
			if (m_pParent)
				m_pParent->OnMessage( CM_LIST_DBCLICK, this);

			m_pParent->InvalidateRect();
		}
#endif
	}


	void CListBox::SetCurSel( int sel) 
	{
		m_nCurSel = sel;

#ifdef GAME
		if( m_pParent && m_pParent->m_pDC)
			m_pParent->InvalidateRect();
#endif
	}

	// Progress

	CProgress::~CProgress()
	{
		Reset();
	}

	void CProgress::Reset()
	{
		DeleteObject( m_hBrush);
		m_hBrush = 0;
	}

	void CProgress::OnPaint(HDC hdc, LPRECT prcClip)
	{

		if( ValidateBrush())
		{
			if( m_fProgress > 1.0f) {
//				TRACE( "[WARNING] CProgress::m_fProgress > 1.0f\n");
				m_fProgress = 1.0f;
			}

			int nColorKey = -1;
			if (XSystem::m_dwOSVersion >= 0x500)
				nColorKey = 0;

			if( m_nProgressStyle == CProgress::POINTS)
			{
				int nCount = int( m_fProgress / 0.1f);
				// ASSERT( nCount <= 10);
				if( nCount > 10) nCount = 10;

				RECT rc = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx/10-2, m_ptWindow.y + m_sizeWindow.cy};

				while( nCount--)
				{
					switch( m_nBrush) {
					case SOLID:
						FillRect( hdc, &rc, m_hBrush);
						break;

					case HPIMG:
						KControlDecorator::DrawHPBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					case MPIMG:
						KControlDecorator::DrawMPBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					case XPIMG:
						KControlDecorator::DrawXPBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					case ENCHANTIMG:
						KControlDecorator::DrawEnchantBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					case LUCKYBAG:
						KControlDecorator::DrawLuckyBagBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					case SILVERLUCKYBAG:
						KControlDecorator::DrawSilverLuckyBagBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					case VIOLET:
						KControlDecorator::DrawEnchantVioletBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					case ORANGE:
						KControlDecorator::DrawEnchantOrangeBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					}

					OffsetRect( &rc, m_sizeWindow.cx/10, 0);
				}
			}
			else
			{
				RECT rc = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};

				rc.right = UINT( float( rc.right - rc.left) * m_fProgress) + rc.left;

				if( IntersectRect( &rc, &rc, prcClip))
				{
					switch( m_nBrush) {
					case SOLID:
						FillRect( hdc, &rc, m_hBrush);
						break;
					case HPIMG:
						KControlDecorator::DrawHPBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					case MPIMG:
						KControlDecorator::DrawMPBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					case XPIMG:
						KControlDecorator::DrawXPBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					case ENCHANTIMG:
						{
							KControlDecorator::DrawEnchantBarPattern( hdc, &rc, prcClip, nColorKey);
						}
						break;
					case LUCKYBAG:
						KControlDecorator::DrawLuckyBagBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					case SILVERLUCKYBAG:
						KControlDecorator::DrawSilverLuckyBagBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					case VIOLET:
						KControlDecorator::DrawEnchantVioletBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					case ORANGE:
						KControlDecorator::DrawEnchantOrangeBarPattern( hdc, &rc, prcClip, nColorKey);
						break;
					}
				}
			}
		}
	}

	BOOL CProgress::ValidateBrush()
	{
		if( 0 == m_hBrush)
			m_hBrush = CreateSolidBrush( m_nColor);

		return ( m_hBrush != NULL);
	}

	void CProgress::OnMouseMove(POINT pt, WPARAM wParam)
	{
		if( strlen( m_szText.c_str()) > 0)
		{
			KGameSys::SetToolTip( m_szText.c_str());

			Control::CContext::SetTrack( this);
		}
	}

	void CProgress::OnMouseLeave(POINT pt, WPARAM wParam)
	{
		KGameSys::SetToolTip( "");
	}

	void CProgress::SetTip( LPCTSTR pStr)
	{
		m_szText = pStr;
	}

	// Movable Control
	void CMovableControl::OnSize( int cx, int cy)
	{
		int x = cx - m_sizeWindow.cx;
		int y = cy - m_sizeWindow.cy;

		x = max( 0, min( x, m_ptWindow.x));
		y = max( 0, min( y, m_ptWindow.y));

		if( x != m_ptWindow.x || y != m_ptWindow.y)
		{
			POINT pt = { x, y};
			OnMove( pt);
		}
	}

	void CMovableControl::OnLButtonDown(POINT pt, WPARAM wParam)
	{
		m_ptFrom = pt;
		SetCapture();
	}

	void CMovableControl::OnLButtonUp(POINT pt, WPARAM wParam)
	{
		m_ptFrom.x = -1;
		ReleaseCapture();
	}

	void CMovableControl::OnMouseMove(POINT pt, WPARAM wParam)
	{
		if (wParam & MK_LBUTTON && m_ptFrom.x != -1) {


			ASSERT( m_ptFrom.x >= 0 && m_ptFrom.y >= 0 && m_ptFrom.x < KWindowCollector::GetViewWidth() && m_ptFrom.y < KWindowCollector::GetViewHeight());

			POINT ptNew = { m_ptWindow.x + pt.x - m_ptFrom.x, m_ptWindow.y + pt.y - m_ptFrom.y};

			int x = KWindowCollector::GetViewWidth() - m_sizeWindow.cx;
			int y = KWindowCollector::GetViewHeight() - m_sizeWindow.cy - ANGERHEIGHT;

			x = max( 0, min( x, ptNew.x));
			y = max( 0, min( y, ptNew.y));
			POINT pt2 = { x, y};

			OnMove( pt2);//ptNew);
			m_ptFrom = pt;

			OnSize( KWindowCollector::GetViewWidth(), KWindowCollector::GetViewHeight() - ANGERHEIGHT);
		}
		else
		{
			ReleaseCapture();
		}
	}

	class CDragControlDC : public Control::CDC
	{
	public:
		void OnPaint() {

			POINT cursor;
			GetCursorPos( &cursor);
			ScreenToClient( Control::CContext::m_hWnd, &cursor);

			cursor.x -= LAYOUT_ICON_SIZE / 2;
			cursor.y -= LAYOUT_ICON_SIZE / 2;

			float width = LAYOUT_ICON_SIZE;
			float height = LAYOUT_ICON_SIZE;

			m_vVertex[0].p = D3DXVECTOR4(cursor.x - 0.5f, cursor.y - 0.5f, 0.9f, 1.0f);
			m_vVertex[0].tu = 0;
			m_vVertex[0].tv = 0;
			m_vVertex[1].p = D3DXVECTOR4(cursor.x + width - 0.5f, cursor.y - 0.5f, 0.9f, 1.0f);
			m_vVertex[1].tu = m_fSizeX;
			m_vVertex[1].tv = 0;
			m_vVertex[2].p = D3DXVECTOR4(cursor.x - 0.5f, cursor.y + height - 0.5f, 0.9f, 1.0f);
			m_vVertex[2].tu = 0;
			m_vVertex[2].tv = m_fSizeY;
			m_vVertex[3].p = D3DXVECTOR4(cursor.x + width - 0.5f, cursor.y + height - 0.5f, 0.9f, 1.0f);
			m_vVertex[3].tu = m_fSizeX;
			m_vVertex[3].tv = m_fSizeY;

			CDC::OnPaint();
		}
	};

	Control::CDC * CDragControl::OnCreateDC()
	{
		Control::CDC *pDC = new CDragControlDC;

		POINT pt = m_ptWindow;
		SIZE size = m_sizeWindow;

		pDC->Create(this, pt, size, /*0x80000000*/ 0, RGB( 0, 0, 0));
		return pDC;
	}


	BOOL CDragControl::Create()
	{
		m_ptWindow.x = 0;
		m_ptWindow.y = 0;
		m_sizeWindow.cx = LAYOUT_ICON_SIZE;
		m_sizeWindow.cy = LAYOUT_ICON_SIZE;

		RECT rc = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};
		BOOL bRet = CControl::Create( Control::CContext::GetRoot(), &rc, OVERLAPPED);
		if( !bRet)
			return FALSE;

#ifdef	GAME
		CreateDC();
#endif

		InvalidateRect();

		return TRUE;
	}

	void CDragControl::Draw()
	{
		if( m_pMacro)
			PaintWithDC();
	}

	void CDragControl::OnPaint(HDC hdc, LPRECT prcClip)
	{
		if( m_pMacro)
		{
			HBITMAP hItem = 0;

			// 아이템중 알(둔갑술) 아이템은 아이템 그림이 여러장이므로
			// 알을 레벨에 맞는 그림을 보여줘야한다.
			if( m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM) && m_nIID != 0)
			{
				KMacro::CItem* pItem = ( KMacro::CItem*) m_pMacro;
				if( pItem->m_nBigClass == IC_TRANSFORM)
				{
					CItemInfo *pInfo = KMainCharInfo::FindItemFromIID( m_nIID);
					if( pInfo == NULL) 
						pInfo = KMainCharInfo::FindTmpItemFromIID( m_nIID);					

					if( pInfo)
					{
						if( 1 <= pInfo->byMaxEnd && pInfo->byMaxEnd <= 10)						
							hItem = m_pMacro->m_hBmp;						
						else if( 11 <= pInfo->byMaxEnd && pInfo->byMaxEnd <= 20)						
							hItem = m_pMacro->m_hBmpEX[0];						
						else if( 21 <= pInfo->byMaxEnd && pInfo->byMaxEnd <= 30)						
							hItem = m_pMacro->m_hBmpEX[1];						
						else if( 31 <= pInfo->byMaxEnd)
							hItem = m_pMacro->m_hBmpEX[2];								
					}
					else			
						hItem = m_pMacro->m_hBmp;
				}
				else
					hItem = m_pMacro->m_hBmp;
			}	
			else					
				hItem = m_pMacro->m_hBmp;	

			if( hItem)
			{
				HDC hdcMemory = CreateCompatibleDC(hdc);
				ASSERT(hdcMemory);

				RECT rect = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};
				CControlEx::BltBitmap( hdc, hdcMemory, rect, hItem, CSlot::ITEMCOLORKEY);

				DeleteDC(hdcMemory);
			}
		}

		CControl::OnPaint( hdc, prcClip);
	}

	void CDragControl::ClearMacro()
	{
		if( m_pMacro)
		{
			m_pMacro->UnRef();
			m_pMacro = 0;
			m_nIID = 0;
		}
	}

	void CDragControl::SetMacro( DWORD dwMacro)
	{
		if( m_pMacro && m_pMacro->m_dwKey == dwMacro)
			return;

		ClearMacro();

		m_pMacro = KMacro::FindMacro( dwMacro);
		if( m_pMacro) {
			m_pMacro->Ref();
		}

		InvalidateRect();
	}

	void CDragControl::SetIID( int nIID)
	{
		m_nIID = nIID;
	}


	class CClipDC : public Control::CDC
	{
	public:
		CClipDC( LPRECT pRect) { CopyRect( &m_rcTone, pRect);}
	private:
		void UpdateTexture(LPRECT pRect) {
			POINT pt = { pRect->left - m_pt.x, pRect->top - m_pt.y };
			SIZE  size = { pRect->right - pRect->left, pRect->bottom - pRect->top };

			if (size.cx == 0 || size.cy == 0 || m_pBits == 0)
				return;
			DWORD *pBits = m_pBits + pt.y * m_size.cx + pt.x;
			int width = m_size.cx - size.cx;

			D3DLOCKED_RECT d3dlr;
			RECT  rect = {pt.x, pt.y, pt.x + size.cx, pt.y + size.cy};
			HRESULT hr = m_pTexture->LockRect( 0, &d3dlr, &rect, 0 );

			if( SUCCEEDED( hr)) {
				BYTE* pDstRow;
				pDstRow = (BYTE*)d3dlr.pBits;
				WORD* pDst;
				int x, y;

				for( y = size.cy; --y >= 0; )
				{
					pDst = (WORD*)pDstRow;
					for( x = size.cx; --x >= 0; )
					{
						DWORD bit = *pBits++;
						if ((bit & 0xffffff) == m_xrgbColorKey) {

							POINT ptCur = { size.cx - x - 1 + pt.x, size.cy - y - 1 + pt.y};
							if( PtInRect( &m_rcTone, ptCur))
								*pDst++ = m_argbColor;	// transparent
							else 
								*pDst++ = 0;
						}
						else {
							*pDst++ = (WORD) (0xf000 | ((bit & 0x00f00000) >> 12) | 
								((bit & 0x0000f000) >> 8) | ((bit & 0x000000f0) >> 4)); 
						}
					}
					pDstRow += d3dlr.Pitch;
					pBits += width;
				}
				m_pTexture->UnlockRect(0);	
			}
		}

		RECT m_rcTone;
	};

	Control::CDC* CMovableControl::OnCreateDC()
	{
		Control::CDC *pDC = new CClipDC( &m_rcInfo);
		POINT pt = m_ptWindow;
		SIZE size = m_sizeWindow;
		pDC->Create(this, pt, size, m_dwBackgroundColor, RGB(255, 255, 0));
		return pDC;
	}

	BOOL CMovableControl::Create()
	{
		RECT rc = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};
		BOOL bRet = CControl::Create( Control::CContext::GetRoot(), &rc, OVERLAPPED);
		if( !bRet)
			return FALSE;

#ifdef	GAME
		CreateDC();
#endif

		return TRUE;
	}


	// CButton

	void CButton::Create( CControl* pctrParent, int x, int y, LPCTSTR pName, int nImage
        )
	{
		m_nImageID = nImage;
		m_szName = pName;
		m_szTip = "";

		RECT rc = { x, y, x + KControlDecorator::GetSize( nImage).cx, y + KControlDecorator::GetSize( nImage).cx};

		CControl::Create( pctrParent, &rc);
	}

	void CButton::OnPaint(HDC hdc, LPRECT prcClip)
	{

		if (m_nImageID)
			KControlDecorator::DrawBitmap( hdc, m_ptWindow.x, m_ptWindow.y, m_nImageID, prcClip, m_nColorKey);


		CControl::OnPaint( hdc, prcClip);
	}

	void CButton::OnLButtonDown( POINT pt, WPARAM wParam)
	{

		SetCapture();
	} 

	void CButton::OnLButtonUp( POINT pt, WPARAM wParam)
	{

		if( m_pctrParent)
			m_pctrParent->OnMessage( CM_BUTTON_CLICK, this);

		ReleaseCapture();
	}

	void CButton::OnMouseMove(POINT pt, WPARAM wParam)
	{		

		KGameSys::SetToolTip( m_szTip.c_str());
	}


	void CButton::SetTip( char* szTip)
	{
		m_szTip = szTip;
	}


	// CSlot

	CSlot::~CSlot()
	{
		ClearMacro();
	}

	void CSlot::ClearMacro()
	{
		if ( m_pMacro )
		{
			m_pMacro->UnRef();
			m_pMacro = 0;
			m_nItemID = CItemInfo::INVALIDITEMID;
		}
	}

    void CSlot::Create( CControl* pctrParent , int x, int y, int nClass, int nID)
	{
		m_fPutOnItemTime = 0.0f;

		m_nClass = nClass;
		m_nID = nID;

		m_ptWindow.x = x;
		m_ptWindow.y = y;
		if( m_nClass == SKILL_BUFF)
		{
			m_sizeWindow.cx = 24;
			m_sizeWindow.cy = 24;
			m_bDisabled = TRUE;
		}
		else if( m_nClass == TIPSYSTEM)
		{
			m_sizeWindow.cx = LAYOUT_ICON_SIZE;
			m_sizeWindow.cy = LAYOUT_ICON_SIZE;
			m_bDisabled = TRUE;
		}
		else
		{
			m_sizeWindow.cx = LAYOUT_ICON_SIZE;
			m_sizeWindow.cy = LAYOUT_ICON_SIZE;
		}

		RECT rc = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};

		CControl::Create( pctrParent, &rc, 0);

	}

	void CSlot::SetMacro( DWORD dwIndex)
	{
		ClearMacro();
		m_pMacro = KMacro::FindMacro( dwIndex);
		if( m_pMacro)
			m_pMacro->Ref();
	}

	void CSlot::SetMacro( BYTE byClass, DWORD dwIndex)
	{
		DWORD dwKey = KMacro::CMacroBase::MakeKey( byClass, dwIndex);
		SetMacro( dwKey);
	}

	extern HFONT g_hFont;

	void CSlot::OnPaint(HDC hdc, LPRECT prcClip)
	{
		m_rcClip.left = m_ptWindow.x;
		m_rcClip.top = m_ptWindow.y;
		m_rcClip.right = m_ptWindow.x + m_sizeWindow.cx;
		m_rcClip.bottom = m_ptWindow.y + m_sizeWindow.cy;

		RECT rcClip;

		if( !IntersectRect( &rcClip, &m_rcClip, prcClip))
			return;

		HBITMAP hBG = m_bg.GetBitmap();
		HBITMAP hItem = 0;

		if( m_pMacro)
		{	
			// 아이템중 알(둔갑술) 아이템은 아이템 그림이 여러장이므로
			// 알을 레벨에 맞는 그림으로 보여줘야한다.
			if( m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM))
			{
				KMacro::CItem* pItem = ( KMacro::CItem*) m_pMacro;
				if( pItem->m_nBigClass == IC_TRANSFORM)
				{
					CItemInfo *pInfo = KMainCharInfo::FindItemFromIID(m_nItemID);
					if( pInfo == NULL) 
						pInfo = KMainCharInfo::FindTmpItemFromIID(m_nItemID);					

					if( pInfo)
					{
						if( 1 <= pInfo->byMaxEnd && pInfo->byMaxEnd <= 10)						
							hItem = m_pMacro->m_hBmp;						
						else if( 11 <= pInfo->byMaxEnd && pInfo->byMaxEnd <= 20)						
							hItem = m_pMacro->m_hBmpEX[0];						
						else if( 21 <= pInfo->byMaxEnd && pInfo->byMaxEnd <= 30)						
							hItem = m_pMacro->m_hBmpEX[1];						
						else if( 31 <= pInfo->byMaxEnd)						
							hItem = m_pMacro->m_hBmpEX[2];						
					}
					else			
						hItem = m_pMacro->m_hBmp;
				}
				else
					hItem = m_pMacro->m_hBmp;
			}
			else if( m_pMacro->IsType( KMacro::CMacroBase::MT_SKILLBUFF))
			{
				KMacro::CSkillBuff* pSkillBuff = ( KMacro::CSkillBuff*) m_pMacro;
				if( pSkillBuff && pSkillBuff->IsDrawSkillBuff())				
					hItem = m_pMacro->m_hBmp;
			}
			else
				hItem = m_pMacro->m_hBmp;
		}
		
		if( m_nClass != SKILL_BUFF && m_nClass != TIPSYSTEM)
		{
			HPEN hPen = SelectPen( hdc, KControlDecorator::m_hEdge1);

            // 슬롯 의 에지 를 그린다.
			RECT rc = { m_ptWindow.x - 1, m_ptWindow.y - 1, m_ptWindow.x + m_sizeWindow.cx + 1, m_ptWindow.y + m_sizeWindow.cy + 1};
			Control::DrawBox( hdc, &rc, prcClip);
			SelectPen( hdc, hPen);            
		}

		if( hBG || hItem)
		{
			RECT rect = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};

			HDC hdcMemory = CreateCompatibleDC(hdc);
			ASSERT(hdcMemory);

			if( hBG)
				CControlEx::BltBitmap( hdc, hdcMemory, rect, hBG, ITEMCOLORKEY);

			if( hItem)
			{
				CControlEx::BltBitmap( hdc, hdcMemory, rect, hItem, ITEMCOLORKEY);
			}

			DeleteDC(hdcMemory);
		}

		if( m_nClass != SKILL_BUFF && m_nClass != TIPSYSTEM)
		{
			// 선택된게 1개 이상일때?
			if( m_nSelCount > 0)
			{
				HFONT hFont = SelectFont( hdc, KControlDecorator::m_hFont);
				COLORREF nColor = SetTextColor( hdc, RGB( 255, 255, 255) );
				int bk = SetBkMode( hdc, TRANSPARENT);

				char buf[ MAX_PATH];

				if( m_nSelCount > 999)
					sprintf( buf, "...");
				else
					sprintf( buf, "%d", m_nSelCount);

				Control::TextOut(
					hdc,
					m_ptWindow.x + 3,
					m_ptWindow.y + 3,
					buf,
					strlen( buf));

				SelectFont( hdc, hFont);
				SetTextColor( hdc, nColor);
				SetBkMode( hdc, bk);
			}
		}

		CControl::OnPaint( hdc, &rcClip);
	}

	void CSlot::OnPaint()
	{
		CControl::OnPaint();

		if( m_pMacro && (m_pMacro->IsType( KMacro::CMacroBase::MT_SKILL) || m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM))) {

			float fRate;
			BOOL bFlag = FALSE;
			BOOL bSlotEff_Protected = FALSE;
			if( m_pMacro->IsType( KMacro::CMacroBase::MT_SKILL)) 
			{
				KMacro::CSkill* pSkill = ( KMacro::CSkill*) m_pMacro;

                // 현재  쿨타임 상태에 들어가 있다면 시간을 구한다.
				if( pSkill && pSkill->WantShowTimer())
				{
					bFlag = TRUE;
					fRate = pSkill->GetDelayAmount();
				}

				if( pSkill && pSkill->GetPileSkillType() == 1)
				{
					bFlag = TRUE;
					pSkill->SetPileCount( KGameSys::m_byMortal);
					fRate = pSkill->GetPileCount();
				}
			}
			else if( m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM)) 
			{
				KMacro::CItem* pItem = ( KMacro::CItem*) m_pMacro;	

                // 현재  쿨타임 상태에 들어가 있다면 시간을 구한다.
				if( pItem && pItem->WantShowTimer())
				{
					bFlag = TRUE;
					fRate = pItem->GetDelayAmount();
				}	

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
				CItemInfo *pInfo = KMainCharInfo::FindItemFromIID(m_nItemID);
				if( pInfo)
				{
					if( pInfo->wInfo & ITEM_PROTECTED)
						bSlotEff_Protected = TRUE;
				}
#else
				CItemInfo *pInfo = KMainCharInfo::FindItemFromIID(m_nItemID);
				if( pInfo)
				{
					if( pInfo->byInfo & ITEM_PROTECTED)
						bSlotEff_Protected = TRUE;
				}
#endif 			
			}

			RECT rcClip;
			RECT rcDraw;
			rcDraw.left   = m_ptWindow.x;
			rcDraw.top    = m_ptWindow.y;
			rcDraw.right  = m_ptWindow.x+32;
			rcDraw.bottom = m_ptWindow.y+32;
			if( m_pctrParent)
			{
				if( !IntersectRect( &rcClip, &rcDraw, &m_pctrParent->m_rcClip))
					return;
			}

            // 슬롯의 프로텍트가 걸려 있다면 광채(?) 효과를 낸다
			if( bSlotEff_Protected)
			{
				float fLeft, fRight;

				// 기본 Count는 0.1초마다 하지만 다시 Count가 0으로 가면 0.5초후에 다시 Count 한다. 
				unsigned int nTickTime = 100;
				if( m_nSlotEffect_Count == 0)
					nTickTime = 500;

				if( GetTickCount() - m_nSlotEffect_Time > nTickTime)
				{
					m_nSlotEffect_Time = GetTickCount();

					m_nSlotEffect_Count++;
					if( m_nSlotEffect_Count >= CSlotEffect::EFF_FRAME)
						m_nSlotEffect_Count = 0;
				}
				fLeft = (float)(100.0f/(float)CSlotEffect::EFF_IMGTOTALSIZE * CSlotEffect::EFF_SIZE * m_nSlotEffect_Count)/100.0f;
				fRight = (float)(100.0f/(float)CSlotEffect::EFF_IMGTOTALSIZE * CSlotEffect::EFF_SIZE * (m_nSlotEffect_Count+1))/100.0f;				

				CTexture* pTexture = g_SlotEffect.GetSlotEffTexture( CSlotEffect::EFF_SLOT_00);
                
				if( pTexture)
				{
					FillRectClipWithD3D( 
						(float)rcDraw.left, 
						(float)rcDraw.top, 
						(float)rcDraw.right,
						(float)rcDraw.bottom,
						(float)fLeft, 
						(float)0.0f, 
						(float)fRight, 
						(float)1.0f,					
						D3DCOLOR_ARGB( 255, 255, 255, 255), 
						pTexture->m_pTexture,
						0.0f,
						TRUE);
				}
			}

			if( bFlag) 
            {

				const float fX = float( m_ptWindow.x);
				const float fY = float( m_ptWindow.y);
				const float fSize = float( m_sizeWindow.cx);
				const float fHalfSize = fSize * 0.5f;

				D3DXVECTOR4 vBuffer[ 7] = 
                {
					    D3DXVECTOR4( fX	+ fHalfSize	, fY + fHalfSize	, 0.9f, 1.0f),
						D3DXVECTOR4( fX + fHalfSize	, fY + fHalfSize	, 0.9f, 1.0f),
						D3DXVECTOR4( fX + fHalfSize	, fY				, 0.9f, 1.0f),
						D3DXVECTOR4( fX + fHalfSize	, fY				, 0.9f, 1.0f),
						D3DXVECTOR4( fX + fHalfSize	, fY				, 0.9f, 1.0f),
						D3DXVECTOR4( fX + fHalfSize	, fY				, 0.9f, 1.0f),
						D3DXVECTOR4( fX + fHalfSize	, fY				, 0.9f, 1.0f),
				};

				D3DXVECTOR4 vStatic[ 4] = 
                {
					    D3DXVECTOR4( fX + fSize		, fY				, 0.9f, 1.0f),
						D3DXVECTOR4( fX + fSize		, fY + fSize		, 0.9f, 1.0f),
						D3DXVECTOR4( fX				, fY + fSize		, 0.9f, 1.0f),
						D3DXVECTOR4( fX				, fY				, 0.9f, 1.0f),
				};

				int nTail = 0;

				const float foct = 0.125;
				D3DXVECTOR4& v = vBuffer[ 1];

				float fdx = cos(D3DX_PI / 2 - fRate * D3DX_PI * 2);
				float fdy = sin(D3DX_PI / 2 - fRate * D3DX_PI * 2);
				float feqa = ( fdx == 0.0f)? 1.0f : fdy / fdx;

				int nVertices;

				if( fRate < foct) 
                {
					nVertices = 7;
					v.x += fHalfSize / feqa;
					v.y -= fHalfSize;
				} 
                else if ( fRate < foct * 3) 
                {
					nVertices = 6;
					v.x += fHalfSize;
					v.y -= fHalfSize * feqa;
				} 
                else if( fRate < foct * 5) 
                {
					nVertices = 5;
					v.x += -fHalfSize / feqa;
					v.y -= -fHalfSize;
				}
                else if( fRate < foct * 7) 
                {
					nVertices = 4;
					v.x += -fHalfSize;
					v.y -= -fHalfSize * feqa;
				} 
                else 
                {
					nVertices = 3;
					v.x += fHalfSize / feqa;
					v.y -= fHalfSize;
				}

				int i;
				for( i = 0; i < ( nVertices - 3); ++i)
					vBuffer[ i + 2] = vStatic[ 7 - nVertices + i];

				XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, FALSE);
				XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE);
				XSystem::m_pDevice->SetRenderState( D3DRS_ZENABLE, FALSE);
				XSystem::m_pDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 128, 0,0,0));
				XSystem::m_pDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE);

				XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
				XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TFACTOR );
				XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
				XSystem::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR );
				XSystem::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );

				XSystem::m_pDevice->SetFVF( D3DFVF_XYZRHW);

#   ifdef _USE_DRAWPRIMITIVEUP
				XSystem::m_pDevice->DrawPrimitiveUP( D3DPT_TRIANGLEFAN, nVertices - 2, vBuffer, sizeof( D3DXVECTOR4));
#   else
				DrawPrimitiveUPTest( D3DPT_TRIANGLEFAN, nVertices - 2, vBuffer, sizeof( D3DXVECTOR4), sizeof( D3DXVECTOR4) * nVertices);
#   endif

				XSystem::m_pDevice->SetRenderState( D3DRS_LIGHTING, TRUE);
				XSystem::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, FALSE);
				XSystem::m_pDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_CCW);
				XSystem::m_pDevice->SetRenderState( D3DRS_ZENABLE, TRUE);
			}
		}
		else if( m_pMacro && m_pMacro->IsType( KMacro::CMacroBase::MT_SKILLBUFF))
		{
			KMacro::CSkillBuff* pSkillBuff = ( KMacro::CSkillBuff*) m_pMacro;
			if( pSkillBuff)
			{
				// 버프 아이콘을 점멸 체크
				if( pSkillBuff->ChkDrawSkillBuff())
					InvalidateRect();

				// 버프 아이콘을 툴팁 체크
				if( pSkillBuff->IsDrawToolTip())
				{
					std::string tip;
					m_pMacro->GetToolTipString( tip);
					KGameSys::SetToolTip( tip.c_str() );
				}
			}
		}
	}


	void CSlot::OnLButtonDown(POINT pt, WPARAM wParam)
	{
		TRACE( "CSLOT BUTTON DOWN\n");

		if( m_nClass == WEAR_INVENTORY ||
			m_nClass == INVENTORY ||
			m_nClass == QUICKSLOT ||
			m_nClass == MAINBAR ||
			m_nClass == SKILL_BALDONG ||
			m_nClass == SKILL_JUKYONG ||
			m_nClass == SKILL_HANGDONG || 
			m_nClass == SKILL_SHINSU ||
			m_nClass == QUICKSLOT_SEL ||
			m_nClass == SKILL_BUFF || 
			m_nClass == ITEM_MIXING)		// 드래그 가능한 슬롯
			SetCapture();

		m_pt = pt;
	}

    //! 소모성 아이템 사용시
	void CSlot::OnUseItem()
	{
        // 특정 상태일때 아이템 사용금지( 장사중..)
		if( KWindowCollector::Find( "bazaa") ||				// 좌판
			KWindowCollector::Find( "store2") ||			// 상점
			KWindowCollector::Find( "storehonor") ||		// 명예 상점
			KWindowCollector::Find( "guildmsgbox")) return;	// 길드

        // 움직일 수 없다면? 죽은상태나 기타 상태일때 인듯!!!
		if( !KGameSys::IsMovable()) return;

        // 매크로가 존재하고 매크로가 사용가능한 매크로라면
		if( m_pMacro && m_pMacro->IsUseable())
		{
            // 현재 슬롯의 등급이 아래와 같다면 사용할 수 없다.
			switch( m_nClass)
			{
				case CSlot::STORE:
				case CSlot::STOREBUY:
				case CSlot::STORESELL:
				case CSlot::TRADE_UPLOAD:
				case CSlot::TRADE_PARTNERSLOT:
				case CSlot::TRADE_MYSLOT:
				case CSlot::BAZAA_MYSLOT:
				case CSlot::BAZAA_SELL:
				case CSlot::TIPSYSTEM:
					return;
			}

            // 유저 캐릭터가 존재하며 유저 상태가 죽지 않았을때
			if( CGame_Character::m_Master && !CGame_Character::m_Master->m_iDie)
			{
				KMacro::CItem* pItem = (KMacro::CItem*)m_pMacro;

                // 현재 아이템이 쿨타임이 안된다면 사용할 수 없다!
				if( pItem && !pItem->WantShowTimer())
				{
                    // 현재 캐릭터 상태가 낚시중
                    //                    상점중
                    //                    요리중 이 아닐때
					if( !( KMainCharInfo::m_dwGState & CGS_FISH) &&
						!( KMainCharInfo::m_dwGState & CGS_ONSTALL) &&
						!( KMainCharInfo::m_dwGState & CGS_COOKING))
					{
						if( pItem->m_byLimitLevel > KMainCharInfo::m_byLevel)
						{
							KGameSys::AddInfoMessage( KMsg::Make( 696, pItem->GetItemName()).c_str(), KGameSys::TEXTCOLOR_FAILED);
							return;
						}

						if( pItem->m_nSmallClass == ISC_REFRESH && pItem->m_byLimitLevel > KMainCharInfo::m_byLevel)
						{
							KGameSys::AddInfoMessage( KMsg::Make( 696, pItem->GetItemName()).c_str(), KGameSys::TEXTCOLOR_FAILED);
							return;
						}

						// 우선 자객탈만 직업을 보도록 한다.
						if( pItem->GetIndex() == 658 ||
							pItem->GetIndex() == 659 ||
							pItem->GetIndex() == 660)
						{
							if( KMainCharInfo::m_byJob != pItem->m_byLimit)
							{
								KGameSys::AddInfoMessage( KMsg::Make( 696, pItem->GetItemName()).c_str(), KGameSys::TEXTCOLOR_FAILED);
								return;
							}
						}
                        // 금 복주머니(663) 은 복주머니(664)  처리
						if (pItem->GetIndex() == 663 || pItem->GetIndex() == 664)
						{	// 금.은 복주머니이인지 확인 금주머니 = 0, 은주머니 1 을 전달한다. 
							KGameSys::BeginProductionbar(KGameSys::LUCKY_BAG, (BYTE)(pItem->GetIndex() - 663));
							return;
						}

                        // 금단지(689) 은단지(690)  처리
						if (pItem->GetIndex() == 689 || pItem->GetIndex() == 690)
						{	// 금단지 은단지 (복주머니와 똑같이 돌아간다)
							KGameSys::BeginProductionbar(KGameSys::LUCKY_POT, (BYTE)(pItem->GetIndex() - 689));
							return;
						}

                        // 사용한 아이템이 버프 아이템 이라면 메시지를 출력한다.
						if (KGameSys::Chk_BuffItemUse(pItem->GetIndex()))
						{
							KGameSys::AddInfoMessage( KMsg::Make( 696, pItem->GetItemName()).c_str(), KGameSys::TEXTCOLOR_FAILED);
							return;
						}
		
						// 살아있는 상태에서 부활 주문서를 사용할 수 없다.
						if (pItem->m_byRevivalPer != 0)
						{
							KGameSys::AddInfoMessage( KMsg::Make( 769, pItem->GetItemName()).c_str(), KGameSys::TEXTCOLOR_FAILED);
							return;
						}

                        
                        KSocket::WritePacketAutoCrc(C2S_USEITEM, "d", m_nItemID);
					}
				}
			}//end if(유저가 살아있는 상태)
            // 유저 캐릭터가 존재하며 유저 상태가 죽은 상태 일때            
			else if( CGame_Character::m_Master && CGame_Character::m_Master->m_iDie)
			{
				KMacro::CItem* pItem = ( KMacro::CItem*) m_pMacro;
				if( pItem && !pItem->WantShowTimer())
				{
					// 부활 주문서인지 확인
					if( pItem->m_byRevivalPer != 0)
					{
						KWindowCollector::MBox( KMsg::Make( 768, pItem->GetItemName(), 100 - pItem->m_byRevivalPer).c_str(), MB_YESNO, KWindowCollector::ACTION_USEREVIVEITEM, m_nItemID);
					}
				}
			}//end else(유저 죽은 상태)
		}//end if(매크로가 사용 가능한 상태)
	}//end fun

	/**
	 *  모든 아이템의 딜레이 시간을 초기화 시킨다?
     *  제너럴 쿨타임인듯
	 * \param pItem 동일화 할 아이템?
	 */
	void CSlot::OnSetDelayTiem_AllUseItem(KMacro::CItem* pItem)
	{
		for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i) {						
			CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
			KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
			if( !pItemDB)	
				continue;

			if( pItemDB->IsUseable())
			{			
				pItemDB->SetCoolTime( pItem->m_nCoolTime);
				pItemDB->BeginDelayTimer();
			}
		}
	}

	void CSlot::OnRButtonUp(POINT pt, WPARAM wParam)
	{
		//ReleaseCapture();	
		if( pt.x == m_pt.x && pt.y == m_pt.y)
			OnUseItem();
	}

	void CSlot::OnRButtonDown(POINT pt, WPARAM wParam)
	{
		TRACE( "CSLOT BUTTON DOWN\n");
		//SetCapture();
		m_pt = pt;
	}

	void CSlot::OnLButtonUp(POINT pt, WPARAM wParam)
	{
		TRACE( "CSLOT BUTTON UP\n");


		KGameSys::SetDrag( -1);

		CControl *pControl = Control::CContext::ControlFromPoint(pt);

        // 컨트롤이 존재하고 루트가 아닐때
		if( pControl && pControl != &Control::CContext::m_ctrRoot)
		{
			if( pt.x == m_pt.x && pt.y == m_pt.y && m_pMacro) 
            {
				if( m_pMacro->IsType( KMacro::CMacroBase::MT_SYSTEM) || 
					m_pMacro->IsType( KMacro::CMacroBase::MT_SKILLBUFF) ||
					m_pMacro->IsType( KMacro::CMacroBase::MT_SKILL) && m_nClass == QUICKSLOT )
					m_pMacro->OnLButtonClk();
			} 
            else 
            {
				m_sDragInfo.m_pFromSlot = this;
				pControl->OnDrop();


			}
		}
		else if( !PtInRect( &m_rcClip, pt) && ( m_nClass == QUICKSLOT || m_nClass == QUICKSLOT_SEL))
		{
			ClearMacro();
		}
		else if( m_nClass == INVENTORY)
		{
			// 영문서버에서는 캐릭터 레벨 11이상이 아니면 아이템을 버리거나 거래를 할 수 없다.

			if( KGameSys::ChkCountryCode( KGameSys::ENG) && KMainCharInfo::m_byLevel <= 10)
			{
				KGameSys::AddInfoMessage( KMsg::Make(898, 11).c_str(), KGameSys::TEXTCOLOR_FAILED);				
			}
            else
            {
                //#0005 캐쉬 아이템 드랍 금지 안내
                //11~31까지 현금 아이템을 드랍할 수 없다.
                CItemInfo* pInfo = KMainCharInfo::FindItemFromIID(m_nItemID);

				if ( pInfo == NULL )
				{
					return;
				}

			    {
				    if( pInfo && m_pMacro) {
					    if( !( KMainCharInfo::m_dwGState & CGS_ONSTALL) && !KWindowCollector::Find( "bazaa"))		
						    KWindowCollector::MoveItemDlg( KWindowCollector::MOVEITEM_DROP, m_nItemID, pInfo->wIndex, pInfo->nNum);
				    }
			    }
            }
		}

		if( m_pctrParent && m_pt.x == pt.x && m_pt.y == pt.y)
			m_pctrParent->OnMessage( CM_SLOT_CLICK, this);

		ReleaseCapture();

		InvalidateRectScreen( &m_rcClip);
	}

	void CSlot::SetSelectCount( int nSel) 
	{
		if( m_nSelCount != nSel) {
			if( nSel > 0)
				m_bg.Load( "bg_sel");
			else
				m_bg.Reset();

			m_nSelCount = nSel;
		}

		InvalidateRectScreen( &m_rcClip);
	}

	void CSlot::SetSelectWear( int nSel) 
	{
		if( m_nSelWear != nSel) {
			if( nSel > 0)
				m_bg.Load( "bg_wear");
			else
				m_bg.Reset();

			m_nSelWear = nSel;
		}

		InvalidateRectScreen( &m_rcClip);
	}

	void CSlot::SetSelectPrice( int nSel)
	{
		m_nSelPrice = nSel;
	}

    /*
    ******************************************************************

    함    수    명 : Run

    설          명 : 슬롯의 내용물을 실행 시키는 역할
                     칼에서는 xmacro라는 매니저를 통해 슬롯의 내용물을 실행

    ******************************************************************
    */
	void CSlot::Run() // DEF_S34_DIOB_080424_26
	{
		if ( NULL == m_pMacro
            )
			return;

		switch( m_pMacro->GetType())
		{
        // 매크로의 타입이 스킬또는 시스템이라면
		case KMacro::CMacroBase::MT_SKILL:
		case KMacro::CMacroBase::MT_SYSTEM:
			m_pMacro->OnLButtonClk();
			break;

        // 매크로의 타입이 아이템이라면
		case KMacro::CMacroBase::MT_ITEM:
			{
                // 장착 가능한 것과 소모성아이템을 분류해 놓은 듯
				OnPutOnOff();
				OnUseItem();
			}
			break;
		}
	}

	void CSlot::OnLButtonDblClk( POINT pt, WPARAM wParam)
	{
		if( IsStore( m_nClass) )
			; // OnBuy();
		else if( m_nClass == INVENTORY && KWindowCollector::Find( "store"))
			; // OnSell();
		else
			OnPutOnOff();
	}

    /*
    ******************************************************************

    함    수    명 : OnPutOnOff

    설          명 : 퀵슬롯의 아이템을 풋 & 온 오프,,, 입거나 혹은 벗거나;;

    ******************************************************************
    */
	void CSlot::OnPutOnOff()
	{
		if( !m_pMacro)
			return;

		CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( m_nItemID);
		if( NULL == pItemInfo)
			return;

			
		KMacro::CItem* pItem = KMacro::FindItem( pItemInfo->wIndex );
		if( pItem->m_nBigClass == IC_WEAPON )
		{
            // 무기교체 주기 5초로 설정            
            if( GetTickCount() - m_fPutOnItemTime < 5000)
			{
				KGameSys::AddInfoMessage( KMsg::Make( 696, pItem->GetItemName()).c_str(), KGameSys::TEXTCOLOR_FAILED); // DEF_THIEF_DIOB_081002
                return;
            }
		}
	
        // 입혀진 인벤토리나 인벤토리나 퀵슬롯에 존재하며 입을수 있는 아이템일때
		if( ( m_nClass == WEAR_INVENTORY || m_nClass == INVENTORY || m_nClass == QUICKSLOT) && m_pMacro->IsWearable() ) 
		{
			if( !m_pMacro)
				return;
			if( !m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM))
				return;

			BYTE byLimit = ( ( KMacro::CItem*) m_pMacro )->m_byLimit;

			// -1은 직업 제한 없음
			if( byLimit != 100 && byLimit != KMainCharInfo::m_byJob)
				return;

			// 둔갑술중에는 '알'아이템을 착용및 해제를 못한다.
			KMacro::CItem* pSrc = ( KMacro::CItem*)m_pMacro;
			if( (CGame_Character::m_Master->m_dwGState & CGS_ONTRANSFORM) && pSrc->m_nBigClass == IC_TRANSFORM)
				return;

			// 깃발 아이템을 착용할려면 길드 문장이 있어야 한다.		
			if( pSrc->m_nSmallClass == ISC_STANDARD && CGame_Character::m_Master->m_flagMarkIndex == 0)
			{
				if( pItemInfo->wIndex != 558 && pItemInfo->wIndex != 559 && pItemInfo->wIndex != 654 && pItemInfo->wIndex != 655 && 
					pItemInfo->wIndex != 656)
				{
					KWindowCollector::MBox( 825, MB_OK);
					return;
				}
			}

			if( pItemInfo->IsWearItem()) {
                KSocket::WritePacketAutoCrc(C2S_PUTOFFITEM, "d", m_nItemID);
				if( pItem->m_nBigClass == IC_WEAPON )
				{
                    m_fPutOnItemTime = static_cast<float>(GetTickCount());
				}

				KMainCharInfo::t_itemInfo::iterator it;
				for( it = KMainCharInfo::m_vItemInfo.begin();
					it != KMainCharInfo::m_vItemInfo.end(); 
					++it) 
				{
					if( m_nItemID == (*it).nIID)
					{
						CItemInfo rInfo = (*it);						
						KMainCharInfo::m_vItemInfo.erase( it);
						KMainCharInfo::m_vItemInfo.insert( KMainCharInfo::m_vItemInfo.end(), rInfo);
						break;
					}
				}				
            } else {	
				// 알(둔갑술) 아이템은 캐릭터 레벨 15이상이 되어야 한다.
				CItemInfo *pInfo = KMainCharInfo::FindItemFromIID( m_nItemID);
				if( pSrc->m_nBigClass == IC_TRANSFORM && KMainCharInfo::m_byLevel < pInfo->byMaxEnd)
					return;

				if( pSrc->m_nSmallClass == ISC_MASK && KMainCharInfo::m_byLevel < pInfo->byMaxEnd)
					return;

				// 양손검 과 방패는 바로 바꿔서 착용할 수 없다.
				//(양손검 착용시 방패를 착용하고 있으면 양손검 착용 불가)
				//(방패 착용시 양손검을 착용하고 있으면 방패 착용 불가)
				KMainCharInfo::t_itemInfo::iterator it;					
				for( it = KMainCharInfo::m_vItemInfo.begin(); it != KMainCharInfo::m_vItemInfo.end(); ++it) // 인벤에서 아이템을 더블클릭했을때...( diob)
				{
					CItemInfo rInfo = (*it);
					KMacro::CItem* pDest = KMacro::FindItem( rInfo.wIndex);
					if( pDest && rInfo.IsWearItem())
					{
						if( pSrc->m_nSmallClass == ISC_SWORD2HAND)
						{
							if( pDest->m_nSmallClass == ISC_SHIELD)
							{									
								KWindowCollector::MBox( 736, MB_OK);
								return;
							}				
						}
						else if( pSrc->m_nSmallClass == ISC_SHIELD)
						{
							if( pDest->m_nSmallClass == ISC_SWORD2HAND)
							{									
								KWindowCollector::MBox( 737, MB_OK);
								return;
							}	
						}
					}
				}
			
				for( it = KMainCharInfo::m_vItemInfo.begin(); it != KMainCharInfo::m_vItemInfo.end(); ++it) // 인벤에서 아이템을 더블클릭했을때...( diob)
				{
					CItemInfo rInfo = (*it);
					KMacro::CItem* pDest = KMacro::FindItem( rInfo.wIndex);
					if( pDest && rInfo.IsWearItem())
					{
						BOOL bPutoff = FALSE;
						// 양손검이면서 방패를 착용하고 있지 않은 상태에서...
						if( pSrc->m_nSmallClass == ISC_SWORD2HAND)
						{
							// 한손검만 착용하고 있으면 한손검은 벗고...
							if( pDest->m_nSmallClass == ISC_SWORD)
								bPutoff = TRUE;
						}
						else if( pSrc->m_nSmallClass == ISC_SWORD)
						{
							// 한손검을 착용할때 만약 양손검을 착용하고 있으면 양손검은 벗고...
							if( pDest->m_nSmallClass == ISC_SWORD2HAND)
								bPutoff = TRUE;
						}

						if( pDest->m_nBigClass == pSrc->m_nBigClass && pDest->m_nSmallClass == pSrc->m_nSmallClass)
						{
							bPutoff = TRUE;
						}

						if( bPutoff)
						{
                            KSocket::WritePacketAutoCrc(C2S_PUTOFFITEM, "d", rInfo.nIID);

							if( pItem->m_nBigClass == IC_WEAPON )
							{
								m_fPutOnItemTime = static_cast<float>(GetTickCount());
							}
							
							KMainCharInfo::m_vItemInfo.erase( it);
							KMainCharInfo::m_vItemInfo.insert( KMainCharInfo::m_vItemInfo.end(), rInfo);
							break;								
						}
					}
				}				
                KSocket::WritePacketAutoCrc(C2S_PUTONITEM, "d", m_nItemID);

				if( pItem->m_nBigClass == IC_WEAPON )
				{
					m_fPutOnItemTime = static_cast<float>(GetTickCount());
				}
	
				for( it = KMainCharInfo::m_vItemInfo.begin(); it != KMainCharInfo::m_vItemInfo.end(); ++it) // 인벤에서 아이템을 더블클릭했을때...( diob)
				{
					if( m_nItemID == (*it).nIID)
					{
						CItemInfo rInfo = (*it);
						KMainCharInfo::m_vItemInfo.erase( it);
						KMainCharInfo::m_vItemInfo.insert( KMainCharInfo::m_vItemInfo.end(), rInfo);
						break;
					}
				}
			}
		}
	}

	void CSlot::OnBuy()
	{
		if( m_pMacro && m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM))
			KWindowCollector::MoveItemDlg( KWindowCollector::MOVEITEM_BUY, 0, m_pMacro->GetIndex(), 999);
	}

	void CSlot::OnSell()
	{
		CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( m_nItemID);
		if( pItemInfo) {
			if( m_pMacro && m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM))
				KWindowCollector::MoveItemDlg( KWindowCollector::MOVEITEM_SELL, m_nItemID, m_pMacro->GetIndex(), pItemInfo->nNum);
		}
	}

	BOOL CSlot::OnDrop()
	{
		int nFromClass = m_sDragInfo.m_pFromSlot->m_nClass;
		CSlot* pFromSlot = m_sDragInfo.m_pFromSlot;
		
		if(  (KMainCharInfo::m_dwGState & CGS_PRAY) || (KMainCharInfo::m_dwGState & CGS_PRAYCASTING ) )
		{
			AddInfoMessage( KMsg::Get(1441), KGameSys::TEXTCOLOR_RED);
			return FALSE;
		}

		if( ( KMainCharInfo::m_dwGState & CGS_ONSTALL)) {
			if( m_nClass == CSlot::QUICKSLOT) {
				if( IsStore( nFromClass))
					return TRUE;

				if( nFromClass == CSlot::QUICKSLOT) {
					std::swap( m_pMacro, m_sDragInfo.m_pFromSlot->m_pMacro);
					std::swap( m_nItemID, m_sDragInfo.m_pFromSlot->m_nItemID);
				} else {
					SetMacro( m_sDragInfo.m_pFromSlot->GetMacro());
					m_nItemID = m_sDragInfo.m_pFromSlot->m_nItemID;
				}

				InvalidateRectScreen( &m_rcClip);
			}
			return TRUE;
		}
		if( KWindowCollector::Find( "bazaa"))
			return TRUE;

		if( IsStore( m_nClass) && nFromClass == INVENTORY)
			; // pFromSlot->OnSell();
		else if( m_nClass == INVENTORY && IsStore( nFromClass))
			; // pFromSlot->OnBuy();
		else if( ( m_nClass == WEAR_INVENTORY && nFromClass == INVENTORY) ||
			( m_nClass == INVENTORY && nFromClass == WEAR_INVENTORY) ) 
		{
			m_sDragInfo.m_pFromSlot->OnPutOnOff();
		}
		else if( m_nClass == CSlot::QUICKSLOT) 
		{
			if( IsStore( nFromClass))
				return TRUE;

			if( nFromClass == CSlot::QUICKSLOT) {
				std::swap( m_pMacro, m_sDragInfo.m_pFromSlot->m_pMacro);
				std::swap( m_nItemID, m_sDragInfo.m_pFromSlot->m_nItemID);
			} else {
				SetMacro( m_sDragInfo.m_pFromSlot->GetMacro());
				m_nItemID = m_sDragInfo.m_pFromSlot->m_nItemID;
			}
		} 
		else if( m_nClass == CSlot::ITEM_MIXING)
		{
			if( IsStore( nFromClass))
				return TRUE;
					

			CItemInfo *pItemInfoFrom = KMainCharInfo::FindItemFromIID(m_sDragInfo.m_pFromSlot->m_nItemID);
			if( pItemInfoFrom == NULL )
				return TRUE;

			if( nFromClass ==  CSlot::INVENTORY )
			{				
				SetMacro( m_sDragInfo.m_pFromSlot->GetMacro());
				m_nItemID = m_sDragInfo.m_pFromSlot->m_nItemID;				
			}
			else if( nFromClass == CSlot::ITEM_MIXING)
			{
				std::swap( m_pMacro, m_sDragInfo.m_pFromSlot->m_pMacro);
				std::swap( m_nItemID, m_sDragInfo.m_pFromSlot->m_nItemID);
			}
			else
				return TRUE;
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "mix");
			if( pView != NULL)							 
				pView->UpdateData();					
			
		}
		else if( m_nClass == CSlot::TRASH && nFromClass == CSlot::INVENTORY) 
		{
			CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( m_sDragInfo.m_pFromSlot->m_nItemID);
			if( pItemInfo && nFromClass == INVENTORY)
			{
				KMacro::CItem* pItemDB = KMacro::FindItem( pItemInfo->wIndex);

				std::string s = KMsg::Make( 104, KMsg::Get( KMsg::T_ITEMNAME, pItemDB->m_nName));
				KWindowCollector::MBox( s.c_str() , MB_YESNO, KWindowCollector::ACTION_TRASH, m_sDragInfo.m_pFromSlot->m_nItemID);
			}
		}
		else if (m_nClass == INVENTORY && nFromClass == INVENTORY)
		{
			CItemInfo *pItemInfoFrom = KMainCharInfo::FindItemFromIID(m_sDragInfo.m_pFromSlot->m_nItemID);
			CItemInfo *pItemInfoTo = KMainCharInfo::FindItemFromIID(m_nItemID);
			if (pItemInfoFrom && pItemInfoTo)
			{
				KMacro::CItem *pItemDBFrom = KMacro::FindItem(pItemInfoFrom->wIndex);
				KMacro::CItem *pItemDBTo = KMacro::FindItem(pItemInfoTo->wIndex);

				if (pItemDBFrom && pItemDBTo)
				{
					if( !KGameSystemChk::ChkSystemKey( KGameSystemChk::ENCHANT))
						return TRUE;

					// 가면은 인챈트를 할 수 없음
					if( pItemDBTo->m_nSmallClass == ISC_MASK)
						return TRUE;

					if( pItemInfoTo->wIndex == 596)
						return TRUE;

					// 인챈트
					if (pItemDBFrom->m_nSmallClass == ISC_CHARM && !pItemInfoTo->IsWearItem() && !( 0xFFF0 & GetAsyncKeyState( VK_SHIFT)))
					{
						int allow = false;	// 연마제...확인
						BOOL bFlag = FALSE;

						// 새로운 인챈트

						// m_byLimitWear는 기존의 프리픽스 붙일경우...inititem에서 정의된 Changeprefix 에 붙은 속성, 기본은 100
						if( pItemDBFrom->m_byLimitWear != 100)
						{
							allow = 1;
							if( pItemDBFrom->m_byLimitWear == IC_ORNAMENT && pItemDBTo->m_nBigClass != IC_ORNAMENT)
								allow = -1;
							else if( pItemDBFrom->m_byLimitWear == IC_WEAPON && pItemDBTo->m_nBigClass != IC_WEAPON)
								allow = -1;
							else if( pItemDBFrom->m_byLimitWear == IC_DEFENSE && pItemDBTo->m_nBigClass != IC_DEFENSE)
								allow = -1;
						}
						else
						{
							bFlag = TRUE;
							// 각인부적이 연마제이면...
							if( pItemDBFrom->m_byProtect)
							{
                                // 신선수를 사용하 였을 경우라도 allow 를 1로 처리한다.
								if (pItemInfoFrom->wIndex == 1062 || pItemInfoFrom->wIndex == 1172)
								{
									if( (pItemInfoTo->wIndex == 1057) || (pItemInfoTo->wIndex == 1058)) 
										allow = 1;
								}
                                // 연마제를 사용할 경우
								else
								{
									if( pItemDBTo->m_nBigClass == IC_DEFENSE || pItemDBTo->m_nBigClass == IC_WEAPON )
										allow = 1;								
									else
										allow = 0;
								}								

							}
							else if( (pItemInfoFrom->wIndex == 1059) || (pItemInfoFrom->wIndex == 1060) || (pItemInfoFrom->wIndex == 1061) || 
								(pItemInfoFrom->wIndex == 1094) || (pItemInfoFrom->wIndex == 1095) )		// 명예 부적일 경우
							{// 아이템이 명예 부적인지 확인후...명예 아이템 각인!!!
								if ( pItemDBTo->m_nBigClass == IC_ORNAMENT )
								{
                                    if( pItemDBTo->m_nSmallClass == ISC_RING || ISC_NECKLACE)
										allow = (int)(pItemDBFrom->m_byCharming & ( CHARMING_XATTACK ));

									if( (pItemInfoFrom->wIndex == 1059)&&(pItemInfoTo->byPrefix == 99) )
									{	// 힘 부적 ->                                         
										allow = -2;
									}
									else if ( (pItemInfoFrom->wIndex == 1060)&&(pItemInfoTo->byPrefix == 106) )
									{
										allow = -2;
									}
									else if ( (pItemInfoFrom->wIndex == 1061)&&(pItemInfoTo->byPrefix == 113) )
									{
										allow = -2;
									}
									else if ( (pItemInfoFrom->wIndex == 1094)&&(pItemInfoTo->byPrefix == 120) )
									{	// 지혜 -> 프리픽스 맥스 지혜 120번
										allow = -2;
									}
									else if ( (pItemInfoFrom->wIndex == 1095)&&(pItemInfoTo->byPrefix == 127) )
									{
										allow = -2;
									}

									//if(pItemInfoTo->byPrefix == 99 || pItemInfoTo->byPrefix == 106 || pItemInfoTo->byPrefix == 113)
                                    //    allow = -2; // 명예 반지/호부가 max로 각인 된 경우 처리
								}
							}
							else
							{							
								if (pItemDBTo->m_nBigClass == IC_DEFENSE)
								{
									allow = (int)(pItemDBFrom->m_byCharming & (CHARMING_XDEFENSE | CHARMING_XDODGE));
								}
								else if (pItemDBTo->m_nBigClass == IC_WEAPON)
								{
									if (pItemDBTo->m_nSmallClass == ISC_SWORD || pItemDBTo->m_nSmallClass == ISC_BOW || pItemDBTo->m_nSmallClass == ISC_SWORD2HAND
										)
									{
										allow = (int)(pItemDBFrom->m_byCharming & (CHARMING_XATTACK | CHARMING_XHIT));
									}
									else if (pItemDBTo->m_nSmallClass == ISC_WAND)
									{
										allow = (int)(pItemDBFrom->m_byCharming & (CHARMING_XATTACK | CHARMING_XHIT | CHARMING_XMAGIC));
									}
								}								
																
							}
						}

						// 각인이나 연마의 경우...위에서 구한...allow의 값으로 판단하여...이하에서 처리
						if (allow != -1 && allow != 0 && allow != -2)
						{							
							if (pItemDBTo->m_nBigClass != IC_ORNAMENT && pItemInfoTo->byCurEnd <= 0)
							{
								KGameSys::AddInfoMessage(KMsg::Make(293).c_str());
							}						
							else
							{
								if( ((pItemInfoTo->wIndex==1057)||(pItemInfoTo->wIndex==1058))&&
									((pItemDBFrom->m_byLimitWear == IC_ORNAMENT)||(pItemDBFrom->m_byLimitWear == IC_ORNAMENT)||(pItemDBFrom->m_byLimitWear == IC_ORNAMENT)) )
								{
									KGameSys::AddInfoMessage(KMsg::Make(292).c_str()); //"이 도구에는 각인을 시도할 수 없습니다."                                    
									return FALSE;
								}

								if ((pItemInfoTo->wIndex == 1092)||(pItemInfoTo->wIndex == 1093))
								{
									KGameSys::AddInfoMessage(KMsg::Make(292).c_str()); //"이 도구에는 각인을 시도할 수 없습니다."                                    
									return FALSE;
								}


								if( ((pItemInfoTo->wIndex > 1038)&&(pItemInfoTo->wIndex < 1057))&&
									((pItemDBFrom->m_byLimitWear == IC_ORNAMENT)||(pItemDBFrom->m_byLimitWear == IC_ORNAMENT)||(pItemDBFrom->m_byLimitWear == IC_ORNAMENT)) )
								{
									KGameSys::AddInfoMessage(KMsg::Make(292).c_str()); //"이 도구에는 각인을 시도할 수 없습니다."                                    
									return FALSE;									
								}	

								if( bFlag)
								{	
									
									int itemLevel = pItemDBTo->GetPrefixedLevel( m_nItemID);

                                    // 아래 등록된 아이템만 신선수를 사용가능하도록 한다.
									if (    pItemInfoTo->wIndex == 1057     // 신선의 반지
                                        ||  pItemInfoTo->wIndex == 1058     // 신선의 호부
                                        )
									{
										int nType = MB_YESNO;
										int nMsg=287;
										BOOL bProtectItem = FALSE;

										if( pItemDBTo->SafeEnchanted( m_nItemID, pItemDBFrom->m_byCharming))
											nMsg = 287;
										else
											nType = MB_YESNO | MB_ICONWARNING;
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
										if( pItemInfoTo->wInfo & ITEM_PROTECTED)
										{
											nMsg = 1433;
											nType = MB_YESNO;

											// 연마제가 사용된 아이템에 또 연마제를 사용할려고 하면...
											if( pItemDBFrom->m_byProtect)
											{
												KGameSys::AddInfoMessage( KMsg::Get(1431), KGameSys::TEXTCOLOR_FAILED);
												return FALSE;
											}
										}
#else
										if( pItemInfoTo->byInfo & ITEM_PROTECTED)
										{
											nMsg = 765;
											nType = MB_YESNO;

											// 연마제가 사용된 아이템에 또 연마제를 사용할려고 하면...
											if( pItemDBFrom->m_byProtect)
											{
												KGameSys::AddInfoMessage( KMsg::Get(1431), KGameSys::TEXTCOLOR_FAILED);
												return FALSE;
											}
										}
#endif 										
										else
										{
											// 각인할려는 아이템이 연마제이면...
											if( pItemDBFrom->m_byProtect)
											{
												// 신선수로 연마시...
												nMsg = 1418;
												nType = MB_YESNO;
												bProtectItem = TRUE;

												// 연마제 사용 제한에 걸리면 더이상 연마제를 사용할 수 없다.
                                                BYTE byMaxProtect = pItemDBTo->m_byMaxprotect;
												if( pItemDBTo->m_nBigClass == IC_DEFENSE)
													byMaxProtect = 30;

												// 한국서버만 연마제 개수 제한이 있음
												if( ( KGameSys::m_nACP == 949) && pItemInfoTo->byProtectNum >= byMaxProtect)
												{
													if( !(pItemInfoTo->wIndex == 1057) )
													{
                                                        if( !(pItemInfoTo->wIndex == 1058) )
														{
															KWindowCollector::MBox( 826, MB_OK);														
															return FALSE;
														}
													}
												}
											}
										}

										if( bProtectItem)
											KWindowCollector::MBox(KMsg::Make(nMsg).c_str(),nType,KWindowCollector::ACTION_PROTECTENCHANTITEM,m_sDragInfo.m_pFromSlot->m_nItemID,m_nItemID);
										else
											KWindowCollector::MBox(KMsg::Make(nMsg).c_str(),nType,KWindowCollector::ACTION_ENCHANTITEM,m_sDragInfo.m_pFromSlot->m_nItemID,m_nItemID);

									}
									else if ( (pItemInfoFrom->wIndex == 1059)  || (pItemInfoFrom->wIndex == 1060) || (pItemInfoFrom->wIndex == 1061 ) ||
										(pItemInfoFrom->wIndex == 1094) || (pItemInfoFrom->wIndex == 1095) )
									{
										// 명예 각인 부적을 일반 아이템에 사용하는 경우
										KGameSys::AddInfoMessage(KMsg::Make(292).c_str()); //"이 도구에는 각인을 시도할 수 없습니다."
									}
									else if (itemLevel < 40)
									{
										KGameSys::AddInfoMessage( KMsg::Make(294).c_str());								
									}
									else // (2) 일반 아이템 각인				
									{
										int nType = MB_YESNO;
										int nMsg=287;
										BOOL bProtectItem = FALSE;

										if( pItemDBTo->SafeEnchanted( m_nItemID, pItemDBFrom->m_byCharming))
											nMsg = 566;
										else
											nType = MB_YESNO | MB_ICONWARNING;
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
										if( pItemInfoTo->wInfo & ITEM_PROTECTED)
										{
											nMsg = 765;
											nType = MB_YESNO;

											// 연마제가 사용된 아이템에 또 연마제를 사용할려고 하면...
											if( pItemDBFrom->m_byProtect)
											{
												KGameSys::AddInfoMessage( KMsg::Get(762), KGameSys::TEXTCOLOR_FAILED);
												return FALSE;
											}
										}
#else
										if( pItemInfoTo->byInfo & ITEM_PROTECTED)
										{
											nMsg = 765;
											nType = MB_YESNO;

											// 연마제가 사용된 아이템에 또 연마제를 사용할려고 하면...
											if( pItemDBFrom->m_byProtect)
											{
												KGameSys::AddInfoMessage( KMsg::Get(762), KGameSys::TEXTCOLOR_FAILED);
												return FALSE;
											}
										}
#endif 										
										else
										{
											// 각인할려는 아이템이 연마제이면...
											if( pItemDBFrom->m_byProtect)
											{
												nMsg = 761;
												nType = MB_YESNO;
												bProtectItem = TRUE;

                                                // 연마제 사용 제한에 걸리면 더이상 연마제를 사용할 수 없다.
                                                BYTE byMaxProtect = pItemDBTo->m_byMaxprotect;

												if( pItemDBTo->m_nBigClass == IC_DEFENSE)
													byMaxProtect = 30;

												// 한국서버만 연마제 개수 제한이 있음
												if( ( KGameSys::m_nACP == 949) && pItemInfoTo->byProtectNum >= byMaxProtect)
												{
													KWindowCollector::MBox( 826, MB_OK);														
													return FALSE;
												}
											}
										}

										if( bProtectItem)
											KWindowCollector::MBox(KMsg::Make(nMsg).c_str(),nType,KWindowCollector::ACTION_PROTECTENCHANTITEM,m_sDragInfo.m_pFromSlot->m_nItemID,m_nItemID);
										else
											KWindowCollector::MBox(KMsg::Make(nMsg).c_str(),nType,KWindowCollector::ACTION_ENCHANTITEM,m_sDragInfo.m_pFromSlot->m_nItemID,m_nItemID);
									}
								}
								else
								{										
									int nMsg;
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
									if( pItemInfoTo->wInfo & ITEM_PROTECTED)
									{	
										if( pItemInfoTo->byPrefix != 0)
											nMsg = 766;
										else
											nMsg = 765;
									}
									else
									{
										if( pItemInfoTo->byPrefix != 0)
											nMsg = 389;
										else
										{
											//
											nMsg = 287;
										}
									}

#else
									if( pItemInfoTo->byInfo & ITEM_PROTECTED)
									{	
										if( pItemInfoTo->byPrefix != 0)
											nMsg = 766;
										else
											nMsg = 765;
									}
									else
									{
										if( pItemInfoTo->byPrefix != 0)
											nMsg = 389;
										else
											nMsg = 287;
									}

#endif 

									// 각인할려는 아이템이 연마제이면...
									
									if( pItemInfoTo->byPrefix != 0)
									{
										int nItemIndexTemp = m_nItemID;
										KWindowCollector::MBox( KMsg::Make( nMsg, KMsg::Get(KMsg::T_PREFIX, pItemInfoTo->byPrefix),
																				 KMsg::Get(KMsg::T_PREFIX, pItemDBFrom->m_nChangeprefixName[0]),
																				 KMsg::Get(KMsg::T_PREFIX, pItemDBFrom->m_nChangeprefixName[1]),
																				 KMsg::Get(KMsg::T_PREFIX, pItemInfoTo->byPrefix)).c_str(),
																MB_YESNO,KWindowCollector::ACTION_ENCHANTITEM,m_sDragInfo.m_pFromSlot->m_nItemID,m_nItemID);
									}
									else
										KWindowCollector::MBox(KMsg::Make(nMsg).c_str(),MB_YESNO,KWindowCollector::ACTION_ENCHANTITEM,m_sDragInfo.m_pFromSlot->m_nItemID,m_nItemID);
								}
							}
						}
						else if( allow == -1)
						{
							KGameSys::AddInfoMessage(KMsg::Make(375).c_str());		//"각인을 할려는 도구와 각인부적이 다릅니다."
						}
						else if( allow == -2 )
						{
							KGameSys::AddInfoMessage(KMsg::Make(1412).c_str());		//"이 도구에는 더 이상 각인을 시도할 수 없습니다."
						}
						else
						{				
							KGameSys::AddInfoMessage(KMsg::Make(292).c_str()); //"이 도구에는 각인을 시도할 수 없습니다."
						}
					}
					// 수리  // 명예 아이템...신선 반지 / 호부는 수리가 가능
					else if (pItemDBFrom->m_nSmallClass == ISC_REPAIR && !pItemInfoTo->IsWearItem())
					{
						if (pItemDBTo->m_nBigClass == IC_DEFENSE || pItemDBTo->m_nBigClass == IC_WEAPON || pItemInfoTo->wIndex == 1057 || pItemInfoTo->wIndex == 1058)
						{							
							if (pItemInfoTo->byCurEnd < pItemInfoTo->byMaxEnd)
							{
								if( pItemInfoFrom->wIndex == 992)	// 장인의 수리도구 
									KWindowCollector::MBox(KMsg::Make(1349).c_str(),MB_YESNO,KWindowCollector::ACTION_REPAIRITEM,m_sDragInfo.m_pFromSlot->m_nItemID,m_nItemID);
								else if( pItemInfoFrom->wIndex == 993)	// 도깨비의 수리도구 
									KWindowCollector::MBox(KMsg::Make(1350).c_str(),MB_YESNO,KWindowCollector::ACTION_REPAIRITEM,m_sDragInfo.m_pFromSlot->m_nItemID,m_nItemID);
								else
									KWindowCollector::MBox(KMsg::Make(295).c_str(),MB_YESNO,KWindowCollector::ACTION_REPAIRITEM,m_sDragInfo.m_pFromSlot->m_nItemID,m_nItemID);
							}
							else
							{
								KGameSys::AddInfoMessage(KMsg::Make(297).c_str());
							}
						}
						else
						{
							KGameSys::AddInfoMessage(KMsg::Make(298).c_str());
						}
					}
					else if( (pItemDBFrom->m_nSmallClass == ISC_CHARM || pItemDBFrom->m_nSmallClass == ISC_REPAIR) &&
							  pItemInfoTo->IsWearItem())
					{
						KGameSys::AddInfoMessage(KMsg::Make(335).c_str());
					}
					else if( pItemInfoFrom != pItemInfoTo)
					{
						// 아이템과 아이템 위치 교환
						if( 0xFFF0 & GetAsyncKeyState( VK_SHIFT))
						{
							CItemInfo info = *pItemInfoFrom;
							KMainCharInfo::t_itemInfo::iterator it;
							for( it = KMainCharInfo::m_vItemInfo.begin(); it != KMainCharInfo::m_vItemInfo.end(); ++it) 
							{
								if( info == (*it))
								{
									KMainCharInfo::m_vItemInfo.erase( it);
									break;
								}
							}						
							for( it = KMainCharInfo::m_vItemInfo.begin(); it != KMainCharInfo::m_vItemInfo.end(); ++it) 
							{
								if( *pItemInfoTo == (*it))
								{
									KMainCharInfo::m_vItemInfo.insert( it, info);
									break;
								}
							}
						}
						else
						{
							CItemInfo infoTo = *pItemInfoTo;
							CItemInfo infoFrom = *pItemInfoFrom;
							KMainCharInfo::t_itemInfo::iterator it;
							KMainCharInfo::t_itemInfo::iterator itTemp;
							for( it = KMainCharInfo::m_vItemInfo.begin(); it != KMainCharInfo::m_vItemInfo.end(); ++it) 
							{
								if( infoFrom == (*it))
								{
									itTemp = KMainCharInfo::m_vItemInfo.erase( it);
									break;
								}
							}						
							for( it = KMainCharInfo::m_vItemInfo.begin(); it != KMainCharInfo::m_vItemInfo.end(); ++it) 
							{
								if( infoTo == (*it))
								{
									KMainCharInfo::m_vItemInfo.insert( it, infoFrom);
									break;
								}					
							}
							for( it = KMainCharInfo::m_vItemInfo.begin(); it != KMainCharInfo::m_vItemInfo.end(); ++it) 
							{	
								if( infoTo == (*it))
								{
									KMainCharInfo::m_vItemInfo.erase( it);
									break;
								}
							}
							for( it = KMainCharInfo::m_vItemInfo.begin(); it != KMainCharInfo::m_vItemInfo.end(); ++it) 
							{
								if( (*itTemp) == (*it) && itTemp != KMainCharInfo::m_vItemInfo.end())
								{
									KMainCharInfo::m_vItemInfo.insert( it, infoTo);
									break;
								}
								else if( itTemp == KMainCharInfo::m_vItemInfo.end())
								{
									KMainCharInfo::m_vItemInfo.insert( KMainCharInfo::m_vItemInfo.end(), infoTo);
									break;
								}
							}
						}

						KMainCharInfo::OnChangeItemList();
					}
				}
			}
			else if( pItemInfoFrom && !pItemInfoTo)		// 아이템을 빈슬롯에 넣은 경우
			{
				KMacro::CItem *pItemDBFrom = KMacro::FindItem(pItemInfoFrom->wIndex);
				if( pItemDBFrom)
				{
					CItemInfo info = *pItemInfoFrom;
					KMainCharInfo::t_itemInfo::iterator it;
					for( it = KMainCharInfo::m_vItemInfo.begin(); it != KMainCharInfo::m_vItemInfo.end(); ++it)
					{
						if( info == (*it))
						{
							KMainCharInfo::m_vItemInfo.erase( it);
							break;
						}
					}	
					KMainCharInfo::m_vItemInfo.insert( KMainCharInfo::m_vItemInfo.end(), info);

					KMainCharInfo::OnChangeItemList();
				}
			}
		}

		InvalidateRectScreen( &m_rcClip);

		return TRUE;
	}

	void CSlot::OnMouseLeave(POINT pt, WPARAM wParam)
	{
		KGameSys::SetToolTip( "");
		
		// 버프 아이콘 툴팁 갱신 중지
		if( m_pMacro && m_pMacro->IsType( KMacro::CMacroBase::MT_SKILLBUFF))
		{
			KMacro::CSkillBuff* pSkillBuff = ( KMacro::CSkillBuff*) m_pMacro;
			if( pSkillBuff)				
				pSkillBuff->MouseLeave( FALSE);			
		}
	}

	void CSlot::OnMouseMove(POINT pt, WPARAM wParam)
	{
		if( GetCapture() == this)
		{
			if( m_pMacro && wParam & MK_LBUTTON ) {
				if( m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM))
					KGameSys::SetDrag( m_pMacro->m_dwKey, m_nItemID);
				else
					KGameSys::SetDrag( m_pMacro->m_dwKey);

				KGameSys::SetToolTip( "");
			}
		}
		else if( Control::CContext::m_pctrTrack != this)
		{
			Control::CContext::SetTrack( this);

			std::string tip;

			if( m_nClass == TRASH && KMsg::Get( 162))
			{
				tip = KMsg::Get( 162);
			}
			else if( m_pMacro && m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM))
			{
				if( IsStore( m_nClass)					||
					m_nClass == CSlot::TRADE_UPLOAD		|| 
					m_nClass == CSlot::TRADE_MYSLOT		|| 
					m_nClass == CSlot::TRADE_PARTNERSLOT||
					m_nClass == CSlot::STOREHOUSE_UP	|| 
					m_nClass == CSlot::STOREHOUSE_DOWN) 
				{
					DWORD flag = KMacro::CItem::USESECONDARYCOUNT;
					if( IsStore( m_nClass))
						flag |= KMacro::CItem::SHOWPRICE;

					(( KMacro::CItem*)m_pMacro)->MakeTip( tip, m_nItemID , m_nSelCount, flag);
				}
				else
					(( KMacro::CItem*)m_pMacro)->MakeTip( tip, m_nItemID , m_nSelCount, 0, m_nSelMax, m_nSelPrice);

			}
			else if( m_pMacro && m_pMacro->IsType( KMacro::CMacroBase::MT_SKILLBUFF))
			{
				m_pMacro->GetToolTipString( tip);

				// 버프 아이콘은 시간이 계속 변해야 툴팁을 계속 갱신해야 한다.
				KMacro::CSkillBuff* pSkillBuff = ( KMacro::CSkillBuff*) m_pMacro;
				if( pSkillBuff)
					pSkillBuff->MouseLeave( TRUE);				
			}
			else if( m_pMacro)
				m_pMacro->GetToolTipString( tip);

			KGameSys::SetToolTip( tip.c_str() );
		}
	}

	// CPositionRememberControl

	CPositionRememberControl::~CPositionRememberControl()
	{
		SavePosition();
	}

	void CPositionRememberControl::SavePosition()
	{
		if( m_szKey.empty())
			return;

		static char buf[ MAX_PATH];

		int ret = _snprintf( buf, MAX_PATH, "layout_%s_x", m_szKey.c_str());
		ASSERT( ret);
		WritePrivateProfileInt( KMainCharInfo::m_szName.c_str(), buf, m_ptWindow.x, "./setting.ini");

		ret = _snprintf( buf, MAX_PATH, "layout_%s_y", m_szKey.c_str());
		ASSERT( ret);
		WritePrivateProfileInt( KMainCharInfo::m_szName.c_str(), buf, m_ptWindow.y, "./setting.ini");
	}

	void CPositionRememberControl::SetPosition( LPCSTR pKey, int nDefaultX, int nDefaultY)
	{
		ASSERT( pKey);
		m_szKey = pKey;

		static char buf[ MAX_PATH];

		char pDefaultUser[] = "default";
		LPCTSTR pUser = KMainCharInfo::m_szName.c_str();
		int ret;


		if( stricmp( pKey, "chatting") == 0) {
			nDefaultX = 0;
			nDefaultY = KWindowCollector::GetViewHeight() - (139 +ANGERHEIGHT);
		}
		else if ( stricmp( pKey, "chattingctrl") == 0){
			nDefaultX = 0;
			nDefaultY = KWindowCollector::GetViewHeight() - (100 +ANGERHEIGHT);
		}
//		else if( stricmp( pKey, "guide_book") == 0){
//			nDefaultX = KWindowCollector::GetViewWidth() - (250 +50);
//			nDefaultY = KWindowCollector::GetViewHeight() - (245 +ANGERHEIGHT);			
//		}
		
		if( stricmp( pKey, "guide_book") == 0){
			m_ptWindow.x = nDefaultX;
			m_ptWindow.y = nDefaultY;
		}
		else
		{
			ret = _snprintf( buf, MAX_PATH, "layout_%s_x", pKey);
			ASSERT( ret);
			m_ptWindow.x = GetPrivateProfileInt( pUser, buf, -1, "./setting.ini");
			if( m_ptWindow.x == -1)
				m_ptWindow.x = GetPrivateProfileInt( pDefaultUser, buf, -1, "./setting.ini");
			if( m_ptWindow.x == -1)
				m_ptWindow.x = nDefaultX;

			ret = _snprintf( buf, MAX_PATH, "layout_%s_y", pKey);
			ASSERT( ret);
			m_ptWindow.y = GetPrivateProfileInt( pUser, buf, -1, "./setting.ini");
			if( m_ptWindow.y == -1)
				m_ptWindow.y = GetPrivateProfileInt( pDefaultUser, buf, -1, "./setting.ini");
			if( m_ptWindow.y == -1)
				m_ptWindow.y = nDefaultY;
		}

		if( !stricmp( pKey, "chatting") || !stricmp( pKey, "chattingctrl") || !stricmp( pKey, "guide_book"))
		{
			if( (m_ptWindow.y + m_sizeWindow.cy) > (KWindowCollector::GetViewHeight() -ANGERHEIGHT))
				m_ptWindow.y -= (m_ptWindow.y + m_sizeWindow.cy) - (KWindowCollector::GetViewHeight() -ANGERHEIGHT);
		}
	}

	//
	// CTab
	CTab::CTab()
		: m_nSelPage( -1 )
		, m_nButtonWidth( 54 )
		, m_nButtonHeight( BUTTON_HEIGHT )
	{
		Reset();

	}

	CTab::~CTab()
	{

		Reset();
	}

	void CTab::DrawButton( HDC hdc, LPRECT prcDest, LPCTSTR pName)
	{
		RECT rcFrame = { 
			prcDest->left, 
			prcDest->top - 1,
			prcDest->right,
			prcDest->bottom};

		{
			KControlDecorator::DrawFrame( 
				hdc,
				&rcFrame, 
				&m_rcClip, 
				KControlDecorator::KDF_LEFT | KControlDecorator::KDF_RIGHT | KControlDecorator::KDF_BOTTOM);
		}

		HFONT hFont = SelectFont( hdc, KControlDecorator::m_hFont);
		COLORREF nColor = SetTextColor(hdc, RGB( 255, 255, 255));
		int nBkMode = SetBkMode( hdc, TRANSPARENT);

		RECT rcText;
		if( IntersectRect( &rcText, &m_rcClip, prcDest))
			Control::DrawText( hdc, pName, strlen( pName), &rcText, DT_VCENTER | DT_CENTER | DT_SINGLELINE);

		SetBkMode( hdc, nBkMode);
		SetTextColor( hdc, nColor);
		SelectFont( hdc, hFont);
	}

	void CTab::OnLButtonDown( POINT pt, WPARAM wParam)
	{
		if ( pt.y > ( m_ptWindow.y + m_sizeWindow.cy - m_nButtonHeight ) )
		{
			RECT rcButton = { 0, 0, m_nButtonWidth, m_nButtonHeight };
			OffsetRect( &rcButton, m_ptWindow.x + BUTTON_OFFSET, m_ptWindow.y + m_sizeWindow.cy - m_nButtonHeight );

			for ( int i = 0; (unsigned)i < m_vPages.size(); ++i )
			{
				if ( PtInRect( &rcButton, pt ) )
				{
					SelectPage( i );
					return;
				}

				OffsetRect( &rcButton, m_nButtonWidth + BUTTON_BORDER * 2, 0 );
			}
		}

		CControl::OnLButtonDblClk( pt, wParam);
	}


	void CTab::OnPaint( HDC hdc, LPRECT prcClip)
	{
		CRect rcClip;
		if (!rcClip.IntersectRect(&m_rcClip, prcClip))
			return;
		HFONT hFont = SelectFont( hdc, KControlDecorator::m_hFont);
		RECT rcButton = { 0, 0, m_nButtonWidth, m_nButtonHeight };

		// DrawButtons
		OffsetRect( &rcButton, m_ptWindow.x + BUTTON_OFFSET, m_ptWindow.y + m_sizeWindow.cy - m_nButtonHeight);

		for ( t_vPages::iterator it = m_vPages.begin(); it != m_vPages.end(); ++it )
		{
			DrawButton( hdc, &rcButton, (*it).first.c_str() );
			OffsetRect( &rcButton, m_nButtonWidth + BUTTON_BORDER * 2, 0);
		}

		RECT rcFrame = 
		{
			m_ptWindow.x,
			m_ptWindow.y,
			m_ptWindow.x + m_sizeWindow.cx,
			m_ptWindow.y + m_sizeWindow.cy + 1 - m_nButtonHeight
		};

		KControlDecorator::DrawFrame( 
			hdc, 
			&rcFrame, 
			prcClip, 
			KControlDecorator::KDF_LEFT | KControlDecorator::KDF_TOP | KControlDecorator::KDF_RIGHT);

		if ( 0 <= m_nSelPage && (unsigned )m_nSelPage < m_vPages.size() )
		{	
			int n = BUTTON_OFFSET + BUTTON_BORDER + m_nSelPage * ( m_nButtonWidth + BUTTON_BORDER * 2 );

			KControlDecorator::DrawHLine( hdc, m_ptWindow.x + 1, m_ptWindow.x + n, m_ptWindow.y + m_sizeWindow.cy - m_nButtonHeight , prcClip, TRUE);
			KControlDecorator::DrawHLine( hdc, m_ptWindow.x + n + m_nButtonWidth, m_ptWindow.x + m_sizeWindow.cx - 1, m_ptWindow.y + m_sizeWindow.cy - m_nButtonHeight , prcClip, TRUE);

			if( m_vPages[ m_nSelPage].second->m_nStyle & VSCROLL)
			{
				if( ((CListBox*)m_vPages[ m_nSelPage].second)->m_bySetCurser != 2)
					((CListBox*)m_vPages[ m_nSelPage].second)->m_bySetCurser = 1;
			}

			m_vPages[ m_nSelPage].second->OnPaint( hdc, prcClip);
		}

		SelectFont( hdc, hFont);
	}


	void CTab::AddPage( CControl* pView, LPCTSTR pName, int nStyle, int nGapHeight, LPCTSTR pTexNormal, LPCTSTR pTexCheck )
	{

		m_vPages.push_back( t_page( pName, pView ) );

		RECT PageRect = { 
			m_ptWindow.x,
			m_ptWindow.y,
			m_ptWindow.x + m_sizeWindow.cx,
			m_ptWindow.y + m_sizeWindow.cy - m_nButtonHeight - nGapHeight,
		};

		InflateRect( &PageRect, -BORDER, -BORDER);
		pView->Create( this, &PageRect, nStyle);
	}

	void CTab::AddPageEX( CControl* pView, LPCTSTR pName, int nStyle, int nGapHeight, LPCTSTR pTexNormal, LPCTSTR pTexCheck )
	{

		m_vPages.push_back( t_page( pName, pView ) );

		RECT PageRect = { 
			m_ptWindow.x,
			m_ptWindow.y,
			m_ptWindow.x + m_sizeWindow.cx,
			m_ptWindow.y + m_sizeWindow.cy - m_nButtonHeight - nGapHeight,
		};

		InflateRect( &PageRect, -BORDER, -BORDER);
	}

	void CTab::SelectPage( int index)
	{
		
		m_nSelPage = index;
		if ( m_pctrParent )
		{
			m_pctrParent->InvalidateRect();
			m_pctrParent->OnMessage( CM_TAB_SELPAGE, this);
		}
	}

	CControl* CTab::OnControlFromPoint(POINT pt)
	{
		if ( 0 <= m_nSelPage && (unsigned )m_nSelPage < m_vPages.size() )
		{
			CControl* pControl = m_vPages[ m_nSelPage].second->OnControlFromPoint( pt);
			if( pControl)
				return pControl;
		}

		RECT rect = { 
			m_ptWindow.x,
			m_ptWindow.y,
			m_ptWindow.x + m_sizeWindow.cx,
			m_ptWindow.y + m_sizeWindow.cy,
		};

		if( PtInRect( &rect, pt))
			return this;

		return NULL;
	}
}
