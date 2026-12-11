#include "StdAfx.h"
#include "editor.h"
#ifdef	GAME
#include "XSystem.h"
#include "main.h"
#include "control.h"
#include "china\china.h"
#endif

#define WHEEL_DELTA 120

//using namespace Control;

static DWORD g_nCompColor[ 4 ] = { RGB( 255, 0, 0 ),
								RGB( 255, 0 , 255 ),
								RGB( 0, 0, 255 ),
								RGB( 0, 255, 0 ) };


static int ToString(CEditor::CChar *pChar, int nChar, char *pString)
{
	int len = 0;	
	while (nChar > 0) {
		nChar--;
		wchar_t nCode = (pChar++)->m_nCode;
		if (nCode & 0xff00) {
			*pString++ = nCode >> 8;
			*pString++ = (char)nCode;		
			len += 2;
		}
		else {
			*pString++ = (char)nCode;
			len++;			
		}
	}

	return len;
}

static int Count(CEditor::CChar *pChar, int nChar)
{
	int	len = 0;
	while (nChar > 0) {
		nChar--;
		wchar_t nCode = (pChar++)->m_nCode;
		if (nCode & 0xff00)
			len += 2;
		else
			len++;
	}
	return len;
}


void	CEditor::CLine::Init()
{
	m_pChar = NULL;
	m_nChar = 0;
	m_nHeight = 0;
	m_nReserve = 0;
}

void	CEditor::CLine::SetChar(int nChar)
{
	if (m_nReserve < nChar) {
		m_nReserve = (nChar + 32) & ~31;
		m_pChar = (CChar *) realloc(m_pChar, sizeof(CChar) * m_nReserve);
	}
	m_nChar = nChar;
}

CEditor::CEditor(void)
{
	m_nLine = 0;
	m_pLine = 0;
	m_szComStr = 0;
	m_byComAttr = 0;        


	Reset();
}

BOOL CEditor::Create(CControl *pctrParent, LPRECT prcWindow, int nStyle)
{
	CControl::Create(pctrParent, prcWindow);

#ifdef	GAME
	CreateDC();
#endif

	m_hWnd = Control::CContext::m_hWnd;
//	if (m_nCodePage == 0) /* == CP_ACP */
//		m_nCodePage = Control::m_nCodePage;
	m_nCodePage = Control::m_nClientCP;

    //커렛을 그려준다.
	if (!m_hFont) 
    {
		BREAK();
		m_hFont =  (HFONT) GetStockObject( SYSTEM_FIXED_FONT);
		HDC hdc = GetDC( m_hWnd );
		HFONT hFont = (HFONT) SelectObject( hdc, m_hFont); 
		TEXTMETRIC	tm;
		GetTextMetrics( hdc, &tm );
		SelectObject(hdc, hFont);
		ReleaseDC( m_hWnd, hdc );
		m_sizeCaret.cy = tm.tmHeight;
	}

	m_nStyle = nStyle;
	m_sizeCaret.cx = GetSystemMetrics( SM_CXBORDER );

    Clear();

	return TRUE;
}

void	CEditor::Reset()
{
	if (IsInitialized() && GetFocus() == this) {
		m_pParent->SetFocus();
	}

	for (int n = 0; n < m_nLine; n++) {
		SAFE_DELETE(m_pLine[n].m_pChar);
	}

	SAFE_DELETE(m_pLine);
	SAFE_DELETE(m_szComStr);
	SAFE_DELETE(m_byComAttr);

	m_nLine = 0;
	m_pLine = NULL;
	m_nLimit = 0x7fffffff;
	m_hFont = 0;
	m_nCodePage = 0;
	m_nColor = RGB(0, 0, 0);
	m_szComStr = 0;
	m_byComAttr = 0;
	m_nComSize = 0;
	m_nComReserve = 0;
	m_pParent = 0;
}

void CEditor::Clear()
{

    for (int n = 0; n < m_nLine; n++) {
        SAFE_DELETE(m_pLine[n].m_pChar);
    }

	SAFE_DELETE(m_pLine);

	m_ptCaret.x = 0;
	m_ptCaret.y = 0;
	m_ptScroll.x = m_ptScroll.y = 0;
	m_pLine = NULL;
	m_nLine = 0;
	m_nReserve = 0;
	m_nWidth = 0;
	m_nWrap = 0x7fffffff;
	m_nCharW = m_nCharA = 0;

	SetLine(1);
	m_pLine[0].Init();
	m_pLine[0].m_nHeight = m_sizeCaret.cy;
	m_nHeight = m_sizeCaret.cy;

	m_idxAnchor.m_nLine = 0;
	m_idxAnchor.m_nColumn = 0;
	m_idxCaret.m_nLine = 0;
	m_idxCaret.m_nColumn = 0;

	if (m_nStyle & WRAP)
		m_nWidth = m_nWrap = m_sizeWindow.cx - m_sizeCaret.cx;


	InvalidateRect();
	DisplayCaret();
}

void    CEditor::SetLine(int nLine)
{
	if (m_nReserve < nLine) {
        // 63이 한라인의 최고 라인수 인듯
        // 63보다 크면 그수 그대로 출력하고 작으면 63으로
		m_nReserve = (nLine + 63) & ~63;
		m_pLine = (CLine *) realloc(m_pLine, sizeof(CLine) * m_nReserve);
	}
	m_nLine = nLine;
}

void CEditor::DisplayCaret()
{

	if (GetFocus() == this) {
#ifdef	GAME
		RECT rect = { m_ptCaret.x, m_ptCaret.y, m_ptCaret.x + m_sizeCaret.cx, m_ptCaret.y + m_sizeCaret.cy};
		OffsetRect(&rect, m_ptWindow.x, m_ptWindow.y);
		IntersectRect(&rect, &rect, &m_rcClip);
		m_pDC->CreateCaret(m_nColor, &rect);
#else
		HideCaret( m_hWnd );
		DestroyCaret();

		RECT rect = { m_ptCaret.x, m_ptCaret.y, m_ptCaret.x + m_sizeCaret.cx, m_ptCaret.y + m_sizeCaret.cy};
		OffsetRect(&rect, m_ptWindow.x, m_ptWindow.y);
		IntersectRect(&rect, &rect, &m_rcClip);
		CreateCaret(m_hWnd, NULL, rect.right - rect.left, rect.bottom - rect.top);
		SetCaretPos(rect.left, rect.top);
		ShowCaret( m_hWnd );
#endif
		if ( !(Control::CContext::m_dwProperty & IME_PROP_AT_CARET ))
			SetCompositionWindowPos();

	}
#ifndef	GAME
	if (m_nWidth + m_sizeCaret.cx > m_sizeWindow.cx) {
		EnableScrollBar(m_hWnd, SB_HORZ, ESB_ENABLE_BOTH);
		SetScrollRange(m_hWnd, SB_HORZ, 0, m_nWidth - m_sizeWindow.cx + m_sizeCaret.cx, FALSE);
		SetScrollPos(m_hWnd, SB_HORZ, m_ptScroll.x, TRUE);
	}
	else
		EnableScrollBar(m_hWnd, SB_HORZ, ESB_DISABLE_BOTH);
	if (m_nHeight > m_sizeWindow.cy) {
		EnableScrollBar(m_hWnd, SB_VERT, ESB_ENABLE_BOTH);
		SetScrollRange(m_hWnd, SB_VERT, 0, m_nHeight - m_sizeWindow.cy, FALSE);
		SetScrollPos(m_hWnd, SB_VERT, m_ptScroll.y, TRUE);
	}
	else
		EnableScrollBar(m_hWnd, SB_VERT, ESB_DISABLE_BOTH);
#endif
}

void CEditor::SetCompositionWindowPos()
{
	HIMC		hIMC;
    COMPOSITIONFORM Composition;

	if ( hIMC = ImmGetContext(m_hWnd) ) 
	{
		// Set composition window position near caret position
		Composition.dwStyle = CFS_POINT;
		Composition.ptCurrentPos.x = m_ptCaret.x + m_ptWindow.x;
		Composition.ptCurrentPos.y = m_ptCaret.y + m_ptWindow.y;
		ImmSetCompositionWindow(hIMC, &Composition);

		ImmReleaseContext(m_hWnd,hIMC);
	}
}

void	CEditor::OnPaint(HDC hdc, LPRECT prcClip)
{
	RECT rcClip = m_rcClip;
	if (IntersectRect(&m_rcClip, &m_rcClip, prcClip)) {
		HFONT hFont = (HFONT) SelectObject(hdc, m_hFont);
		COLORREF nColor = SetTextColor(hdc, m_nColor);
		int nBkMode = SetBkMode(hdc, TRANSPARENT);

		int nHeight = m_rcClip.top - m_ptWindow.y;
		int nLine = LineFromPos(&nHeight);
		int nComLine;
		if (Control::CContext::m_nState & Control::STATE_COMPOSE) {
			DrawComposition(hdc, FALSE);
			nComLine = m_idxCaret.m_nLine;
		}
		else
			nComLine = m_nLine;

		for ( ; ; ) {
			if (nLine == m_nLine) 
				break;
			if (nHeight >= m_rcClip.bottom - m_ptWindow.y) 
				break;
			if (nLine != nComLine)
				DrawLine(hdc, nHeight, nLine);
			nHeight += m_pLine[nLine].m_nHeight;
			nLine++;
		}
		SetBkMode(hdc, nBkMode);
		SetTextColor(hdc, nColor);
		SelectObject(hdc, hFont);
		CControl::OnPaint(hdc, &m_rcClip);
	}

    m_rcClip = rcClip;
}

void	CEditor::DrawLine(HDC hdc, int y, int line)
{
	int	nChar = m_pLine[line].m_nChar;
	char    *pString = (char *)_alloca(nChar * 2);
	LPWSTR	lpGlyphs = (LPWSTR) _alloca(nChar * sizeof(WCHAR));
	int *pDxWidth = (int *) _alloca(nChar * sizeof(int));
	int len;
	if (m_nStyle & PASSWORD) {
		len = nChar;
		memset(pString, '*', nChar);
	}
	else
		len = ToString(m_pLine[line].m_pChar, nChar, pString);
	GetTextExtent(hdc, pString, len, pDxWidth, lpGlyphs); /* == nChar */

	int nWrap = m_nWrap;
	LPSTR str = pString;
	for (len = 0; len < nChar; len++) {
		if ((nWrap -= *pDxWidth) < 0) {
//			::ExtTextOut(hdc, -m_ptScroll.x + m_ptWindow.x, y + m_ptWindow.y, 
//				ETO_CLIPPED | ETO_GLYPH_INDEX, &m_rcClip, (LPCSTR) lpGlyphs, len, NULL);
//			lpGlyphs += len;
			::ExtTextOut(hdc, -m_ptScroll.x + m_ptWindow.x, y + m_ptWindow.y, 
				ETO_CLIPPED, &m_rcClip, pString, (int)(str - pString), NULL);
			pString = str;
			y += m_sizeCaret.cy;
			nChar -= len;
			len = 0;
			nWrap = m_nWrap - *pDxWidth;
		}		
		if (::IsDBCSLeadByteEx(m_nCodePage, *str))
			str += 2;
		else
			str++;
		pDxWidth++;
	}
//	::ExtTextOut(hdc, -m_ptScroll.x + m_ptWindow.x, y + m_ptWindow.y, 
//		ETO_CLIPPED | ETO_GLYPH_INDEX, &m_rcClip, (LPCSTR) lpGlyphs, len, NULL);
	::ExtTextOut(hdc, -m_ptScroll.x + m_ptWindow.x, y + m_ptWindow.y, 
		ETO_CLIPPED, &m_rcClip, pString, (int)(str - pString), NULL);
}

void	CEditor::UpdateComposition()
{
	HDC hdc = GetDC(m_hWnd);
	HFONT hFont = (HFONT) SelectObject(hdc, m_hFont);
	DrawComposition(hdc, TRUE);
	SelectObject(hdc, hFont);
	ReleaseDC(m_hWnd, hdc);
}

void	CEditor::DrawComposition(HDC hdc, BOOL bUpdateCaret)
{
	CLine   *pLine = &m_pLine[m_idxCaret.m_nLine];
	int yStart;
	int y = yStart = YPosFromChar(m_idxCaret.m_nLine);

	// draw before caret
	int	nChar = pLine->m_nChar;
	char    *pString = (char *)_alloca(nChar * 2);
	LPWSTR	lpGlyphs = (LPWSTR) _alloca(nChar * sizeof(WCHAR));
	int *pDxWidth = (int *) _alloca( nChar * sizeof(int));
	int len = ToString(pLine->m_pChar, nChar, pString);
	GetTextExtent(hdc, pString, len, pDxWidth, lpGlyphs);
	int nWrapRight = m_nWrap - m_ptScroll.x;
	int x = -m_ptScroll.x;
	len = 0;

	LPSTR str = pString;
	for (int n = 0; n < m_idxCaret.m_nColumn; n++) {
		if ((x += pDxWidth[n]) > nWrapRight) {
			if (!bUpdateCaret)
//				::ExtTextOut(hdc, -m_ptScroll.x + m_ptWindow.x, y + m_ptWindow.y, 
//					ETO_CLIPPED | ETO_GLYPH_INDEX, &m_rcClip, (LPCSTR) lpGlyphs, len, NULL);
				::ExtTextOut(hdc, -m_ptScroll.x + m_ptWindow.x, y + m_ptWindow.y, 
					ETO_CLIPPED, &m_rcClip, pString, (int)(str - pString), NULL);
//			lpGlyphs += len;
//			len = 0;
			pString = str;
			y += m_sizeCaret.cy;
			x = pDxWidth[n]-m_ptScroll.x;
		}   
//		len++;
		if (::IsDBCSLeadByteEx(m_nCodePage, *str))
			str += 2;
		else
			str++;
	}
	if (!bUpdateCaret)
//		::ExtTextOut(hdc, -m_ptScroll.x + m_ptWindow.x, y + m_ptWindow.y, 
//			ETO_CLIPPED | ETO_GLYPH_INDEX,	&m_rcClip, (LPCSTR) &lpGlyphs[start], len, NULL);
		::ExtTextOut(hdc, -m_ptScroll.x + m_ptWindow.x, y + m_ptWindow.y, 
			ETO_CLIPPED,	&m_rcClip, pString, (int)(str - pString), NULL);
//	lpGlyphs += len;
	pString = str;

	// draw composition string
	LPWSTR	lpComGlyphs = (LPWSTR) _alloca(m_nComSize * sizeof(WCHAR));
	LPINT   lpComDxWidth = (LPINT) _alloca(m_nComSize * sizeof(int));
	GetTextExtent(hdc, m_szComStr, m_nComSize, lpComDxWidth, lpComGlyphs);
	{
		for( n = 0; ; )
		{
			if (n == m_nComCursorPos && bUpdateCaret) {
				m_ptCaret.x = x;
				m_ptCaret.y = y;
			}
			if (n >= m_nComSize)
				break;
			if (x + *lpComDxWidth > nWrapRight) {
				y += m_sizeCaret.cy;
				x = -m_ptScroll.x;
			}
			int nWidth = (::IsDBCSLeadByteEx(m_nCodePage, m_szComStr[n])) ? 2 : 1;
			if (!bUpdateCaret) {
				SetTextColor( hdc, g_nCompColor[m_byComAttr[n] & 3]);
//				::ExtTextOut( hdc, x + m_ptWindow.x, y + m_ptWindow.y, 
//					ETO_CLIPPED | ETO_GLYPH_INDEX,	&m_rcClip, (LPCSTR) lpComGlyphs, 1, NULL);
				::ExtTextOut( hdc, x + m_ptWindow.x, y + m_ptWindow.y, 
					ETO_CLIPPED,	&m_rcClip, &m_szComStr[n], nWidth, NULL);
			}
			n += nWidth;
			x += *lpComDxWidth++;
//			lpComGlyphs++;
		}
		if (!bUpdateCaret) {
			SetTextColor( hdc, m_nColor);
		}

	}

	// draw after caret
	len = 0;
	int xStart = x;
	for (n = m_idxCaret.m_nColumn; n < nChar; n++) {
		if ((x += pDxWidth[n]) > nWrapRight) {
			if (!bUpdateCaret)
//				::ExtTextOut(hdc, xStart + m_ptWindow.x, y + m_ptWindow.y, 
//					ETO_CLIPPED | ETO_GLYPH_INDEX, &m_rcClip, (LPCSTR) lpGlyphs, len, NULL);
				::ExtTextOut(hdc, xStart + m_ptWindow.x, y + m_ptWindow.y, 
					ETO_CLIPPED , &m_rcClip, pString, (int) (str - pString), NULL);
			y += m_sizeCaret.cy;
//			start += len;
//			len = 0;
			pString = str;
			xStart = -m_ptScroll.x;
			x = pDxWidth[n]-m_ptScroll.x;
		}   
//		len++;
		if (::IsDBCSLeadByteEx(m_nCodePage, *str))
			str += 2;
		else
			str++;
	}
	if (!bUpdateCaret)
//		::ExtTextOut(hdc, xStart + m_ptWindow.x, y + m_ptWindow.y, 
//			ETO_CLIPPED | ETO_GLYPH_INDEX,	&m_rcClip, (LPCSTR) lpGlyphs, len, NULL);
		::ExtTextOut(hdc, xStart + m_ptWindow.x, y + m_ptWindow.y, 
			ETO_CLIPPED, &m_rcClip, pString, (int)(str - pString), NULL);
	else {
		RECT rect = { 0, 0, m_sizeWindow.cx, m_sizeWindow.cy};

		if (rect.top < yStart)
			rect.top = yStart;
		int height = y - yStart + m_sizeCaret.cy;
		if (pLine->m_nHeight != height) {
			m_nHeight += height - pLine->m_nHeight;
			pLine->m_nHeight = height;
		}
		else if (rect.bottom > yStart + height)
			rect.bottom = yStart + height;
		InvalidateRect(&rect);
		UpdateCaret();
	}
}

int CEditor::LineFromPos(int* pY)
{
	int	nLine;
	int y = *pY + m_ptScroll.y;
	int nHeight = 0;
	for (nLine = 0; nLine < m_nLine; nLine++) {
		if ((nHeight += m_pLine[nLine].m_nHeight) > y) {
			nHeight -= m_pLine[nLine].m_nHeight;
			break;
		}
	}
	*pY = nHeight - m_ptScroll.y;
	return nLine;
}

int CEditor::GetTextExtent(HDC hdc, LPCTSTR lpString, int nCount, LPINT pDxWidth, LPWSTR lpGlyphs)
{
//    GetTextExtentExPoint(hdc, lpString, nCount, 0, NULL, alpDx, &size);
	DWORD dwFlag = GetFontLanguageInfo(hdc);
	GCP_RESULTS result;
	memset(&result, 0, sizeof(GCP_RESULTS));
	result.lStructSize = sizeof(GCP_RESULTS);
	result.lpGlyphs = lpGlyphs;
	result.nGlyphs = nCount;
	result.lpDx = pDxWidth;
	return Control::_GetCharacterPlacement(hdc, lpString, nCount, 0, &result, dwFlag);
}


void    CEditor::Load(const char *pBuffer)
{
	size_t len = strlen(pBuffer);

	wchar_t *pStart = (wchar_t *) _alloca((len + 1) * sizeof(wchar_t));
	wchar_t *pChar = pStart;

	if (Control::m_bHongKong) {
		char *pNewBuffer = (char *) _alloca(len+1);
		GB2Big(pNewBuffer, pBuffer, -1);
		pBuffer = pNewBuffer;
	}
	
	int nDouble =0;
	for ( ; *pBuffer; ) {

		if (*pBuffer & 0x80 && pBuffer[1]) 
		{
			*pChar++ = (pBuffer[0] << 8) | (unsigned char) pBuffer[1];
			pBuffer += 2;
			nDouble++;
		}
		else
			*pChar++ = *pBuffer++;
	}

	if( m_nCodePage == Control::CP_ENGLISH) // not yet translated string
	{
		for( ; --nDouble >= 0; )
			*pChar++ =' ';
	}

	*pChar = 0;
/*

	size_t len = strlen(pBuffer);

	wchar_t *pStart = (wchar_t *) _alloca((len + 1) * sizeof(wchar_t));
	wchar_t *pChar = pStart;

	for (; *pBuffer; ) {
		if (::IsDBCSLeadByteEx(m_nCodePage, *pBuffer) && pBuffer[1]) {
			*pChar++ = (pBuffer[0] << 8) | (unsigned char) pBuffer[1];
			pBuffer += 2;
		}
		else
			*pChar++ = *pBuffer++;
	}
	*pChar = 0;    
*/
	LoadW(pStart);
}

void    CEditor::LoadW(const wchar_t *pBuffer)
{	
	ReplaceSel((CChar *)pBuffer, (int) wcslen(pBuffer));
	SetSel(CIndex(0, 0), CIndex(0, 0));
}

void	CEditor::ReplaceSel(CChar *pChar, int nChar)
{

	m_nCharW += m_idxAnchor.m_nColumn;
	m_nCharA += Count(m_pLine[m_idxAnchor.m_nLine].m_pChar, m_idxAnchor.m_nColumn);
	m_nCharW += m_pLine[m_idxCaret.m_nLine].m_nChar - m_idxCaret.m_nColumn + 1;
	m_nCharA += Count(m_pLine[m_idxCaret.m_nLine].m_pChar + m_idxCaret.m_nColumn, 
		m_pLine[m_idxCaret.m_nLine].m_nChar - m_idxCaret.m_nColumn) + 1;
	for (int line = m_idxAnchor.m_nLine; line <= m_idxCaret.m_nLine; line++) {
		m_nCharW -= m_pLine[line].m_nChar+1;
		m_nCharA -= Count(m_pLine[line].m_pChar, m_pLine[line].m_nChar) + 1;
		m_nHeight -= m_pLine[line].m_nHeight;
	}


	{
		int nSize = 0;
		for (int i = 0 ; i < nChar; i++) {
			nSize += (pChar[i].m_nCode & 0xff00) ? 2 : 1;
			if (m_nCharA + nSize > m_nLimit) {
				MessageBeep(-1);
				nChar = i;
				break;
			}
		}
	}
	m_nCharW += nChar;
	m_nCharA += Count(pChar, nChar);

	// first line
	int first;
	for (first = 0; ; first++) {
		if (first == nChar) {
			break;
		}
		if (pChar[first].m_nCode == '\n')
			break;
	}
	// count line
	{
		int i;
		for (i = first, line = 0; ; i++) {
			if (i == nChar) 
				break;
			if (pChar[i].m_nCode == '\n')
				line++;
		}
	}
	if (line == 0) {
		if (m_idxAnchor.m_nLine == m_idxCaret.m_nLine) {
			// only one line
			int trail = m_pLine[m_idxCaret.m_nLine].m_nChar - m_idxCaret.m_nColumn;
			m_pLine[m_idxAnchor.m_nLine].SetChar(m_idxAnchor.m_nColumn+first+trail);
			memmove(&m_pLine[m_idxAnchor.m_nLine].m_pChar[m_idxAnchor.m_nColumn+first], 
				&m_pLine[m_idxCaret.m_nLine].m_pChar[m_idxCaret.m_nColumn], trail * sizeof(CChar));
			memcpy(&m_pLine[m_idxAnchor.m_nLine].m_pChar[m_idxAnchor.m_nColumn], pChar, first * sizeof(CChar));
		}
		else {
			// first & last line
			int trail = m_pLine[m_idxCaret.m_nLine].m_nChar - m_idxCaret.m_nColumn;
			m_pLine[m_idxAnchor.m_nLine].SetChar(m_idxAnchor.m_nColumn+first+trail);
			memmove(&m_pLine[m_idxAnchor.m_nLine].m_pChar[m_idxAnchor.m_nColumn+first], 
				&m_pLine[m_idxCaret.m_nLine].m_pChar[m_idxCaret.m_nColumn], trail * sizeof(CChar));
			memcpy(&m_pLine[m_idxAnchor.m_nLine].m_pChar[m_idxAnchor.m_nColumn], pChar, first * sizeof(CChar));
			// middle line
			int trailLine = m_nLine - (m_idxCaret.m_nLine+1);
			SetLine(m_idxAnchor.m_nLine+ trailLine+1);
			for (int i = m_idxAnchor.m_nLine+1; i <= m_idxCaret.m_nLine; i++) 
				free(m_pLine[i].m_pChar);
			memmove(&m_pLine[m_idxAnchor.m_nLine+ 1], &m_pLine[m_idxCaret.m_nLine + 1], trailLine * sizeof(CLine));

		}
		m_idxCaret.m_nLine = m_idxAnchor.m_nLine;
        // 현재 포커스?
		m_idxCaret.m_nColumn = m_idxAnchor.m_nColumn + first;
	}
	else {
		int begin;
		int i;
		if (m_idxAnchor.m_nLine == m_idxCaret.m_nLine) {
			// middle line
			int trailLine = m_nLine - (m_idxCaret.m_nLine+1);
			SetLine(m_idxAnchor.m_nLine+line + trailLine+1);
			memmove(&m_pLine[m_idxAnchor.m_nLine + line+1], &m_pLine[m_idxCaret.m_nLine+1], (trailLine)* sizeof(CLine));

			begin = first + 1;
			for (i = begin, line = 0; ; i++) {
				if (i == nChar) {
					line++;
					break;
				}
				if (pChar[i].m_nCode == '\n') {
					line++;
					m_pLine[m_idxAnchor.m_nLine+line].Init();
					m_pLine[m_idxAnchor.m_nLine+line].SetChar(i-begin);
					memcpy(m_pLine[m_idxAnchor.m_nLine+line].m_pChar, &pChar[begin], (i - begin) * sizeof(CChar));
					begin = i + 1;
				}
			}
			// last line
			int trail = m_pLine[m_idxCaret.m_nLine].m_nChar - m_idxCaret.m_nColumn;
			line += m_idxAnchor.m_nLine;
			m_pLine[line].Init();
			m_pLine[line].SetChar(i - begin + trail);
			memcpy(&m_pLine[line].m_pChar[i-begin], 
				&m_pLine[m_idxCaret.m_nLine].m_pChar[m_idxCaret.m_nColumn], trail * sizeof(CChar));
			memcpy(&m_pLine[line].m_pChar[0], &pChar[begin], (i - begin) * sizeof(CChar));
			// first line
			m_pLine[m_idxAnchor.m_nLine].SetChar(m_idxAnchor.m_nColumn+first);
			memcpy(&m_pLine[m_idxAnchor.m_nLine].m_pChar[m_idxAnchor.m_nColumn], pChar, first * sizeof(CChar));
		}
		else {
			// first line
			m_pLine[m_idxAnchor.m_nLine].SetChar(m_idxAnchor.m_nColumn+first);
			memcpy(&m_pLine[m_idxAnchor.m_nLine].m_pChar[m_idxAnchor.m_nColumn], pChar, first * sizeof(CChar));
			// middle line
			int trailLine = m_nLine - (m_idxCaret.m_nLine+1);
			SetLine(m_idxAnchor.m_nLine+line + trailLine+1);
			for (i = m_idxAnchor.m_nLine+1; i < m_idxCaret.m_nLine; i++) 
				free(m_pLine[i].m_pChar);
			memmove(&m_pLine[m_idxAnchor.m_nLine + line], &m_pLine[m_idxCaret.m_nLine], (trailLine+1)* sizeof(CLine));

			begin = first + 1;
			for (i = begin, line = 0; ; i++) {
				if (i == nChar) {
					line++;
					break;
				}
				if (pChar[i].m_nCode == '\n') {
					line++;
					m_pLine[m_idxAnchor.m_nLine+line].Init();
					m_pLine[m_idxAnchor.m_nLine+line].SetChar(i-begin);
					memcpy(m_pLine[m_idxAnchor.m_nLine+line].m_pChar, &pChar[begin], (i - begin) * sizeof(CChar));
					begin = i + 1;
				}
			}
			// last line
			line += m_idxAnchor.m_nLine;
			int trail = m_pLine[line].m_nChar - m_idxCaret.m_nColumn;
			m_pLine[line].SetChar(i - begin + trail);
			memmove(&m_pLine[line].m_pChar[i-begin], 
				&m_pLine[line].m_pChar[m_idxCaret.m_nColumn], trail * sizeof(CChar));
			memcpy(&m_pLine[line].m_pChar[0], &pChar[begin], (i - begin) * sizeof(CChar));
		}
		m_idxCaret.m_nLine = line;
		m_idxCaret.m_nColumn = i - begin;
	}    

	for (line = m_idxAnchor.m_nLine; line <= m_idxCaret.m_nLine; line++) {
        // 현재 라인의 캐릭터 개수(m_nChar)를 가지고 높이를 얻어온다.
		POINT	pt = XPosFromChar(line, m_pLine[line].m_nChar);
        // 얻어온 높이에 캐럿의 크기를 더해 실제 높이를 얻어온다.
		m_nHeight += (m_pLine[line].m_nHeight = pt.y + m_sizeCaret.cy);
		if ((pt.x += m_ptScroll.x) > m_nWidth)
			m_nWidth = pt.x;
	}
	RECT rect = { 0, 0, m_sizeWindow.cx, m_sizeWindow.cy };
	int y = YPosFromChar(m_idxAnchor.m_nLine);
	if ( y > 0)
		rect.top = y;
	InvalidateRect(&rect);

	m_idxAnchor = m_idxCaret;
	m_ptCaret = PosFromChar(m_idxCaret);
	UpdateCaret();

	if( m_pParent)
		m_pParent->OnMessage( CM_EDIT_CHANGE, this);
}

void	CEditor::SetSel(CIndex idxStart, CIndex idxEnd)
{
	m_idxAnchor = idxStart;
	m_idxCaret = idxEnd;
	m_ptCaret = PosFromChar(m_idxCaret);
	UpdateCaret();	    
}

/**
 *  총 캐릭터의 갯수로 부터 다음 x위치를 얻어온다.
 * \param nLine 라인수
 * \param nColumn 개수
 * \return 위치
 */
POINT	CEditor::XPosFromChar(int nLine, int nColumn)
{
	POINT pt = { -m_ptScroll.x, 0 };
	if (nColumn == 0)
		return pt;

	CLine   *pLine = &m_pLine[nLine];

	ASSERT( pLine);
	ASSERT( nColumn < ( pLine->m_nChar+1));
	if( !pLine || !( nColumn < ( pLine->m_nChar+1)))
		return pt;

    // 임시로 쓸 저장 버퍼를 구한다.
	LPINT   alpDx = (LPINT)_alloca((pLine->m_nChar+1)*sizeof(INT));

	GetTextExtent(pLine->m_pChar, pLine->m_nChar, alpDx);
	alpDx[pLine->m_nChar] = 0;
    // 현재 위치에서 m_nWrap 최장 거리(x)를 뺀 실제 거리를 구한다.
	int	nWrap = m_nWrap - m_ptScroll.x;

    // 모든 캐릭터들을 개수(nColumn)만큼 더해서 실제 높이를 구한다.
	for (int nChar = 0; nChar<=nColumn; nChar++)
    {
		if ((pt.x += alpDx[nChar]) > nWrap)
        {
			pt.x = alpDx[nChar] - m_ptScroll.x;
			pt.y += m_sizeCaret.cy;
		}
	}

	pt.x -= alpDx[nColumn];
	return pt;
}

int		CEditor::YPosFromChar(int nLine)
{
	int nHeight = -m_ptScroll.y;
	for (int n = 0; n < nLine; n++) {
		nHeight += m_pLine[n].m_nHeight;
	}
	return nHeight;
}

POINT   CEditor::PosFromChar(CIndex idx)
{
	POINT pos;
	pos = XPosFromChar(idx.m_nLine, idx.m_nColumn);
	pos.y += YPosFromChar(idx.m_nLine);
	return pos;
}


void	CEditor::UpdateCaret()
{
	BOOL bRefresh = FALSE;
//    rect.bottom /= m_sizeCaret.cy;
//    rect.bottom *= m_sizeCaret.cy;
	if (m_ptCaret.x < 0) {
		m_ptScroll.x += m_ptCaret.x;
		m_ptCaret.x = 0;
		bRefresh = TRUE;
	}
	else if (m_ptCaret.x + m_sizeCaret.cx> m_sizeWindow.cx) {
		m_ptScroll.x += m_ptCaret.x + m_sizeCaret.cx - m_sizeWindow.cx;
		m_ptCaret.x = m_sizeWindow.cx - m_sizeCaret.cx;
		bRefresh = TRUE;
	}
	if (m_ptScroll.y > m_nHeight - m_sizeWindow.cy && m_nHeight - m_sizeWindow.cy >= 0) {
		m_ptCaret.y -= m_nHeight - m_sizeWindow.cy - m_ptScroll.y;
		m_ptScroll.y = m_nHeight - m_sizeWindow.cy;
		bRefresh = TRUE;
	}
	if (m_ptCaret.y < 0) {
		m_ptScroll.y += m_ptCaret.y;
		m_ptCaret.y = 0;
		bRefresh = TRUE;
	}
	else if (m_ptCaret.y + m_sizeCaret.cy> m_sizeWindow.cy) {
		m_ptScroll.y += m_ptCaret.y + m_sizeCaret.cy - m_sizeWindow.cy;
		m_ptCaret.y = m_sizeWindow.cy - m_sizeCaret.cy;
		bRefresh = TRUE;
	}
	DisplayCaret();
	if (bRefresh)
		InvalidateRect();
}

void CEditor::GetTextExtent(CChar *pChar, int nChar, LPINT pDxWidth)
{
	HDC hdc = GetDC(m_hWnd);
	HFONT hFont = (HFONT) SelectObject(hdc, m_hFont);

	char    *pString = (char *)_alloca(nChar * 2);
	LPWSTR	lpGlyphs = (LPWSTR) _alloca(nChar * sizeof(WCHAR));
	int len;
	if (m_nStyle & PASSWORD) {
		len = nChar;
		memset(pString, '*', nChar);
	}
	else	
		len = ToString(pChar, nChar, pString);
	
	GetTextExtent(hdc, pString, len, pDxWidth, lpGlyphs);
	SelectObject(hdc, hFont);
	ReleaseDC(m_hWnd, hdc);
}

void	CEditor::OnSetFocus()
{
	TRACE("CEditor::OnSetFocus %p\n", this);
	if (!(m_nStyle & PASSWORD)) {
		ImmAssociateContextEx(m_hWnd, 0, IACE_DEFAULT);
	}
	RECT rect = { m_ptCaret.x, m_ptCaret.y, m_ptCaret.x + m_sizeCaret.cx, m_ptCaret.y + m_sizeCaret.cy};
	OffsetRect(&rect, m_ptWindow.x, m_ptWindow.y);
#ifdef GAME
//	IntersectRect(&rect, &rect, &m_rcClip);

	m_pDC->CreateCaret(m_nColor, &rect);
	#ifndef	OPENGL
	if (XSystem::m_dwOSVersion >= 0x500) {
#if 0
		CContext::m_pd3dDevice->SetDialogBoxMode(TRUE);
#else
		g_pMyD3DApp->SetDialogBoxMode( TRUE);
#endif
	}
	#endif
#else
	IntersectRect(&rect, &rect, &m_rcClip);
	CreateCaret(m_hWnd, NULL, rect.right - rect.left, rect.bottom - rect.top);
	SetCaretPos(rect.left, rect.top);
	ShowCaret( m_hWnd );
#endif
}

void	CEditor::OnKillFocus()
{
	TRACE("CEditor::OnKillFocus %p\n", this);
#ifdef GAME
#   ifndef	OPENGL
	if (XSystem::m_dwOSVersion >= 0x500) {
#       if 0
		CContext::m_pd3dDevice->SetDialogBoxMode(FALSE);
#       else
		g_pMyD3DApp->SetDialogBoxMode( FALSE);
#       endif
	}
#   endif
	m_pDC->DestoryCaret();
#else
	HideCaret( m_hWnd );
	DestroyCaret();
#endif
	if (!(m_nStyle & PASSWORD)) {
		ImmAssociateContext(m_hWnd, 0);
	}
}

void	CEditor::OnLButtonDown(POINT pt, WPARAM wParam)
{

	m_ptCaret.x = pt.x - m_ptWindow.x;
	m_ptCaret.y = pt.y - m_ptWindow.y;

	m_idxAnchor = m_idxCaret = CharFromPos(&m_ptCaret);
	UpdateCaret();

	SetFocus();

}

CEditor::CIndex	CEditor::CharFromPos(POINT *ppt)
{
	CIndex  idx;
	int y = ppt->y;
	m_nLine--;
	idx.m_nLine = LineFromPos(&y);
	m_nLine++;
	ppt->y -= y;
	idx.m_nColumn = ColumnFromPos(idx.m_nLine, ppt);
	ppt->y += y;
	return idx;
}

int CEditor::ColumnFromPos(int nLine, POINT *ppt)
{
	int nChar;

	CLine *pLine = &m_pLine[nLine];
	LPINT alpDx = (LPINT)_alloca(pLine->m_nChar * sizeof(INT));
	GetTextExtent(pLine->m_pChar, pLine->m_nChar, alpDx);
	int x = -m_ptScroll.x;
	int y = 0;
	int nWrap = m_nWrap-m_ptScroll.x;
	if (ppt->y >= pLine->m_nHeight)
		ppt->y = pLine->m_nHeight-1;
	for (nChar = 0; nChar < m_pLine[nLine].m_nChar; ) {
		if ((x += alpDx[nChar]) > ppt->x && x - (alpDx[nChar]>>1) > ppt->x 
			&& y+m_sizeCaret.cy > ppt->y) {
			x -= alpDx[nChar];
			break;
		}
		if (x > nWrap) {
			if ((y += m_sizeCaret.cy) > ppt->y) {
				y -= m_sizeCaret.cy;
				x -= alpDx[nChar];
				break;
			}
			x = -m_ptScroll.x;
		}
		else
			nChar++;
	}
	ppt->x = x;
	ppt->y = y;
	return nChar;
}

void CEditor::OnKeyDown(UINT nChar)
{
	CIndex idx;

	switch( nChar )
	{
	case VK_HOME:   // beginning of line
		m_ptCaret.x = -m_ptScroll.x;
		m_idxAnchor = m_idxCaret = CharFromPos(&m_ptCaret);
		UpdateCaret();
		break;

	case VK_END:    // end of line
		m_ptCaret.x = 0x7fffffff;
		m_idxAnchor = m_idxCaret = CharFromPos(&m_ptCaret);
		UpdateCaret();
		break;

	case VK_UP:
		if (m_nStyle & MULTILINE) {
			m_ptCaret.y--;
			m_idxAnchor = m_idxCaret = CharFromPos(&m_ptCaret);
			UpdateCaret();
		}
		else if (m_pParent)
			m_pParent->OnKeyDown(nChar);
		break;

	case VK_DOWN:
		if (m_nStyle & MULTILINE) {
			m_ptCaret.y += m_sizeCaret.cy;
			m_idxAnchor = m_idxCaret = CharFromPos(&m_ptCaret);
			UpdateCaret();
		}
		else if (m_pParent)
			m_pParent->OnKeyDown(nChar);
		break;

	case VK_PRIOR:
		if (m_nStyle & MULTILINE) {
			m_ptCaret.y -= m_sizeWindow.cy - m_sizeCaret.cy;
			m_idxAnchor = m_idxCaret = CharFromPos(&m_ptCaret);
			UpdateCaret();
		}
		else if (m_pParent)
			m_pParent->OnKeyDown(nChar);
		break;

	case VK_NEXT:
		if (m_nStyle & MULTILINE) {
			m_ptCaret.y += m_sizeWindow.cy - m_sizeCaret.cy;
			m_idxAnchor = m_idxCaret = CharFromPos(&m_ptCaret);
			UpdateCaret();
		}
		else if (m_pParent)
			m_pParent->OnKeyDown(nChar);
		break;

	case VK_LEFT:
		if (m_idxCaret.m_nColumn) {
			m_idxCaret.m_nColumn--;
			SetSel(m_idxCaret, m_idxCaret);
		}
		else if (m_idxCaret.m_nLine) {
			idx.m_nLine = m_idxCaret.m_nLine-1;
			idx.m_nColumn = m_pLine[idx.m_nLine].m_nChar;
			SetSel(idx, idx);
		}
		break;

	case VK_RIGHT:
		if (m_idxCaret.m_nColumn < m_pLine[m_idxCaret.m_nLine].m_nChar) {
			m_idxCaret.m_nColumn++;
			SetSel(m_idxCaret, m_idxCaret);
		}
		else if (m_idxCaret.m_nLine < m_nLine - 1) {
			idx.m_nLine = m_idxCaret.m_nLine+1;
			idx.m_nColumn  = 0;
			SetSel(idx, idx);
		}
		break;

	case VK_BACK:   // backspace
		if (m_nStyle & READONLY)
			break;
		if (m_idxCaret.m_nColumn) {
			idx.m_nColumn = m_idxCaret.m_nColumn - 1;
			idx.m_nLine = m_idxCaret.m_nLine;
			SetSel(idx, m_idxCaret);
			ReplaceSel(NULL, 0);
		}
		else if (m_idxCaret.m_nLine) {
			idx.m_nLine = m_idxCaret.m_nLine - 1;
			idx.m_nColumn = m_pLine[idx.m_nLine].m_nChar;
			SetSel(idx, m_idxCaret);
			ReplaceSel(NULL, 0);
		}
		break;

	case VK_DELETE:
        if (m_nStyle & READONLY)
			break;
		if (m_idxCaret.m_nColumn < m_pLine[m_idxCaret.m_nLine].m_nChar) {
			idx.m_nColumn = m_idxCaret.m_nColumn + 1;
			idx.m_nLine = m_idxCaret.m_nLine;
			SetSel(m_idxCaret, idx);
			ReplaceSel(NULL, 0);
		}
		else if (m_idxCaret.m_nLine < m_nLine - 1) {
			idx.m_nLine = m_idxCaret.m_nLine+1;
			idx.m_nColumn = 0;
			SetSel(m_idxCaret, idx);
			ReplaceSel(NULL, 0);
		}
		break;


	case VK_RETURN: // linefeed

        if ((m_nStyle & (MULTILINE | READONLY)) == MULTILINE) {
			CChar code;
			code.m_nCode = '\n';
			ReplaceSel(&code, 1);
		}
		else if (m_pParent)
			m_pParent->OnKeyDown(nChar);
		break;
	case VK_CONTROL:
	case VK_TAB:
	case VK_ESCAPE:
		if (m_pParent)
			m_pParent->OnKeyDown(nChar);
		break;
	}

}

void CEditor::OnChar(UINT nChar)
{
    if (m_nStyle & READONLY)
		return;

	if( (m_nStyle & NUMBER) && !(nChar >= '0' && nChar <= '9'))
		return;

//	ASSERT(!::IsDBCSLeadByteEx(m_nCodePage, nChar));

	if (nChar >= 0x20) {
		CChar	code;
		code.m_nCode = nChar;
		ReplaceSel(&code, 1);
	}
}

void	CEditor::OnImeStartComposition()
{
}

void	CEditor::OnImeComposition(LPARAM lParam)
{
    if ( (m_nStyle & READONLY) || (m_nStyle & NUMBER))
		return;

	m_nComSize = 0;
	if (lParam & GCS_RESULTSTR) {
		HIMC hIMC;
		if (hIMC = ImmGetContext(m_hWnd)) {
			int nSize;
			if ((nSize = ImmGetCompositionString(hIMC, GCS_RESULTSTR, NULL, 0)) > 0) {
				LPSTR lpResultStr = (LPSTR) _alloca(nSize + 1);
				ImmGetCompositionString( hIMC, GCS_RESULTSTR, lpResultStr, nSize);
				{
					CChar *pChar = (CChar *) _alloca(nSize * sizeof(CChar));
					CChar *ptr;
					int	i;
					for (i = 0, ptr = pChar; i < nSize; ++i) {
						if (::IsDBCSLeadByteEx(m_nCodePage, lpResultStr[i])) {
							if (++i== nSize)
								break;
							(ptr++)->m_nCode = (lpResultStr[i-1] << 8) | (unsigned char) lpResultStr[i];
						}
						else {
							(ptr++)->m_nCode = (unsigned char)lpResultStr[i];
						}
					}
					ReplaceSel(pChar, (int)(ptr - pChar));
				}
			}
        	ImmReleaseContext( m_hWnd, hIMC);
		}
	}
	else if (lParam & GCS_COMPSTR) {
		HIMC hIMC;
		if ((hIMC = ImmGetContext(m_hWnd))) {
			int nSize;
			if ((nSize = ImmGetCompositionString( hIMC, GCS_COMPSTR, NULL, 0)) >= 0) {
				if (m_nComReserve < nSize + 1) {
					m_nComReserve = (nSize + 1 + 32) & ~31;
					m_szComStr = (char *) realloc(m_szComStr, m_nComReserve);
					m_byComAttr = (BYTE *) realloc(m_byComAttr, m_nComReserve);
				}
				m_nComSize = nSize;
				ImmGetCompositionString( hIMC, GCS_COMPSTR, m_szComStr, nSize);
				m_szComStr[nSize] = 0;

				if ((lParam & GCS_COMPATTR) && ImmGetCompositionString( hIMC, GCS_COMPATTR, NULL, 0) == nSize)
					ImmGetCompositionString( hIMC, GCS_COMPATTR, m_byComAttr, nSize);
				else
					memset(m_byComAttr, ATTR_INPUT, nSize);
				m_byComAttr[nSize] = 0;

				if (lParam & GCS_CURSORPOS)
					m_nComCursorPos = ImmGetCompositionStringW(hIMC, GCS_CURSORPOS, NULL, 0);
				else
					m_nComCursorPos = m_nComSize;
			}
        	ImmReleaseContext( m_hWnd, hIMC);
		}
		UpdateComposition();
	}
}


void	CEditor::OnImeEndComposition()
{
	m_nComSize = 0;
	UpdateComposition();
}

int    CEditor::Save(char *pBuffer)
{
	int len = 0;

	char *pOldBuffer = pBuffer;
	if( m_pLine) {
		for (int line=0; ; ) {
			CLine *pLine = &m_pLine[line];
			CChar *pChar = pLine->m_pChar;
			for (int column=pLine->m_nChar; column-- > 0; ) {
				wchar_t nCode = (pChar++)->m_nCode;
				if (nCode & 0xff00) {
					*pBuffer++ = (char)(nCode >> 8);
					*pBuffer++ = (char)nCode;
					len += 2;
				}
				else {
					*pBuffer++ = (char)nCode;
					len++;
				}
			}
			if (++line == m_nLine)
				break;
			*pBuffer++ = '\n';
			len++;
		}
	}

	*pBuffer = 0;

	if (Control::m_bHongKong)
		Big2GB(pOldBuffer, pOldBuffer, -1);
	return len;
}

void	CEditor::OnImeNotify(WPARAM wParam)
{
	if (wParam == IMN_OPENCANDIDATE)
	{
		CANDIDATEFORM form;

		HIMC hIMC;
		if ((hIMC = ImmGetContext(m_hWnd))) {
			form.dwIndex = 0;
			form.dwStyle = CFS_CANDIDATEPOS;
			form.ptCurrentPos.x = m_ptCaret.x + m_ptWindow.x;
			form.ptCurrentPos.y = m_ptCaret.y + m_sizeCaret.cy + m_ptWindow.y;
			ImmSetCandidateWindow(hIMC, &form);
			ImmReleaseContext(m_hWnd, hIMC);
		}

//		if( g_pMyD3DApp)
//			g_pMyD3DApp->SetDialogBoxMode( TRUE);

	} else if( wParam == IMN_CLOSECANDIDATE) {

//		if( g_pMyD3DApp)
//			g_pMyD3DApp->SetDialogBoxMode( FALSE);
	}
}

void	CEditor::HScroll(int dx)
{
	dx = max(min(dx + m_ptScroll.x, m_nWidth - m_sizeWindow.cx + m_sizeCaret.cx), 0) - m_ptScroll.x;
	if (dx == 0)
		return;
	m_ptScroll.x += dx;
	m_ptCaret.x -= dx;
	DisplayCaret();
	InvalidateRect();
}


void	CEditor::VScroll(int dy)
{
    // y 축 이동량을 구한다.
    // min(dy + m_ptScroll.y, m_nHeight - m_sizeWindow.cy) 이 식은 최대이동량이 전체 값을 못 넘도록 하기 위함이고
    // max(a, 0)은 a값이 0 이하로 가지 못하도록 하기 위함이다.
    // 0 이하로 못가게 하려는 이유는 현재 위치에서 빼주어 이동량을 구하기 때문에 음수로 가버리면 늘어나기 때문이다.
    dy = max(min(dy + m_ptScroll.y, m_nHeight - m_sizeWindow.cy), 0) - m_ptScroll.y;

    if (dy == 0)
        return;

    m_ptScroll.y += dy;
    m_ptCaret.y -= dy;

	DisplayCaret();
	InvalidateRect();
}

void	CEditor::OnHScroll(WPARAM wParam)
{
	switch (LOWORD(wParam)) {
	case SB_LINELEFT:
		HScroll(-m_sizeCaret.cy);
		break;
	case SB_LINERIGHT:
		HScroll(m_sizeCaret.cy);
		break;
	case SB_PAGELEFT:
		HScroll(m_sizeCaret.cy - m_sizeWindow.cx);
		break;
	case SB_PAGERIGHT:
		HScroll(m_sizeWindow.cx - m_sizeCaret.cy);
		break;
	}
}

void	CEditor::OnVScroll(WPARAM wParam)
{
	switch (LOWORD(wParam)) {
	case SB_LINEUP:
		VScroll(-m_sizeCaret.cy);
		break;
	case SB_LINEDOWN:
		VScroll(m_sizeCaret.cy);
		break;
	case SB_PAGEUP:
		VScroll(m_sizeCaret.cy - m_sizeWindow.cy);
		break;
	case SB_PAGERIGHT:
		VScroll(m_sizeWindow.cy - m_sizeCaret.cy);
		break;
	}	
}

void	CEditor::OnMouseWheel(WPARAM wParam)
{
	if (m_nStyle & MULTILINE) {
		short dy = HIWORD(wParam);
		if (dy >= 0) {
			dy = (dy + WHEEL_DELTA - 1)/WHEEL_DELTA;
			VScroll(-(m_sizeCaret.cy * dy));
		}
		else {
			dy = -dy;
			dy = (dy + WHEEL_DELTA - 1)/WHEEL_DELTA;
			VScroll(m_sizeCaret.cy * dy);
		}
	}
	else if (m_pParent)
		m_pParent->OnMouseWheel(wParam);
}

void	CEditor::OnMove(POINT ptWindow)
{
	CControl::OnMove(ptWindow);
	InvalidateRect();
	DisplayCaret();
}
