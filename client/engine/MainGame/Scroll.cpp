#include "StdAfx.h"
#include ".\scroll.h"
#include "HyperElement.h"
#include "GameData/GameUser.h"

#ifdef GAME
#include "Texture.h"

#include <cmath>
#include "Frustum.h"
#include "KSocket.h"
#include "KGameSys.h"


using namespace KGameSys;

#include "..\common\common.h"

void CItemInfo::PutOn()			{ byInfo |= ITEM_PUTON; }
void CItemInfo::PutOff()		{ byInfo &= ~ITEM_PUTON;}
BOOL CItemInfo::IsWearItem()	{ return byInfo & ITEM_PUTON; }

#include "d3dres.h"
#include "utility.h"
#include "d3dfont.h"
#include "warjo_roam.h"

#endif



////////////////////////////////////////////////////////////////////////////////////////////////////
// CScroll
////////////////////////////////////////////////////////////////////////////////////////////////////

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
	
	HDC hdcMemory = CreateCompatibleDC(hdc);
	ASSERT(hdcMemory);

	int nButtonHeight = KControlDecorator::GetSize( KControlDecorator::RES_ARROW_UP).cy;

	RECT rcup = { m_rcClip.left, m_rcClip.top, m_rcClip.left + KControlDecorator::GetScrollWidth(), m_rcClip.top + nButtonHeight};
	CControlEx::BltBitmap( hdc, hdcMemory, rcup, KControlDecorator::GetBitmap( KControlDecorator::RES_ARROW_UP), 0);

	RECT rcdown = { m_rcClip.left, m_rcClip.bottom - nButtonHeight, m_rcClip.left + KControlDecorator::GetScrollWidth(), m_rcClip.bottom};
	CControlEx::BltBitmap( hdc, hdcMemory, rcdown, KControlDecorator::GetBitmap( KControlDecorator::RES_ARROW_DOWN), 0);
	if( m_nBar != -1)
	{
		int nScrollBarHeight = KControlDecorator::GetSize( KControlDecorator::RES_SCROLL_TAB).cy;

		RECT rcbar = { m_rcClip.left, m_rcClip.top + m_nBar, m_rcClip.left + KControlDecorator::GetScrollWidth(), m_rcClip.top + m_nBar + nScrollBarHeight};
		CControlEx::BltBitmap( hdc, hdcMemory, rcbar, KControlDecorator::GetBitmap( KControlDecorator::RES_SCROLL_TAB), 0);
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
		int nButtonHeight = KControlDecorator::GetSize( KControlDecorator::RES_ARROW_UP).cy;
		int nScrollBarHeight = KControlDecorator::GetSize( KControlDecorator::RES_SCROLL_TAB).cy;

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
	if( IntersectRect( &rect, &rect, prcClip))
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

////////////////////////////////////////////////////////////////////////////////////////////////////
// CListBox
////////////////////////////////////////////////////////////////////////////////////////////////////

CListBox::CListBox(void)
{
//	m_pList = NULL;
	m_nScrollPos = 0;
	m_nCurSel = -1;
	m_bReadOnly = FALSE;
	m_nMaxElement = -1;
//	m_pInter = NULL;

	Reset();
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
//	m_pInter = NULL;

	CControl::Reset();
}

void CListElementSimpleString::OnPaint( HDC hdc, LPRECT prcClip, int x, int y, bool sel)
{
	RECT rcClip = { x, y, prcClip->right - prcClip->left + x, y + GetHeight()};
	if( IntersectRect( &rcClip, &rcClip, prcClip)) {
		if( sel)
		{
			COLORREF nColor = SetTextColor(hdc, m_nColor);
			COLORREF nColorBk = SetBkColor(hdc, RGB( 118, 74, 42)); // RGB( 48, 89, 135)
			int nBkMode = SetBkMode( hdc, OPAQUE);

			// ExtTextOut( hdc, x, y, ETO_CLIPPED | ETO_OPAQUE, &rcClip, m_string.c_str(), (UINT)m_string.size(), NULL);
			OnPaintText( hdc, x, y, ETO_CLIPPED | ETO_OPAQUE, &rcClip);

			SetBkMode( hdc, nBkMode);
			SetTextColor( hdc, nColor);
			SetBkColor(hdc, nColorBk);
		}
		else
		{
			COLORREF nColor = SetTextColor(hdc, m_nColor);
			// ExtTextOut( hdc, x, y, ETO_CLIPPED, &rcClip, m_string.c_str(), (UINT)m_string.size(), NULL);
			OnPaintText( hdc, x, y, ETO_CLIPPED, &rcClip);

			SetTextColor(hdc, nColor);
		}
	}
}

void CListElementSimpleString::OnPaintText( HDC hdc, int x, int y, UINT flag , RECT* pClip)
{
	int	nCount = (int) strlen( m_vString);
	LPWSTR pGlyphs = (LPWSTR) _alloca(nCount * sizeof(WCHAR));
	LPINT pDxWidth = (LPINT) _alloca(nCount * sizeof(int));

	GCP_RESULTS result;
	memset(&result, 0, sizeof(GCP_RESULTS));
	result.lStructSize = sizeof(GCP_RESULTS);
	result.lpGlyphs = pGlyphs;
	result.nGlyphs = nCount;
	result.lpDx = pDxWidth;
	Control::GetCharacterPlacement(hdc, m_vString, nCount, 0, &result, GetFontLanguageInfo(hdc));
	int nWindowWidth = m_nWidth;
//	int	nGlyphs = 0;
	LPSTR	str = m_vString;
	POINT pt = { 0, 0};
	POINT ptSave = pt;

	int nCodePage = GetACP();
	for (LPSTR lpString = m_vString; *lpString; ) {
		if ((pt.x += *pDxWidth) > nWindowWidth) {
			RECT rc = { ptSave.x + x, ptSave.y + y, ptSave.x + x + m_nWidth, ptSave.y + y + LINEHEIGHT};
			if( IntersectRect( &rc, &rc, pClip)) {
//				ExtTextOut(hdc, ptSave.x + x, ptSave.y + y, 
//					flag | ETO_GLYPH_INDEX, &rc, (LPCSTR) pGlyphs, nGlyphs, NULL);
				ExtTextOut(hdc, ptSave.x + x, ptSave.y + y, 
					flag, &rc, str, (int)(lpString - str), NULL);
			}
//			pGlyphs += nGlyphs;
//			nGlyphs = 0;
			str = lpString;
			pt.x = *pDxWidth;
			pt.y += LINEHEIGHT;
			ptSave.x = 0; 
			ptSave.y = pt.y;
		}
//		nGlyphs++;
		pDxWidth++;
		if (IsDBCSLeadByteEx(nCodePage, *lpString)) 
			lpString += 2;
		else
			lpString++;
	}
	RECT rc = { ptSave.x + x, ptSave.y + y, ptSave.x + x + m_nWidth, ptSave.y + y + LINEHEIGHT};
	if( IntersectRect( &rc, &rc, pClip)) {
//		ExtTextOut(hdc, ptSave.x + x, ptSave.y + y, 
//			flag | ETO_GLYPH_INDEX, &rc, (LPCSTR) pGlyphs, nGlyphs, NULL);
		ExtTextOut(hdc, ptSave.x + x, ptSave.y + y, 
			flag, &rc, str, (int)(lpString - str), NULL);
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
		LPINT pDxWidth = (LPINT) _alloca(nCount * sizeof(int));

		GCP_RESULTS result;
		memset(&result, 0, sizeof(GCP_RESULTS));
		result.lStructSize = sizeof(GCP_RESULTS);
		result.lpGlyphs = pGlyphs;
		result.nGlyphs = nCount;
		result.lpDx = pDxWidth;
		Control::GetCharacterPlacement(hdc, m_vString, nCount, 0, &result, GetFontLanguageInfo(hdc));

		int nCodePage = GetACP();

		int nFull = 0;
		for(LPCSTR lpString = m_vString;  *lpString != 0; ) {
			nFull += *pDxWidth++;
			if (IsDBCSLeadByteEx(nCodePage, *lpString))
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
	HFONT hFont = (HFONT) SelectObject(hdc, m_hFont);

	for( t_list::iterator it = m_list.begin(); it != m_list.end(); ++it)
		(*it).Layout( hdc, m_sizeWindow.cx - KControlDecorator::GetScrollWidth());

	int nOffset = 0;

	RECT rcClip = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};

	int full, page, cur;
	if( GetScrollInfoVert( full, page, cur))
		rcClip.right -= KControlDecorator::GetScrollWidth();

	IntersectRect( &rcClip, &rcClip, prcClip);

	COLORREF nColor = SetTextColor(hdc, m_nColor);
	int nBkMode = SetBkMode(hdc, TRANSPARENT);

	for( t_list::iterator it = m_list.begin(); it != m_list.end(); ++it)
	{
		(*it).OnPaint( 
			hdc, 
			&rcClip, 
			m_ptWindow.x,
			m_ptWindow.y - m_nScrollPos + nOffset, m_nCurSel == ( it - m_list.begin()));

		nOffset += (*it).GetHeight();
	}

	SetBkMode(hdc, nBkMode);
	SetTextColor(hdc, nColor);
	SelectObject(hdc, hFont);

	CControl::OnPaint( hdc, prcClip);
}

void CListBox::OnVScroll(WPARAM wParam)
{
	switch (LOWORD(wParam)) {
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
		VScroll(m_sizeWindow.cy - m_nFontHeight);
		break;

	case SB_THUMBTRACK:
		VScroll( HIWORD( wParam) - m_nScrollPos);
		break;

	}
}

BOOL CListBox::GetScrollInfoVert( int& nFull, int& nPage, int& nCur)
{
	nFull = 0;
	nPage = m_sizeWindow.cy;
	for( t_list::iterator it = m_list.begin(); it != m_list.end(); ++it)
	{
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
			m_nScrollPos = ( nFull - nPage);
	}
	else
		m_nScrollPos = 0;

#ifdef GAME
	if( m_pctrParent && m_pctrParent->m_pDC)
		m_pctrParent->InvalidateRect();
#endif
}

void CListBox::OnLButtonDown(POINT pt, WPARAM wParam)
{
	if( m_bReadOnly)
		return;

	int tmp = m_nCurSel;
	m_nCurSel = -1;

	pt.y += m_nScrollPos;
	
	int offset = pt.y - m_ptWindow.y;
	
	if( offset < 0)
		return;	
	
	int acc = 0;
	for( t_list::iterator it = m_list.begin(); it != m_list.end(); ++it)
	{
		acc += (*it).GetHeight();

		if( offset < acc)
		{
			m_nCurSel = int( it - m_list.begin());
			break;
		}
	}

#ifdef GAME
	if( tmp != m_nCurSel && m_pctrParent && m_pctrParent->m_pDC)
	{
		if (m_pParent)
			m_pParent->OnMessage( CM_SELCHANGE, this);

		m_pctrParent->InvalidateRect();
	}
#endif
}

void CListBox::SetCurSel( int sel) 
{
	m_nCurSel = sel;

#ifdef GAME
	if( m_pctrParent && m_pctrParent->m_pDC)
		m_pctrParent->InvalidateRect();
#endif
}


#ifdef GAME

CSlot::CDrag CSlot::m_sDragInfo;

// Status

CStatus::CStatus() : m_pProgressHP( 0), m_pProgressMP( 0), m_pProgressXPMain( 0), m_pProgressXPSub( 0), m_pCompasTexture( 0)
{
	int nInfoWidth = LAYOUT_BAR_WIDTH + LAYOUT_BORDER * 2;
	int nInfoHeight = (LAYOUT_BAR_HEIGHT+LAYOUT_BORDER) * 4 + LAYOUT_BORDER;

	m_sizeWindow.cx = nInfoWidth + 
		KControlDecorator::GetSize( KControlDecorator::RES_STATUS_LEFT).cx + 
		KControlDecorator::GetSize( KControlDecorator::RES_STATUS_RIGHT).cx;

	m_sizeWindow.cy = KControlDecorator::GetSize( KControlDecorator::RES_STATUS_LEFT).cy;

	ASSERT( m_sizeWindow.cy >= nInfoHeight);

	m_rcInfo.left = 0; m_rcInfo.top = 0;
	m_rcInfo.right = nInfoWidth;
	m_rcInfo.bottom = nInfoHeight;

	OffsetRect( &m_rcInfo, KControlDecorator::GetSize( KControlDecorator::RES_STATUS_LEFT).cx,
		(m_sizeWindow.cy - nInfoHeight) / 2);

	CResource::SetPath( 0, "Data\\HyperText\\");
	m_pCompasTexture = CTexture::Load( "Compas_t.dds", 1);
}

CStatus::~CStatus()
{
	Reset();

	SAFE_RELEASE( m_pCompasTexture);
}

void CStatus::Reset()
{
	SAFE_DELETE( m_pProgressHP);
	SAFE_DELETE( m_pProgressMP);

	SAFE_DELETE( m_pProgressXPMain);
	SAFE_DELETE( m_pProgressXPSub);
}

void CStatus::SetStatus( float fHP, float fMP, float fXP)
{
	m_pProgressHP->m_fProgress = fHP;
	m_pProgressMP->m_fProgress = fMP;

	m_pProgressXPMain->m_fProgress = fXP;

	float fSub = ( fXP * 10.0f);
	fSub = fSub - floorf( fSub);
	
	m_pProgressXPSub->m_fProgress = fSub;

	InvalidateRect();
}

void CStatus::Create()
{
	SetPosition( "status", 0, 0);

	BOOL bRet = CMovableControl::Create();
	if( !bRet)
		return;

	m_rcClip.left = m_ptWindow.x;
	m_rcClip.top = m_ptWindow.y;
	m_rcClip.right = m_ptWindow.x + m_sizeWindow.cx;
	m_rcClip.bottom = m_ptWindow.y + m_sizeWindow.cy;

	RECT rcProgress = { 
		m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left,
		m_ptWindow.y + LAYOUT_BORDER + m_rcInfo.top,
		m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left + LAYOUT_BAR_WIDTH,
		m_ptWindow.y + LAYOUT_BORDER + m_rcInfo.top + LAYOUT_BAR_HEIGHT };

	m_pProgressHP = new CProgress;
	m_pProgressHP->m_nColor = RGB( 255, 0, 0);
	m_pProgressHP->m_nBrush = CProgress::HPIMG;
	//m_pProgressHP->m_szText = "체력";
	m_pProgressHP->Create( this, &rcProgress);
	
	OffsetRect( &rcProgress, 0, LAYOUT_BORDER + LAYOUT_BAR_HEIGHT);
	m_pProgressMP = new CProgress;
	m_pProgressMP->m_nColor = RGB( 0, 0, 255);
	m_pProgressMP->m_nBrush = CProgress::MPIMG;
	//m_pProgressMP->m_szText = "기력";
	m_pProgressMP->Create( this, &rcProgress);

	OffsetRect( &rcProgress, 0, LAYOUT_BORDER + LAYOUT_BAR_HEIGHT);
	m_pProgressXPMain = new CProgress;
	m_pProgressXPMain->m_nBrush = CProgress::XPIMG;
	m_pProgressXPMain->m_nColor = RGB( 255, 255, 1);
	m_pProgressXPMain->m_nProgressStyle = CProgress::POINT;
	//m_pProgressXPMain->m_szText = "경험치";
	m_pProgressXPMain->Create( this, &rcProgress);

	OffsetRect( &rcProgress, 0, LAYOUT_BORDER + LAYOUT_BAR_HEIGHT);
	m_pProgressXPSub = new CProgress;
	m_pProgressXPSub->m_nBrush = CProgress::XPIMG;
	m_pProgressXPSub->m_nColor = RGB( 255, 255, 1);
	m_pProgressXPSub->Create( this, &rcProgress);

	InvalidateRect();
}

void CStatus::OnPaint(HDC hdc, LPRECT prcClip)
{
	// DrawEdge
	RECT rcEdge;
	CopyRect( &rcEdge, &m_rcInfo);
	OffsetRect( &rcEdge, m_ptWindow.x, m_ptWindow.y);
	KControlDecorator::DrawEdge( hdc, &rcEdge, prcClip);

	// DrawImage
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x, m_ptWindow.y, KControlDecorator::RES_STATUS_LEFT, prcClip, 0); 
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x + m_sizeWindow.cx - KControlDecorator::GetSize( KControlDecorator::RES_STATUS_RIGHT).cx
		, m_ptWindow.y, KControlDecorator::RES_STATUS_RIGHT, prcClip, 0);

	CControl::OnPaint( hdc, prcClip);
}

void CStatus::OnPaint()
{
	CMovableControl::OnPaint();

	if( m_pCompasTexture)
	{
		typedef struct
		{
			D3DXVECTOR4 vPos;
			float u, v;
		} COMPAS_VERTEX;

		const float half = 32.0f;

		COMPAS_VERTEX v[ 4] = { 
			{ D3DXVECTOR4( -half, half, 0.9f, 1.0f), 0, 1},
			{ D3DXVECTOR4( -half, -half, 0.9f, 1.0f), 0, 0},
			{ D3DXVECTOR4( half, half, 0.9f, 1.0f), 1, 1},
			{ D3DXVECTOR4( half, -half, 0.9f, 1.0f), 1, 0} };

		D3DXMATRIX rot;
		D3DXMatrixRotationZ( &rot, -Frustum::m_fYaw);
		//D3DXMatrixRotationZ( &rot, 0);

		for( int i = 0 ; i < 4; ++i)
		{
			D3DXVec4Transform( &v[ i].vPos, &v[ i].vPos, &rot);
			v[ i].vPos.x += m_ptWindow.x + COMPASS_X;
			v[ i].vPos.y += m_ptWindow.y + COMPASS_Y;
		}

		CResource::m_pDevice->SetRenderState( D3DRS_LIGHTING, FALSE);
		CResource::m_pDevice->SetRenderState( D3DRS_ZENABLE, FALSE);
		CResource::m_pDevice->SetTexture( 0 , m_pCompasTexture->m_pTexture);
		CResource::m_pDevice->SetFVF( D3DFVF_XYZRHW | D3DFVF_TEX1);

		CResource::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
		CResource::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TEXTURE );
		CResource::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
		CResource::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE );
		CResource::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );
	
		CResource::m_pDevice->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
		CResource::m_pDevice->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);

		CResource::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE);

		CResource::m_pDevice->SetRenderState( D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
		CResource::m_pDevice->SetRenderState( D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

#ifdef _USE_DRAWPRIMITIVEUP
		CResource::m_pDevice->DrawPrimitiveUP( D3DPT_TRIANGLESTRIP, 2, v, sizeof( COMPAS_VERTEX));
#else
		DrawPrimitiveUPTest( D3DPT_TRIANGLESTRIP, 2, v, sizeof( COMPAS_VERTEX), sizeof( v));
#endif

		CResource::m_pDevice->SetRenderState( D3DRS_ZENABLE, TRUE);
		CResource::m_pDevice->SetRenderState( D3DRS_LIGHTING, TRUE);
		CResource::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, FALSE);
	}
}

void CStatus::OnMouseLeave(POINT pt, WPARAM wParam)
{
	KGameSys::SetToolTip( "");

	CMovableControl::OnMouseLeave( pt, wParam);
}

void CStatus::OnMouseMove(POINT pt, WPARAM wParam)
{
	RECT rc = { 
		m_ptWindow.x + COMPASS_X - COMPASS_Y, 
		m_ptWindow.y,
		m_ptWindow.x + COMPASS_X + COMPASS_Y,
		m_ptWindow.y + m_sizeWindow.cy
	};

	if( Control::CContext::m_pctrTrack != this)
	{
		if( PtInRect( &rc, pt)) {
			SetTrack();
			KGameSys::SetToolTip( KMsg::Get( 125));
		}
	}

	CMovableControl::OnMouseMove( pt, wParam);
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
			TRACE( "[WARNING] CProgress::m_fProgress > 1.0f\n");
			m_fProgress = 1.0f;
		}

		if( m_nProgressStyle == CProgress::POINT)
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
						KControlDecorator::DrawHPBarPattern( hdc, &rc, prcClip, 0);
						break;

					case MPIMG:
						KControlDecorator::DrawMPBarPattern( hdc, &rc, prcClip, 0);
						break;

					case XPIMG:
						KControlDecorator::DrawXPBarPattern( hdc, &rc, prcClip, 0);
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
						KControlDecorator::DrawHPBarPattern( hdc, &rc, prcClip, 0);
						break;

					case MPIMG:
						KControlDecorator::DrawMPBarPattern( hdc, &rc, prcClip, 0);
						break;

					case XPIMG:
						KControlDecorator::DrawXPBarPattern( hdc, &rc, prcClip, 0);
						break;
				}
			}
		}
	}
/*
	if( !m_szText.empty()) {
		int nColor = SetTextColor( hdc, RGB( 255, 255, 255));
		int nMode = SetBkMode( hdc, TRANSPARENT);
		HFONT hFont = SelectFont( hdc, KControlDecorator::m_hFont10);
		
		TextOut( hdc, m_ptWindow.x, m_ptWindow.y, m_szText.c_str(), m_szText.size());

		SetTextColor( hdc, nColor);
		SetBkMode( hdc, nMode);
		SelectFont( hdc, hFont);
	}
*/
}

BOOL CProgress::ValidateBrush()
{
	if( 0 == m_hBrush)
		m_hBrush = CreateSolidBrush( m_nColor);

	return ( m_hBrush != NULL);
}
/*
void CProgress::OnMouseLeave(POINT pt, WPARAM wParam)
{
	KGameSys::SetToolTip( "");
}

void CProgress::OnMouseMove(POINT pt, WPARAM wParam)
{
	if( Control::CContext::m_pctrTrack != this && !m_szText.empty())
	{
		Control::CContext::SetTrack( this);
		KGameSys::SetToolTip( m_szText.c_str());
	}
}*/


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
		OnMove( ptNew);
		m_ptFrom = pt;

		OnSize( KWindowCollector::GetViewWidth(), KWindowCollector::GetViewHeight());
	}
	else
	{
		ReleaseCapture();
	}

}

#ifdef	GAME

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
	if( m_pMacro && m_pMacro->m_hBmp)
	{
		HDC hdcMemory = CreateCompatibleDC(hdc);
		ASSERT(hdcMemory);

		RECT rect = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};
		CControlEx::BltBitmap( hdc, hdcMemory, rect, m_pMacro->m_hBmp, CSlot::ITEMCOLORKEY);

		DeleteDC(hdcMemory);
	}

	CControl::OnPaint( hdc, prcClip);
}

void CDragControl::ClearMacro()
{
	if( m_pMacro)
	{
		m_pMacro->UnRef();
		m_pMacro = 0;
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


// CToolTip

void CToolTip::Reset()
{
	DeleteObject( m_hFont);
}

class CToolTipDC : public Control::CDC
{
public:
	POINT m_ptDest;

	void DrawToolTip( int width, int height) {
		
		POINT cursor;

		GetCursorPos( &m_ptDest);
		ScreenToClient( Control::CContext::m_hWnd, &m_ptDest);

		cursor.x = m_ptDest.x;
		cursor.y = m_ptDest.y;

		cursor.y += 32;

		RECT rc;
		GetClientRect(Control::CContext::m_hWnd, &rc);

		if( ( cursor.x + width) > rc.right)
			cursor.x = rc.right - width;

		if( ( cursor.y + height) > rc.bottom)
			cursor.y = rc.bottom - height;

		if( cursor.x < 0)
			cursor.x = 0;
		if( cursor.y < 0)
			cursor.y = 0;

		float fx = float( width) / float( m_size.cx);
		float fy = float( height) / float( m_size.cy);

		m_vVertex[0].p = D3DXVECTOR4(cursor.x - 0.5f, cursor.y - 0.5f, 0.9f, 1.0f);
		m_vVertex[0].tu = 0;
		m_vVertex[0].tv = 0;
		m_vVertex[1].p = D3DXVECTOR4(cursor.x + width - 0.5f, cursor.y - 0.5f, 0.9f, 1.0f);
		m_vVertex[1].tu = m_fSizeX * fx;
		m_vVertex[1].tv = 0;
		m_vVertex[2].p = D3DXVECTOR4(cursor.x - 0.5f, cursor.y + height - 0.5f, 0.9f, 1.0f);
		m_vVertex[2].tu = 0;
		m_vVertex[2].tv = m_fSizeY * fy;
		m_vVertex[3].p = D3DXVECTOR4(cursor.x + width - 0.5f, cursor.y + height - 0.5f, 0.9f, 1.0f);
		m_vVertex[3].tu = m_fSizeX * fx;
		m_vVertex[3].tv = m_fSizeY * fy;

		CDC::OnPaint();
	}
};

void CToolTip::SetTip( LPCTSTR pTipString) 
{
	if( m_pDC && pTipString)
	{
		if( strcmp( pTipString, m_szTip.c_str()) != 0)
		{
			m_szTip = pTipString;

			//POINT* pPt = &((CToolTipDC*)m_pDC)->m_ptDest;
			//GetCursorPos( pPt);
			//ScreenToClient( Control::CContext::m_hWnd, pPt);

			InvalidateRect();
		}
	}
}

Control::CDC* CToolTip::OnCreateDC()
{
	Control::CDC *pDC = new CToolTipDC;

	POINT pt = m_ptWindow;
	SIZE size = m_sizeWindow;

	pDC->Create(this, pt, size, 0x80000000, RGB( 0, 0, 0));
	return pDC;
}

BOOL CToolTip::Create()
{
	m_ptWindow.x = 0;
	m_ptWindow.y = 0;
	m_sizeWindow.cx = MAX_WIDTH;
	m_sizeWindow.cy = MAX_HEIGHT;

	RECT rc = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};
	BOOL bRet = CControl::Create( Control::CContext::GetRoot(), &rc, OVERLAPPED);
	if( !bRet)
		return FALSE;

	m_hFont = Control::CreateFont(Control::CodePageToLanguage(GetACP()), LAYOUT_FONTHEIGHT);

#ifdef	GAME
	CreateDC();
#endif

	InvalidateRect();

	return TRUE;
}

void CToolTip::Draw()
{ 
	if( !m_pDC)
		return;

	if( m_szTip.empty())
		return;

	((CToolTipDC*) m_pDC)->DrawToolTip( m_rcClip.right - m_rcClip.left, m_rcClip.bottom - m_rcClip.top);
}

void CToolTip::OnPaint(HDC hdc, LPRECT prcClip)
{
	const int edge = 5;
	const int lineoffset = 2;

	int nLine = 0;

	int nColor = SetTextColor( hdc, TEXTCOLOR_GENERAL);
	int nMode = SetBkMode( hdc, TRANSPARENT);
	HFONT hFont = SelectFont( hdc, m_hFont);

	RECT rcClip = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};

	int	nCount = (int) m_szTip.size();
	LPCSTR	lpString = m_szTip.c_str();
	LPWSTR pGlyphs = (LPWSTR) _alloca(nCount * sizeof(WCHAR));
	LPINT pDxWidth = (LPINT) _alloca(nCount * sizeof(int));

	GCP_RESULTS result;
	memset(&result, 0, sizeof(GCP_RESULTS));
	result.lStructSize = sizeof(GCP_RESULTS);
	result.lpGlyphs = pGlyphs;
	result.nGlyphs = nCount;
	result.lpDx = pDxWidth;
	Control::GetCharacterPlacement(hdc, lpString, nCount, 0, &result, GetFontLanguageInfo(hdc));

	int nCodePage = GetACP();

	int nWindowWidth = MAX_WIDTH - edge * 2;
	
	// 필요로하는 폭을 구한다.
	LPINT pTmpWidth = pDxWidth;
	LPCSTR pTmpStr = lpString;
	int nTmp = 0;
	int nTmpMax = 0;

	for( char prev = 0; *pTmpStr; pTmpStr++ ) {
		if( *pTmpStr == 'n' && prev == '#') {
			nTmpMax = max( nTmp, nTmpMax);
			nTmp = 0;
		} else {
			nTmp += *pTmpWidth;
		}

		prev = *pTmpStr;

		pTmpWidth++;
		if (IsDBCSLeadByteEx(nCodePage, *pTmpStr))
			pTmpStr++;
	}

	nTmpMax = max( nTmp, nTmpMax);
	nWindowWidth = min( nWindowWidth, nTmpMax + 10);

	POINT ptDelta = { m_ptWindow.x + edge, m_ptWindow.y + edge};
	int nLineWidth = 0;
	int	nGlyphs = 0;
	LPCSTR str = lpString;

	for (; *lpString; ) {
		if( !IsDBCSLeadByteEx(nCodePage, *lpString) && *lpString == '#')
		{
			if( 0 != (int)( lpString - str) ) {
				int offsetx = 0;
				if( nLineWidth < nWindowWidth)
					offsetx = ( nWindowWidth - nLineWidth) / 2;

				//ExtTextOut(hdc, ptDelta.x + offsetx, ptDelta.y + nLine * ( LAYOUT_FONTHEIGHT + lineoffset), 
				//	ETO_CLIPPED | ETO_GLYPH_INDEX, &rcClip, (LPCSTR) pGlyphs, nGlyphs, NULL);
				ExtTextOut(hdc, ptDelta.x + offsetx, ptDelta.y + nLine * ( LAYOUT_FONTHEIGHT + lineoffset), 
					ETO_CLIPPED, &rcClip, (LPCSTR) str, (int)( lpString - str), NULL);

				// pGlyphs += nGlyphs;
			}

			switch( *( lpString + 1))
			{
			case 'r':
				SetTextColor( hdc, RGB( 255, 0, 0));
				break;
			case 'g':
				SetTextColor( hdc, RGB( 0, 255, 0));
				break;
			case 'b':
				SetTextColor( hdc, RGB( 0, 128, 255));
				break;
			case 'w':
				SetTextColor( hdc, RGB( 255, 255, 255));
				break;
			case 'o':
				SetTextColor( hdc, RGB( 255, 128, 64));
				break;
			case 'y':
				SetTextColor( hdc, RGB( 255, 255, 128));
				break;
			case 'n':
				nLine++;
				break;
			default:
				ASSERT( 0);
			}

			pDxWidth += 2;
			//pGlyphs += 2;
			lpString += 2;
			str = lpString;
			//nGlyphs = 0;
			nLineWidth = 0;
		}
		else 
		{
			nLineWidth += *pDxWidth++;
			// nGlyphs++;
			if (IsDBCSLeadByteEx(nCodePage, *lpString)) 
				lpString += 2;
			else
				lpString++;
		}
	}

	if( 0 != (int)( lpString - str) ) {
		int offsetx = 0;
		if( nLineWidth < nWindowWidth)
			offsetx = ( nWindowWidth - nLineWidth) / 2;

		//ExtTextOut(hdc, ptDelta.x + offsetx, ptDelta.y + nLine * ( LAYOUT_FONTHEIGHT + lineoffset), 
		//	ETO_CLIPPED | ETO_GLYPH_INDEX, &rcClip, (LPCSTR) pGlyphs, nGlyphs, NULL);
		ExtTextOut(hdc, ptDelta.x + offsetx, ptDelta.y + nLine * ( LAYOUT_FONTHEIGHT + lineoffset), 
			ETO_CLIPPED, &rcClip, (LPCSTR) str, ( int) ( lpString - str) , NULL);

		// pGlyphs += nGlyphs;
		nLine += 1;
	}

	m_rcClip.left = m_ptWindow.x;
	m_rcClip.top = m_ptWindow.y;
	
	m_rcClip.right = m_ptWindow.x + nWindowWidth + edge * 2;
	m_rcClip.bottom = m_ptWindow.y + edge * 2 + nLine * LAYOUT_FONTHEIGHT;

	if( nLine > 1)
		m_rcClip.bottom += lineoffset * ( nLine - 1);

	KControlDecorator::DrawEdge( hdc, &m_rcClip, &m_rcClip);

	SelectFont( hdc, hFont);
	SetTextColor( hdc, nColor);
	SetBkMode( hdc, nMode);
}


class CClipDC : public Control::CDC
{
public:
	CClipDC( LPRECT pRect) { CopyRect( &m_rcTone, pRect);}
private:
	void UpdateTexture(HDC hdc, LPRECT pRect) {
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
	pDC->Create(this, pt, size, 0x80000000, RGB(255, 255, 0));
	return pDC;
}
#endif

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


// CDestInfo

CDestInfo::CDestInfo() : m_pProgressHP( 0), m_hFont( 0)
{
	m_byKind = CK_PLAYER;
	m_nColor = RGB( 255, 255, 255);

	int nInfoWidth = LAYOUT_BAR_WIDTH + LAYOUT_BORDER * 2;
	int nInfoHeight = LAYOUT_BAR_HEIGHT + LAYOUT_BORDER * 3 + LAYOUT_FONTHEIGHT;

	m_sizeWindow.cx = nInfoWidth +
		KControlDecorator::GetSize( KControlDecorator::RES_DESTINFO_LEFT).cx +
		KControlDecorator::GetSize( KControlDecorator::RES_DESTINFO_RIGHT).cx;
	m_sizeWindow.cy = KControlDecorator::GetSize( KControlDecorator::RES_DESTINFO_LEFT).cy;

	ASSERT( m_sizeWindow.cy >= nInfoHeight);

	m_rcInfo.left = 0; m_rcInfo.top = 0;
	m_rcInfo.right = nInfoWidth;
	m_rcInfo.bottom = nInfoHeight;

	OffsetRect( &m_rcInfo, KControlDecorator::GetSize( KControlDecorator::RES_DESTINFO_LEFT).cx, ( m_sizeWindow.cy - nInfoHeight) / 2);
}

CDestInfo::~CDestInfo()
{
	Reset();
}

void CDestInfo::Reset()
{
	SAFE_DELETE( m_pProgressHP);
	DeleteObject( m_hFont);
	m_hFont = 0;
}

void CDestInfo::Create()
{
	SetPosition( "destinfo", ( KWindowCollector::GetViewWidth() - m_sizeWindow.cx) / 2, 0);

	if( !CMovableControl::Create())
		return;

	m_hFont = Control::CreateFont(Control::CodePageToLanguage(GetACP()), LAYOUT_FONTHEIGHT);

	RECT rc = { 
		m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left,
		m_ptWindow.y + m_rcInfo.bottom - LAYOUT_BAR_HEIGHT - LAYOUT_BORDER,
		m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left + LAYOUT_BAR_WIDTH,
		m_ptWindow.y + m_rcInfo.bottom - LAYOUT_BORDER};
	
	m_pProgressHP = new CProgress();
	m_pProgressHP->m_nColor = RGB( 255, 255, 255);
	m_pProgressHP->m_nBrush = CProgress::HPIMG;
	m_pProgressHP->Create( this, &rc);

	InvalidateRect();
}

void CDestInfo::OnPaint(HDC hdc, LPRECT prcClip)
{
	// DrawEdge
	RECT rcEdge;
	CopyRect( &rcEdge, &m_rcInfo);
	OffsetRect( &rcEdge, m_ptWindow.x, m_ptWindow.y);
	KControlDecorator::DrawEdge( hdc, &rcEdge, prcClip);

	// DrawImage
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x, m_ptWindow.y, KControlDecorator::RES_DESTINFO_LEFT, prcClip, 0); 
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x + m_sizeWindow.cx - KControlDecorator::GetSize( KControlDecorator::RES_DESTINFO_RIGHT).cx
		, m_ptWindow.y, KControlDecorator::RES_DESTINFO_RIGHT, prcClip, 0);

	// DrawText

	RECT rc = { 
		m_ptWindow.x + LAYOUT_BORDER,
		m_ptWindow.y + LAYOUT_BORDER,
		m_ptWindow.x + LAYOUT_BORDER + LAYOUT_BAR_WIDTH,
		m_ptWindow.y + LAYOUT_BORDER + LAYOUT_FONTHEIGHT};

	OffsetRect( &rc, m_rcInfo.left, m_rcInfo.top);

	int bk = SetBkMode( hdc, TRANSPARENT);
	COLORREF color = SetTextColor( hdc, m_nColor);
	HFONT hFont = SelectFont( hdc, m_hFont);
	DrawText( hdc, m_szName.c_str(), (int) m_szName.size(), &rc, DT_CENTER);
	SelectFont( hdc, hFont);
	SetTextColor( hdc, color);
	SetBkMode( hdc, bk);
	
	CControl::OnPaint( hdc, prcClip);
}

void CDestInfo::SetInfo( float fHP, LPCSTR pName, BYTE byKind)
{
	m_byKind = byKind;
/*
	switch( m_byKind)
	{
	//case CK_PLAYER:
	//	m_nColor = RGB( 255, 255, 255);
	//	break;

	//case CK_MONSTER:
	//	m_nColor = RGB( 255, 0, 0);
	//	break;

	default:
		m_nColor = RGB( 255, 255, 255);
		break;
	}
*/
	m_pProgressHP->m_fProgress = fHP;
	m_szName = pName;

	InvalidateRect();
}

// CButton

void CButton::Create( CControl* pctrParent, int x, int y, LPCTSTR pName, int nImage)
{
	m_nImageID = nImage;
	m_szName = pName;

	RECT rc = { x, y, x + KControlDecorator::GetSize( nImage).cx, y + KControlDecorator::GetSize( nImage).cx};

	CControl::Create( pctrParent, &rc);
}

void CButton::OnPaint(HDC hdc, LPRECT prcClip)
{
	if( m_nImageID)
		KControlDecorator::DrawBitmap( hdc, m_ptWindow.x, m_ptWindow.y, m_nImageID, prcClip, 0);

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

// CSlot

CSlot::~CSlot()
{
	ClearMacro();
}

void CSlot::ClearMacro()
{
	if( m_pMacro)
	{
		m_pMacro->UnRef();
		m_pMacro = 0;
		m_nItemID = CItemInfo::INVALIDITEMID;
	}
}

void CSlot::Create( CControl* pctrParent , int x, int y, int nClass, int nID)
{
	m_nClass = nClass;
	m_nID = nID;

	m_ptWindow.x = x;
	m_ptWindow.y = y;
	m_sizeWindow.cx = LAYOUT_ICON_SIZE;
	m_sizeWindow.cy = LAYOUT_ICON_SIZE;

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
		hItem = m_pMacro->m_hBmp;

	if( hBG || hItem)
	{
		RECT rect = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + m_sizeWindow.cx, m_ptWindow.y + m_sizeWindow.cy};

		HDC hdcMemory = CreateCompatibleDC(hdc);
		ASSERT(hdcMemory);
		if( hBG)
			CControlEx::BltBitmap( hdc, hdcMemory, rect, hBG, ITEMCOLORKEY);

		if( hItem)
			CControlEx::BltBitmap( hdc, hdcMemory, rect, hItem, ITEMCOLORKEY);
		
		DeleteDC(hdcMemory);
	}

	HPEN hPen = SelectPen( hdc, KControlDecorator::m_hEdge1);

	RECT rc = { m_ptWindow.x - 1, m_ptWindow.y - 1, m_ptWindow.x + m_sizeWindow.cx + 1, m_ptWindow.y + m_sizeWindow.cy + 1};
	Control::DrawBox( hdc, &rc, prcClip);
	SelectPen( hdc, hPen);

	if( m_nSelCount > 0) {
		
		HFONT hFont = SelectFont( hdc, KControlDecorator::m_hFont);
		COLORREF nColor = SetTextColor( hdc, RGB( 255, 255, 255) );
		int bk = SetBkMode( hdc, TRANSPARENT);

		char buf[ MAX_PATH];

		if( m_nSelCount > 999)
			sprintf( buf, "...");
		else
			sprintf( buf, "%d", m_nSelCount);

		TextOut(
			hdc,
			m_ptWindow.x + 3,
			m_ptWindow.y + 3,
			buf,
			strlen( buf));

		SelectFont( hdc, hFont);
		SetTextColor( hdc, nColor);
		SetBkMode( hdc, bk);
	}

	CControl::OnPaint( hdc, &rcClip);
}

void CSlot::OnPaint()
{
	CControl::OnPaint();

	if( m_pMacro && m_pMacro->IsType( KMacro::CMacroBase::MT_SKILL)) {
		KMacro::CSkill* pSkill = ( KMacro::CSkill*) m_pMacro;
		if( pSkill->WantShowTimer()) {
			float fRate = pSkill->GetDelayAmount();

//			char buff[20];
//			sprintf(buff, "%.02f", fRate);
//			CResource::m_pFont->DrawText((float)(m_ptWindow.x),  (float)(m_ptWindow.y), 
//				D3DCOLOR_ARGB(255,255,255,0), buff);

			const float fX = float( m_ptWindow.x);
			const float fY = float( m_ptWindow.y);
			const float fSize = float( m_sizeWindow.cx);
			const float fHalfSize = fSize * 0.5f;

			D3DXVECTOR4 vBuffer[ 7] = {
					D3DXVECTOR4( fX	+ fHalfSize	, fY + fHalfSize	, 0.9f, 1.0f),
					D3DXVECTOR4( fX + fHalfSize	, fY + fHalfSize	, 0.9f, 1.0f),
					D3DXVECTOR4( fX + fHalfSize	, fY				, 0.9f, 1.0f),
					D3DXVECTOR4( fX + fHalfSize	, fY				, 0.9f, 1.0f),
					D3DXVECTOR4( fX + fHalfSize	, fY				, 0.9f, 1.0f),
					D3DXVECTOR4( fX + fHalfSize	, fY				, 0.9f, 1.0f),
					D3DXVECTOR4( fX + fHalfSize	, fY				, 0.9f, 1.0f),
				};

			D3DXVECTOR4 vStatic[ 4] = {
					D3DXVECTOR4( fX + fSize		, fY				, 0.9f, 1.0f),
					D3DXVECTOR4( fX + fSize		, fY + fSize		, 0.9f, 1.0f),
					D3DXVECTOR4( fX				, fY + fSize		, 0.9f, 1.0f),
					D3DXVECTOR4( fX				, fY				, 0.9f, 1.0f),
				};

			int nTail = 0;
			const float foct = 0.125;
			D3DXVECTOR4& v = vBuffer[ 1];
			
			//eq
			float fdx = cos( D3DX_PI / 2 - fRate * D3DX_PI*2);
			float fdy = sin( D3DX_PI / 2 - fRate * D3DX_PI*2);
			float feqa = ( fdx == 0.0f)? 1.0f : fdy / fdx;

			int nVertices;
			if( fRate < foct) {
				nVertices = 7;
				v.x += fHalfSize / feqa;
				v.y -= fHalfSize;
			} else if ( fRate < foct * 3) {
				nVertices = 6;
				v.x += fHalfSize;
				v.y -= fHalfSize * feqa;
			} else if( fRate < foct * 5) {
				nVertices = 5;
				v.x += -fHalfSize / feqa;
				v.y -= -fHalfSize;
			} else if( fRate < foct * 7) {
				nVertices = 4;
				v.x += -fHalfSize;
				v.y -= -fHalfSize * feqa;
			} else {
				nVertices = 3;
				v.x += fHalfSize / feqa;
				v.y -= fHalfSize;
			}

			for( int i = 0; i < ( nVertices - 3); ++i)
				vBuffer[ i + 2] = vStatic[ 7 - nVertices + i];

			CResource::m_pDevice->SetRenderState( D3DRS_LIGHTING, FALSE);
			CResource::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, TRUE);
			CResource::m_pDevice->SetRenderState( D3DRS_ZENABLE, FALSE);
			CResource::m_pDevice->SetRenderState( D3DRS_TEXTUREFACTOR, D3DCOLOR_ARGB( 128, 0,0,0));
			CResource::m_pDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_NONE);

			CResource::m_pDevice->SetTextureStageState( 0, D3DTSS_COLOROP,   D3DTOP_SELECTARG1);
			CResource::m_pDevice->SetTextureStageState( 0, D3DTSS_COLORARG1, D3DTA_TFACTOR );
			CResource::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAOP,   D3DTOP_SELECTARG1);
			CResource::m_pDevice->SetTextureStageState( 0, D3DTSS_ALPHAARG1, D3DTA_TFACTOR );
			CResource::m_pDevice->SetTextureStageState( 1, D3DTSS_COLOROP,   D3DTOP_DISABLE );

			CResource::m_pDevice->SetFVF( D3DFVF_XYZRHW);

			#ifdef _USE_DRAWPRIMITIVEUP
			CResource::m_pDevice->DrawPrimitiveUP( D3DPT_TRIANGLEFAN, nVertices - 2, vBuffer, sizeof( D3DXVECTOR4));
			#else
			DrawPrimitiveUPTest( D3DPT_TRIANGLEFAN, nVertices - 2, vBuffer, sizeof( D3DXVECTOR4), sizeof( D3DXVECTOR4) * nVertices);
			#endif

			CResource::m_pDevice->SetRenderState( D3DRS_LIGHTING, TRUE);
			CResource::m_pDevice->SetRenderState( D3DRS_ALPHABLENDENABLE, FALSE);
			CResource::m_pDevice->SetRenderState( D3DRS_CULLMODE, D3DCULL_CCW);
			CResource::m_pDevice->SetRenderState( D3DRS_ZENABLE, TRUE);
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
		m_nClass == QUICKSLOT_SEL )		// 드래그 가능한 슬롯
	SetCapture();

	m_pt = pt;
}

void CSlot::OnUseItem()
{
	if( m_pMacro && m_pMacro->IsUseable() && CGame_Character::m_Master && !CGame_Character::m_Master->m_iDie)
		KSocket::WritePacket( C2S_USEITEM, "d", m_nItemID);
}

void CSlot::OnRButtonUp(POINT pt, WPARAM wParam)
{
//	ReleaseCapture();	
	if( pt.x == m_pt.x && pt.y == m_pt.y)
		OnUseItem();
}

void CSlot::OnRButtonDown(POINT pt, WPARAM wParam)
{
	TRACE( "CSLOT BUTTON DOWN\n");
//	SetCapture();
	m_pt = pt;
}

void CSlot::OnLButtonUp(POINT pt, WPARAM wParam)
{
	TRACE( "CSLOT BUTTON UP\n");
	
	KGameSys::SetDrag( -1);

	CControl *pControl = Control::CContext::ControlFromPoint(pt);
	if( pControl && pControl != &Control::CContext::m_ctrRoot)
	{
		if( pt.x == m_pt.x && pt.y == m_pt.y && m_pMacro) {
			if( m_pMacro->IsType( KMacro::CMacroBase::MT_SYSTEM) || 
				m_pMacro->IsType( KMacro::CMacroBase::MT_SKILL) && m_nClass == QUICKSLOT )
				m_pMacro->OnLButtonClk();
		} else {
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
		CItemInfo* pInfo = KMainCharInfo::FindItemFromIID(m_nItemID);
		if( pInfo && m_pMacro) {
			KWindowCollector::MoveItemDlg( KWindowCollector::MOVEITEM_DROP, m_nItemID, pInfo->wIndex, pInfo->nNum);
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


void CSlot::Run()
{
	if( NULL == m_pMacro)
		return;

	switch( m_pMacro->GetType())
	{
	case KMacro::CMacroBase::MT_SKILL:
	case KMacro::CMacroBase::MT_SYSTEM:
		m_pMacro->OnLButtonClk();
		break;

	case KMacro::CMacroBase::MT_ITEM:
		{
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
	
void CSlot::OnPutOnOff()
{
	if( !m_pMacro)
		return;

	CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( m_nItemID);
	if( NULL == pItemInfo)
		return;

	if( ( m_nClass == WEAR_INVENTORY || m_nClass == INVENTORY || m_nClass == QUICKSLOT) && m_pMacro->IsWearable() ) 
	{
		if( !m_pMacro)
			return;
		if( !m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM))
			return;

		BYTE byLimit = ( ( KMacro::CItem*) m_pMacro )->m_byLimit;

		if( byLimit != KMainCharInfo::m_byJob)
			return;

		if( pItemInfo->IsWearItem()) {
			KSocket::WritePacket( C2S_PUTOFFITEM, "d", m_nItemID);
		} else {

			KMacro::CItem* pSrc = ( KMacro::CItem*)m_pMacro;
			for( KMainCharInfo::t_itemInfo::iterator it = KMainCharInfo::m_vItemInfo.begin();
				it != KMainCharInfo::m_vItemInfo.end(); 
				++it) 
			{
				CItemInfo& rInfo = *it;
				KMacro::CItem* pDest = KMacro::FindItem( rInfo.wIndex);
				if( pDest && 
					pDest->m_nBigClass == pSrc->m_nBigClass &&
					pDest->m_nSmallClass == pSrc->m_nSmallClass)
					KSocket::WritePacket( C2S_PUTOFFITEM, "d", rInfo.nIID);
			}

			KSocket::WritePacket( C2S_PUTONITEM, "d", m_nItemID);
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
			m_nItemID = m_sDragInfo.m_pFromSlot->m_nItemID;
			SetMacro( m_sDragInfo.m_pFromSlot->GetMacro());
		}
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
	
	InvalidateRectScreen( &m_rcClip);

	return TRUE;
}

void CSlot::OnMouseLeave(POINT pt, WPARAM wParam)
{
	KGameSys::SetToolTip( "");
}

void CSlot::OnMouseMove(POINT pt, WPARAM wParam)
{
	if( GetCapture() == this)
	{
		if( m_pMacro && wParam & MK_LBUTTON ) {
			KGameSys::SetDrag( m_pMacro->m_dwKey);
			KGameSys::SetToolTip( "");
		}
	}
	else if( Control::CContext::m_pctrTrack != this)
	{
		Control::CContext::SetTrack( this);

		std::string tip;

		if( m_nClass == TRASH && KMsg::Get( 162)) {
			tip = KMsg::Get( 162);
		} else if( m_pMacro && m_pMacro->IsType( KMacro::CMacroBase::MT_ITEM)) {

			if( IsStore( m_nClass) || m_nClass == CSlot::TRADE_UPLOAD || m_nClass == CSlot::TRADE_MYSLOT || m_nClass == CSlot::TRADE_PARTNERSLOT) {
				DWORD flag = KMacro::CItem::USESECONDARYCOUNT;
				if( IsStore( m_nClass))
					flag |= KMacro::CItem::SHOWPRICE;

				(( KMacro::CItem*)m_pMacro)->MakeTip( tip, m_nItemID , m_nSelCount, flag);
			}
			else
				(( KMacro::CItem*)m_pMacro)->MakeTip( tip, m_nItemID , m_nSelCount);

		} else if( m_pMacro)
			m_pMacro->GetToolTipString( tip);

		KGameSys::SetToolTip( tip.c_str() );
	}
}

// Quick Slot

void CQuickSlot::Validate()
{
	UpdateSlotData( TRUE);

	for( int page = 0; page < PAGE_COUNT; ++page)
		for( int slot = 0; slot < SLOT_COUNT; ++slot)
		{
			int iid = m_vTable[ page][ slot].m_nItemID;
			if( CItemInfo::INVALIDITEMID != iid &&  KMainCharInfo::FindItemFromIID( iid) == NULL)
				m_vTable[ page][ slot].Clear();
		}

	UpdateSlotData( FALSE);
}

void CQuickSlot::OnMessage( int nType, CControl* pFrom)
{
	if( nType == CM_BUTTON_CLICK)
	{
		int nPage = m_nPage;

		CButton* pButton = ( CButton*) pFrom;
		if( stricmp( pButton->m_szName.c_str(), "left") == 0) {
			nPage--;
		} else if( stricmp( pButton->m_szName.c_str(), "right") == 0) {
			nPage++;
		}

		nPage = max( 0, min( PAGE_COUNT-1, nPage));

		OnChangePage( nPage);
	}

	CControl::OnMessage( nType, pFrom);
}

void CQuickSlot::UpdateSlotData( BOOL bToTable)
{
	for( int i = 0; i < SLOT_COUNT; ++i)
	{
		if( bToTable)
		{
			m_vTable[ m_nPage][ i].m_dwMacroKey = m_vSlot[ i].GetMacro();
			m_vTable[ m_nPage][ i].m_nItemID = m_vSlot[ i].m_nItemID;
		}
		else
		{
			m_vSlot[ i].SetMacro( m_vTable[ m_nPage][ i].m_dwMacroKey );
			m_vSlot[ i].m_nItemID = m_vTable[ m_nPage][ i].m_nItemID;
		}
	}

	InvalidateRect();
}

void CQuickSlot::OnChangePage( int nPage)
{
	if( m_nPage == nPage)
		return;

	for( int i = 0; i < SLOT_COUNT; ++i)
	{
		m_vTable[ m_nPage][ i].m_dwMacroKey = m_vSlot[ i].GetMacro();
		m_vTable[ m_nPage][ i].m_nItemID = m_vSlot[ i].m_nItemID;

		m_vSlot[ i].SetMacro( m_vTable[ nPage][ i].m_dwMacroKey );
		m_vSlot[ i].m_nItemID = m_vTable[ m_nPage][ i].m_nItemID;
	}

	m_nPage = nPage;

	InvalidateRect();
}

#define PROFILEVERSION		1
#define VALIDPROFILESIZE	( sizeof( m_vTable) + sizeof( DWORD) * 2)

void CQuickSlot::LoadTable()
{
	std::strstream name;
	name << "./data/profile/" << "[" << (int)KMainCharInfo::m_byServerID << "]" << KMainCharInfo::m_szName.c_str() << ".sys" << std::ends;

	FILE* fp = fopen( name.str(), "rb");
	if( !fp)
		return;
	
	fseek( fp, 0, SEEK_END);
	int size = ftell( fp);

	if( size != VALIDPROFILESIZE)
		return;

	rewind( fp);

	char* p = ( char*) _alloca( VALIDPROFILESIZE);

	fread( p, 1, VALIDPROFILESIZE, fp);
	Decode( 4, (BYTE*)p, VALIDPROFILESIZE);

	fclose( fp);

	int version = 0;
	p = ReadPacket( p, "d", &version);

	if( version != PROFILEVERSION)
		return;

	ReadPacket( p, "dm", &m_dwSelSlotKey, &m_vTable, sizeof( m_vTable));
}

void CQuickSlot::SaveTable()
{
	UpdateSlotData( TRUE);

	std::strstream name;
	name << "./data/profile/" << "[" << (int)KMainCharInfo::m_byServerID << "]" << KMainCharInfo::m_szName.c_str() << ".sys" << std::ends;

	FILE* fp = fopen( name.str(), "wb");
	if( !fp)
		return;

	char* p = ( char*) _alloca( VALIDPROFILESIZE);

	char* pEnd = WritePacket( p, "ddm", PROFILEVERSION, m_dwSelSlotKey, &m_vTable, sizeof( m_vTable));
	ASSERT( ( pEnd - p) == VALIDPROFILESIZE);

	Encode( 4, (BYTE*) p, VALIDPROFILESIZE);

	fwrite( p, 1, VALIDPROFILESIZE, fp);

	fclose( fp);
}

void CQuickSlot::Run( int index)
{
	if( index >= 0 && index < SLOT_COUNT) {
		m_vSlot[ index].Run();
	}
}

CQuickSlot::CQuickSlot() : m_hFont( 0), m_nPage( 0), m_dwSelSlotKey( 0)
{
	LoadTable();

	int nInfoWidth = LAYOUT_ICON_SIZE + LAYOUT_BORDER * 2;
	int nInfoHeight = LAYOUT_ICON_SIZE * ( SLOT_COUNT+1) + LAYOUT_BORDER * ( SLOT_COUNT + 3) + KControlDecorator::GetSize( KControlDecorator::RES_ARROW_LEFT).cy + 3;

	m_sizeWindow.cx = KControlDecorator::GetSize( KControlDecorator::RES_QUICKSLOT_TOP).cx;
	m_sizeWindow.cy = nInfoHeight +
		KControlDecorator::GetSize( KControlDecorator::RES_QUICKSLOT_TOP).cy +
		KControlDecorator::GetSize( KControlDecorator::RES_QUICKSLOT_BOTTOM).cy;

	ASSERT( ( m_sizeWindow.cx - nInfoWidth) >= 0);

	m_rcInfo.left = 0; m_rcInfo.top = 0;
	m_rcInfo.right = nInfoWidth;
	m_rcInfo.bottom = nInfoHeight;

	OffsetRect( &m_rcInfo, ( m_sizeWindow.cx - nInfoWidth) / 2, 
		KControlDecorator::GetSize( KControlDecorator::RES_QUICKSLOT_TOP).cy);
}

CQuickSlot::~CQuickSlot()
{
	m_dwSelSlotKey = 0;
	if( m_SelSlot.m_pMacro)
		m_dwSelSlotKey = m_SelSlot.m_pMacro->m_dwKey;

	Reset();
	SaveTable();
}

void CQuickSlot::Reset()
{
	DeleteObject( m_hFont);
	m_hFont = 0;

	DeleteObject( m_hFontSmall);
	m_hFontSmall = 0;
}

void CQuickSlot::Create()
{
	SetPosition( "quickslot", KWindowCollector::GetViewWidth() - m_sizeWindow.cx, 50);

	if( !CMovableControl::Create())
		return;

	int nX = m_ptWindow.x + LAYOUT_BORDER + m_rcInfo.left;
	int nY = m_ptWindow.y + LAYOUT_BORDER + m_rcInfo.top;

	m_SelSlot.Create( this, nX, nY, CSlot::QUICKSLOT_SEL, 0);
	nY += ( LAYOUT_BORDER * 2 + LAYOUT_ICON_SIZE);

	for( int i = 0; i < SLOT_COUNT; ++i)
	{
		m_vSlot[ i].Create( this, nX, nY, CSlot::QUICKSLOT, i);
		nY += ( LAYOUT_BORDER + LAYOUT_ICON_SIZE);
	}

	// CreateButton

	m_ctrlLeftButton.Create( this, m_ptWindow.x + m_rcInfo.left, nY, "left", KControlDecorator::RES_ARROW_LEFT);
	m_ctrlRightButton.Create( this, m_ptWindow.x + m_rcInfo.right - KControlDecorator::GetSize( KControlDecorator::RES_ARROW_RIGHT).cx,
		nY, "right", KControlDecorator::RES_ARROW_RIGHT);

	m_hFont = Control::CreateFont(Control::CodePageToLanguage(GetACP()), LAYOUT_FONTHEIGHT);
	m_hFontSmall = Control::CreateFont(Control::CodePageToLanguage(GetACP()), SMALL_FONT_HEIGHT);

	UpdateSlotData( FALSE);
	m_SelSlot.SetMacro( m_dwSelSlotKey);
	
	InvalidateRect();
}

void CQuickSlot::OnPaint(HDC hdc, LPRECT prcClip)
{
	// DrawImage
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x, m_ptWindow.y, KControlDecorator::RES_QUICKSLOT_TOP, prcClip, 0); 
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x, m_ptWindow.y + m_sizeWindow.cy - KControlDecorator::GetSize( KControlDecorator::RES_QUICKSLOT_BOTTOM).cy,
		KControlDecorator::RES_QUICKSLOT_BOTTOM, prcClip, 0);
	
	CControl::OnPaint( hdc, prcClip);

	// 
	RECT rcIcon = { m_ptWindow.x, m_ptWindow.y, m_ptWindow.x + LAYOUT_ICON_SIZE + 3, m_ptWindow.y + LAYOUT_ICON_SIZE + 3};

	OffsetRect( &rcIcon, m_rcInfo.left, m_rcInfo.top);

	int bk = SetBkMode( hdc, TRANSPARENT);
	COLORREF color = SetTextColor( hdc, TEXTCOLOR_GENERAL);
	HFONT hFont = SelectFont( hdc, m_hFont);

	OffsetRect( &rcIcon, LAYOUT_BORDER - 1, LAYOUT_BORDER - 1 + LAYOUT_BORDER * 2 + LAYOUT_ICON_SIZE);

	static char buf[ MAX_PATH];

	HPEN hPen = SelectPen( hdc, KControlDecorator::m_hEdge1);

	for( int i = 0; i < SLOT_COUNT; ++i)
	{
		sprintf( buf, "%d", i+1);
		TextOut( hdc, rcIcon.left + LAYOUT_BORDER, rcIcon.top + LAYOUT_BORDER, buf, strlen( buf));
		OffsetRect( &rcIcon, 0, LAYOUT_ICON_SIZE + LAYOUT_BORDER);		
	}

	int offset = m_ctrlRightButton.m_ptWindow.x - m_ctrlLeftButton.m_ptWindow.x - m_ctrlLeftButton.m_sizeWindow.cx;
	offset -= ( m_nPage == 9) ? SMALL_FONT_HEIGHT : SMALL_FONT_HEIGHT / 2;
	offset /= 2;

	sprintf( buf, "%d", m_nPage + 1);
	SelectFont( hdc, m_hFontSmall);
	TextOut(
		hdc,
		m_ctrlLeftButton.m_ptWindow.x + m_ctrlLeftButton.m_sizeWindow.cx + offset,
		m_ctrlLeftButton.m_ptWindow.y,
		buf,
		strlen( buf));

	SelectPen( hdc, hPen);

	SelectFont( hdc, hFont);
	SetTextColor( hdc, color);
	SetBkMode( hdc, bk);
	
}

void CQuickSlot::OnLButtonDown(POINT pt, WPARAM wParam)
{
	if( pt.y < ( m_ptWindow.y + m_rcInfo.top)) {
		m_ptFrom = pt;
		SetCapture();
	} else {
		m_ptFrom.x = -1;
	}
}

// CMainBar
CMainBar::CMainBar()
{
	int nInfoWidth = LAYOUT_ICON_SIZE * SLOT_COUNT + LAYOUT_BORDER * ( SLOT_COUNT + 1);
	int nInfoHeight = LAYOUT_ICON_SIZE + LAYOUT_BORDER * 2;

	m_sizeWindow.cx = nInfoWidth + 
		KControlDecorator::GetSize( KControlDecorator::RES_MAINBAR_LEFT).cx +
		KControlDecorator::GetSize( KControlDecorator::RES_MAINBAR_RIGHT).cx ;

	m_sizeWindow.cy = KControlDecorator::GetSize( KControlDecorator::RES_MAINBAR_LEFT).cy;

	ASSERT( ( m_sizeWindow.cy - nInfoHeight) >= 0);

	m_rcInfo.left = 0; m_rcInfo.top = 0;
	m_rcInfo.right = nInfoWidth;
	m_rcInfo.bottom = nInfoHeight;

	OffsetRect( &m_rcInfo, 
		KControlDecorator::GetSize( KControlDecorator::RES_MAINBAR_LEFT).cx,
		( m_sizeWindow.cy - nInfoHeight) / 2);
}

void CMainBar::Create()
{
	SetPosition( "mainbar", KWindowCollector::GetViewWidth() - m_sizeWindow.cx, 0);

	if( !CMovableControl::Create())
		return;

	for( int i = 0; i < SLOT_COUNT; ++i)
	{
		m_vSlot[ i].Create( this, 
		m_rcInfo.left + m_ptWindow.x + LAYOUT_BORDER + ( LAYOUT_BORDER + LAYOUT_ICON_SIZE) * i,
		m_rcInfo.top + m_ptWindow.y + LAYOUT_BORDER, CSlot::MAINBAR, i);
	}

	m_vSlot[ 0].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 0);
	m_vSlot[ 1].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 1);
	m_vSlot[ 2].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 2);
	m_vSlot[ 3].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 3);
	m_vSlot[ 4].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 4);
	m_vSlot[ 5].SetMacro( KMacro::CMacroBase::MT_SYSTEM, 5);

	InvalidateRect();
}

void CMainBar::OnPaint(HDC hdc, LPRECT prcClip)
{
	// DrawImage
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x, m_ptWindow.y, KControlDecorator::RES_MAINBAR_LEFT, prcClip, 0); 
	KControlDecorator::DrawBitmap( hdc, m_ptWindow.x + m_rcInfo.right, m_ptWindow.y, KControlDecorator::RES_MAINBAR_RIGHT, prcClip, 0);
	
	CControl::OnPaint( hdc, prcClip);
}

void CMainBar::OnLButtonDown(POINT pt, WPARAM wParam)
{
	if( ( pt.x < ( m_ptWindow.x + m_rcInfo.left)) ||
		( pt.x > ( m_ptWindow.x + m_rcInfo.right)) )
	{
		m_ptFrom = pt;
		SetCapture();
	}
	else
	{
		m_ptFrom.x = -1;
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

	if( stricmp( pKey, "chatting") == 0) {
		nDefaultX = 0;
		nDefaultY = KWindowCollector::GetViewHeight() - 139;
	}

	static char buf[ MAX_PATH];

	char pDefaultUser[] = "default";
	LPCTSTR pUser = KMainCharInfo::m_szName.c_str();

	int ret = _snprintf( buf, MAX_PATH, "layout_%s_x", pKey);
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

// CTab
void CTab::OnPaint( HDC hdc, LPRECT prcClip)
{

}



}
#endif