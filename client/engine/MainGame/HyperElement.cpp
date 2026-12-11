
#include <stdafx.h>

#include "HyperElement.h"

#include "KGameSys.h"
#include "KGameSysex.h"
#include "Control.h"
#include "XParser.h"


namespace HyperElement
{    
    // #0014    
    CEditLine::EditLineMgr CEditLine::g_editmgr = {0};

	struct AttributeTable {
		char	*pString;
		ATTRIBUTE nAttribute;

		int operator - (const char *str) const { return stricmp(pString, str); }
	};
	struct ElementTable {
		char	*pString;
		CElement	*(*pfnCreateObject)(CHyperView *pView);

		int operator - (const char *str) const { return stricmp(pString, str); }
	};

	static AttributeTable	g_vAttribute[] = {
		{"bitmap", A_BITMAP},
		{"bold", A_BOLD},
		{"color", A_COLOR},
		{"colorkey", A_COLORKEY},
		{"country_type", A_COUNTRY_TYPE},
		{"disabled", A_DISABLED},
        {"endpos", A_ENDPOS},   // end pos #0014   
		{"filename", A_FILENAME},
		{"font", A_FONT},
		{"height", A_HEIGHT}, // 20030714
		{"limit", A_LIMIT},
		{"multiline", A_MULTILINE},
		{"noframe", A_NOFRAME},
		{"noscroll", A_NOSCROLL},
		{"number", A_NUMBER},	
		{"param", A_PARAMETER},
		{"parameter", A_PARAMETER},
		{"password", A_PASSWORD},
		{"readonly", A_READONLY},
		{"shadow", A_SHADOW},
		{"text", A_TEXT},
		{"tip", A_TIP},
		{"width", A_WIDTH},
		{"wrap", A_WRAP},   
	};

	static ElementTable g_vElement[] = {
		{"background", CBackground::CreateObject},
		{"bitmap", CBitmap::CreateObject},
		{"button", CButton::CreateObject},
		{"checkbutton", CCheckButton::CreateObject},
		{"combo", CComboBox::CreateObject},	
		{"decoline", CDecoLine::CreateObject},
		{"dotline", CDotLine::CreateObject},
		{"edit", CEdit::CreateObject},
        {"editline", CEditLine::CreateObject},
		{"filechk", CFileChk::CreateObject},		
		{"frame", CFrame::CreateObject},
		{"label", CLabel::CreateObject},	
		{"line", CLine::CreateObject},
		{"link", CLink::CreateObject},
		{"list", CList::CreateObject},
		{"null", CElement::CreateObject},
		{"offset", COffset::CreateObject},
		{"page", CPage::CreateObject},
		{"pos",  CPosition::CreateObject},
		{"position", CPosition::CreateObject},
		{"progress", CProgressBar::CreateObject},
		{"separator", CSeparator::CreateObject},
		{"word", CWord::CreateObject},
	};

	CElement *CreateElement(const char *pString, CHyperView *pView)
	{
		ElementTable *pTable = equal(&g_vElement[0], &g_vElement[sizeof(g_vElement)/sizeof(ElementTable)], pString);
		if (pTable != &g_vElement[sizeof(g_vElement)/sizeof(ElementTable)]) {
			CElement *pElement = (pTable->pfnCreateObject)(pView);
			pElement->Reset();
			return pElement;
		}
		return NULL;
	}

	ATTRIBUTE FindAttribute(const char *pString)
	{
		AttributeTable *pTable = equal(&g_vAttribute[0], 
			&g_vAttribute[sizeof(g_vAttribute)/sizeof(AttributeTable)], pString);
		if (pTable != &g_vAttribute[sizeof(g_vAttribute)/sizeof(AttributeTable)]) 
			return pTable->nAttribute;
		return A_NULL;
	}

	COLORREF ToColor(lisp::var value)
	{
		int r = value.pop();
		int g = value.pop();
		int b = value.pop();
		return RGB(r, g, b);
	}
}

using namespace HyperElement;

DWORD	CElement::SetAttribute(DWORD dwParam, lisp::var var)
{
	if (var.errorp())
		return FALSE;
	std::pair<CElement *, ATTRIBUTE> *pPair = (std::pair<CElement *, ATTRIBUTE> *) dwParam;
	pPair->first->Set(pPair->second, var);
	return TRUE;
}


BOOL	CElement::Load(XParser *pParser)
{
	XParser::TOKEN token;
	for ( ; ; )
	{
		switch (token = pParser->GetToken())
		{
		case XParser::T_END:
			return (pParser->GetDepth() == 0);
		case XParser::T_CLOSE:
			return TRUE;
		case XParser::T_OPEN:
			{
				if (pParser->GetToken() != XParser::T_STRING)
				{
					TRACE("Invalid format (%d): variable is required :CElement::Load\n", pParser->GetLine()); 
					return FALSE;
				}

				CElement *pElement;
                // 해당 단락의 처음 단어를 읽어 온다.
				LPCSTR name = pParser->GetString();


                // 현재 요소가 컨테이너 요소이고 요소(element) 상징 문자열 이라면
                // 재귀적으로 다시 다음 토큰을 분석하도록 한다.
				if (IsContainer() && (pElement = CreateElement(name, m_pView))) 
                {
					AddChild(pElement);
                    if (!pElement->Load(pParser))
						return FALSE;
				}
                // 컨테이너가 아니거나 요소를 생성하지 못할 때
                // 속성 요소로서 속성 요소를 찾아서 해당 속성 요소를 처리 하도록 한다.
				else 
                {
					ATTRIBUTE nAttribute;
                    // 해당 이름의 요소 상수를 찾아 
                    // 리스프를 생성하여 set을 호출 하도록 한다.
					if ((nAttribute = FindAttribute(name)) != A_NULL) { 
						std::pair<CElement *, ATTRIBUTE> pair(this, nAttribute);
						if (!pParser->ParseList(SetAttribute, (DWORD) &pair))
							return FALSE;
					}
					else
					{
						TRACE("Unknown Element '%s' at CElement::Load\n", name);
						return FALSE;
					}
				}
			}
			break;
		case XParser::T_STRING:
			{
				lisp::_string object(pParser->GetString());
				Set(A_NULL, &object);
			}
			break;
		case XParser::T_INTEGER:
			{
				lisp::_integer object(pParser->GetInteger());
				Set(A_NULL, &object);
			}
			break;
		case XParser::T_FLOAT:
			{
				lisp::_float object(pParser->GetFloat());
				Set(A_NULL, &object);
			}
			break;
		default:
			TRACE("Invalid format (%d): abnormal token : CElement::Load\n", pParser->GetLine());
			return FALSE;
		}
	}
}

CContainer::CContainer(CHyperView *pView) : CElement(pView)
{
	m_hFont = 0;
}

void	CContainer::Reset()
{
	for (ElementVector::iterator it = m_vChild.begin(); it != m_vChild.end(); it++) {
		CElement *pElement = *it;
		pElement->Reset();
		delete pElement;
	}
	DeleteObject(m_hFont);

	CElement::Reset();

	m_vChild.clear();
	m_nFontHeight = 0;
	m_nFontWeight = 0;
	m_hFont = 0;
}

BOOL	CContainer::OnLButtonDown(POINT pt)
{
	for (ElementVector::iterator it = m_vChild.begin(); it != m_vChild.end(); it++) {
		CElement *pElement = *it;
		if (pElement->OnLButtonDown(pt))
			return TRUE;
	}
	return FALSE;
}


BOOL	CContainer::OnMouseMove(POINT pt)
{
	for (ElementVector::iterator it = m_vChild.begin(); it != m_vChild.end(); it++) {
		CElement *pElement = *it;
		if (pElement->OnMouseMove(pt))
			return TRUE;
	}
	return FALSE;
}

CElement *CContainer::FindElement(LPCSTR szName)
{
	for (ElementVector::iterator it = m_vChild.begin(); it != m_vChild.end(); it++) {
		CElement *pElement = *it;
		if ((pElement = pElement->FindElement(szName)))
			return pElement;
	}
	return NULL;
}

CElement *CContainer::FindBackground()
{
	for (ElementVector::iterator it = m_vChild.begin(); it != m_vChild.end(); it++) {
		CElement *pElement = *it;
		if ((pElement = pElement->FindBackground()))
			return pElement;
	}
	return NULL;
}

void	CContainer::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute)
	{
		case A_FONT:
			m_nFontHeight = (int) value.pop();
			break;
		case A_BOLD:
			m_nFontWeight = (value.null() || (int) value.car() != 0) ? FW_BOLD :  FW_NORMAL; 
			break;
		default:
			CElement::Set(nAttribute, value);
			break;
	}
}

void	CFrame::Reset()
{
	CContainer::Reset();
	m_vnLineHeight.clear();
	m_nWrap = 0;
	m_nOffset = 0;
}

int	CFrame::Layout()
{    
	int	nFontHeight = m_pView->m_nFontHeight;
	HFONT	hFont = m_pView->m_hFont;    
	if (m_nFontHeight || m_nFontWeight) {
		m_hFont = Control::CreateFont(Control::CodePageToLanguage(m_pView->m_nCodePage), m_nFontHeight, 
			(m_nFontWeight) ? m_nFontWeight : FW_NORMAL);
		m_pView->m_nFontHeight = m_nFontHeight;
		m_pView->m_hFont = m_hFont;
	}

	int nWrap = m_pView->m_nWrap;
	if (m_nWrap)
		m_pView->m_nWrap = m_nWrap;
	else
		m_nWrap = nWrap;

    //용량이 불충분하면 증가시킨다.
	m_vnLineHeight.reserve(m_vChild.size());

	for (ElementVector::iterator it = m_vChild.begin(); it != m_vChild.end(); it++) {
		CElement *pElement = *it;

        // 윈도우 문제는 바로 제귀호출에 의한 문제
		int nLineHeight = pElement->Layout();

		m_vnLineHeight.push_back(nLineHeight);
	}

	m_pView->m_nWrap = nWrap;
	m_pView->m_hFont = hFont;
	m_pView->m_nFontHeight = nFontHeight;

	return 0;    
}

POINT CFrame::UpdatePosition(HDC hdc, POINT pt, int nCellHeight)
{
	pt.x = m_nOffset;
	pt.y += nCellHeight;

	HFONT hFont;
	int nFontHeight;
	if (m_hFont) {
		hFont = (HFONT) SelectObject(hdc, m_hFont);
		nFontHeight = m_pView->m_nFontHeight;
		hFont = m_pView->m_hFont;
		m_pView->m_nFontHeight = m_nFontHeight;
	}

	int nWrap = m_pView->m_nWrap;
	m_pView->m_nWrap = m_nWrap;

	IntVector::iterator itHeight = m_vnLineHeight.begin();
	for (ElementVector::iterator it = m_vChild.begin(); it != m_vChild.end(); it++) {
		CElement *pElement = *it;
		pt = pElement->UpdatePosition(hdc, pt, *itHeight);
		pt.x = m_nOffset;
		pt.y += *itHeight++;
	}

	m_pView->m_nWrap = nWrap;
	if (m_hFont) {
		SelectObject(hdc, hFont);
		m_pView->m_hFont = hFont;
		m_pView->m_nFontHeight = nFontHeight;
	}
	return pt;
}

POINT	CFrame::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
	pt.x = m_nOffset;
	pt.y += nCellHeight;

	HFONT hFont;
	int nFontHeight;
	if (m_hFont) {
		hFont = (HFONT) SelectObject(hdc, m_hFont);
		nFontHeight = m_pView->m_nFontHeight;
		hFont = m_pView->m_hFont;
		m_pView->m_nFontHeight = m_nFontHeight;
	}
	int nWrap = m_pView->m_nWrap;
	m_pView->m_nWrap = m_nWrap;

	IntVector::iterator itHeight = m_vnLineHeight.begin();
#if 0
	for (ElementVector::iterator it = m_vChild.begin(); it != m_vChild.end(); it++) {
		CElement *pElement = *it;
		pt = pElement->OnPaint(hdc, pt, *itHeight);
		pt.x = m_nOffset;
		pt.y += *itHeight++;
	}
#else
	for (ElementVector::iterator it = m_vChild.begin(); it != m_vChild.end(); it++) {
		CElement *pElement = *it;
		if( !pElement->IsLastOrder())
		{
			ASSERT( !m_vnLineHeight.empty());

			pt = pElement->OnPaint(hdc, pt, *itHeight);
			if( !pElement->IsPosition())
				pt.x = m_nOffset;
			pt.y += *itHeight++;
		}
		else
		{
			CLastOrderElement* ploe = ( CLastOrderElement*)pElement;
			ploe->m_ptForLastOrder = pt;
			ploe->m_nCellHeightForLastOrder = *itHeight;

			pt = pElement->UpdatePosition( hdc, pt, *itHeight);
			if( !pElement->IsPosition())
				pt.x = m_nOffset;
			pt.y += *itHeight++;
		}
	}
	for (ElementVector::iterator it = m_vChild.begin(); it != m_vChild.end(); it++) {
		CElement *pElement = *it;
		if( pElement->IsLastOrder())
		{
			CLastOrderElement* ploe = ( CLastOrderElement*)pElement;
			pt = pElement->OnPaint(hdc, ploe->m_ptForLastOrder, ploe->m_nCellHeightForLastOrder);
		}
	}
#endif

	m_pView->m_nWrap = nWrap;
	if (m_hFont) {
		SelectObject(hdc, hFont);
		m_pView->m_hFont = hFont;
		m_pView->m_nFontHeight = nFontHeight;
	}
	return pt;
}

void	CFrame::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute)
	{
		case A_WRAP:
			m_nWrap = (int) value.pop();
			if (m_nWrap == 0)
				m_nWrap = 0x7fffffff;

			m_nOffset = ( int) value.pop();

			break;

		default:
			CContainer::Set(nAttribute, value);
			break;
	}
}

int	CPage::Layout()
{
	int	nFontHeight = m_pView->m_nFontHeight;
	HFONT	hFont = m_pView->m_hFont;
	if (m_nFontHeight || m_nFontWeight) {
		m_hFont = Control::CreateFont(Control::CodePageToLanguage(m_pView->m_nCodePage), m_nFontHeight, 
			(m_nFontWeight) ? m_nFontWeight : FW_NORMAL);
		m_pView->m_nFontHeight = m_nFontHeight;
		m_pView->m_hFont = m_hFont;
	}

	int nCellHeight = 0;

	for (ElementVector::iterator it = m_vChild.begin(); it != m_vChild.end(); it++) {
		CElement *pElement = *it;

		int nLineHeight = pElement->Layout();

		if (nCellHeight< nLineHeight) 
			nCellHeight = nLineHeight;
	}

	m_pView->m_hFont = hFont;
	m_pView->m_nFontHeight = nFontHeight;
	return nCellHeight;
}

POINT CPage::UpdatePosition(HDC hdc, POINT pt, int nCellHeight)
{
	HFONT hFont;
	int nFontHeight;
	if (m_hFont) {
		hFont = (HFONT) SelectObject(hdc, m_hFont);
		nFontHeight = m_pView->m_nFontHeight;
		hFont = m_pView->m_hFont;
		m_pView->m_nFontHeight = m_nFontHeight;
	}

	for (ElementVector::iterator it = m_vChild.begin(); it != m_vChild.end(); it++) {
		CElement *pElement = *it;
		pt = pElement->UpdatePosition(hdc, pt, nCellHeight);
	}

	if (m_hFont) {
		SelectObject(hdc, hFont);
		m_pView->m_hFont = hFont;
		m_pView->m_nFontHeight = nFontHeight;
	}
	return pt;
}

POINT	CPage::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
	HFONT hFont;
	int nFontHeight;
	if (m_hFont) {
		hFont = (HFONT) SelectObject(hdc, m_hFont);
		nFontHeight = m_pView->m_nFontHeight;
		hFont = m_pView->m_hFont;
		m_pView->m_nFontHeight = m_nFontHeight;
	}
	for (ElementVector::iterator it = m_vChild.begin(); it != m_vChild.end(); it++) {
		CElement *pElement = *it;
		pt = pElement->OnPaint(hdc, pt, nCellHeight);
	}

	if (m_hFont) {
		SelectObject(hdc, hFont);
		m_pView->m_hFont = hFont;
		m_pView->m_nFontHeight = nFontHeight;
	}
	return pt;
}

void	CPosition::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute)
	{
		case A_TEXT:
			m_szName = (LPCSTR) value.pop();
			break;
		case A_NULL:
			if (m_ptPosition.x == 0x80000000)
				m_ptPosition.x = (int) value;
			else 
				m_ptPosition.y = (int) value;
			break;
		default:
			CElement::Set(nAttribute, value);
			break;
	}
}

POINT	CPosition::UpdatePosition(HDC hdc, POINT pt, int nCellHeight)
{
	if (m_ptPosition.x == 0x80000000)
		m_ptPosition.x = 0;
	if (m_ptPosition.y == 0x80000000)
		m_ptPosition.y = pt.y;

    // #0014
    // 업데이트 초기화!!! 
    CEditLine::g_editmgr.m_pointUpdataFocus.x = -1;

	return m_ptPosition;
}

POINT	CPosition::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
    // #0014
    // 드로윙 초기화!!!
    CEditLine::g_editmgr.m_pointPaintFocus.x = -1;  

	return m_ptPosition;
}


void	COffset::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute)
	{
		case A_NULL:
			if (m_sizeOffset.cx == 0x80000000)
				m_sizeOffset.cx = (int) value;
			else 
				m_sizeOffset.cy = (int) value;
			break;
		default:
			CElement::Set(nAttribute, value);
			break;
	}
}

int	COffset::Layout()
{
	if (m_sizeOffset.cx == 0x80000000)
		m_sizeOffset.cx = 0;

	if (m_sizeOffset.cy == 0x80000000)
		m_sizeOffset.cy = 0;
	return 0;
}

POINT	COffset::UpdatePosition(HDC hdc, POINT pt, int nCellHeight)
{
	pt.x += m_sizeOffset.cx;
	pt.y += m_sizeOffset.cy;
	return pt;
}

POINT	COffset::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
	pt.x += m_sizeOffset.cx;
	pt.y += m_sizeOffset.cy;
	return pt;
}

POINT CWord::UpdatePosition(HDC hdc, POINT pt, int nCellHeight)
{
	int	nCount = (int) m_strText.size();
	LPCSTR	lpString = m_strText.c_str();
	LPWSTR pGlyphs = (LPWSTR) _alloca(nCount *sizeof(WCHAR));
	LPINT pDxWidth = (LPINT) _alloca(nCount * sizeof(int));

	GCP_RESULTS result;
	memset(&result, 0, sizeof(GCP_RESULTS));
	result.lStructSize = sizeof(GCP_RESULTS);
	result.lpGlyphs = pGlyphs;
	result.nGlyphs = nCount;
	result.lpDx = pDxWidth;
	Control::GetCharacterPlacement(hdc, lpString, nCount, 0, &result, GetFontLanguageInfo(hdc));
	int nWindowWidth = m_pView->m_nWrap;
	int nCodePage = m_pView->m_nCodePage;
	for (; *lpString; ) {
		if ((pt.x += *pDxWidth) > nWindowWidth) {
			pt.x = *pDxWidth;
			pt.y += nCellHeight;
		}
		pDxWidth++;
		if (Control::IsDBCSLeadByteEx(nCodePage, *lpString)) 
			lpString += 2;
		else
			lpString++;
	}
	return pt;
}

POINT CWord::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
	if( !m_bShow)
		return UpdatePosition( hdc, pt, nCellHeight);

	//SetTextColor(hdc, m_nColor);

	int	nCount = (int) m_strText.size();
	LPCSTR	lpString = m_strText.c_str();
	LPWSTR pGlyphs = (LPWSTR) _alloca(nCount * sizeof(WCHAR));
	LPINT pDxWidth = (LPINT) _alloca(nCount * sizeof(int));

	GCP_RESULTS result;
	memset(&result, 0, sizeof(GCP_RESULTS));
	result.lStructSize = sizeof(GCP_RESULTS);
	result.lpGlyphs = pGlyphs;
	result.nGlyphs = nCount;
	result.lpDx = pDxWidth;
	Control::GetCharacterPlacement(hdc, lpString, nCount, 0, &result, GetFontLanguageInfo(hdc));
	int nWindowWidth = m_pView->m_nWrap;
	LPCTSTR	str = lpString; 
	POINT ptDelta;
	ptDelta.x = m_pView->m_ptWindow.x;
	ptDelta.y = m_pView->m_ptWindow.y + (nCellHeight - m_pView->m_nFontHeight) / 2 - m_pView->m_nScroll;
	POINT ptSave = pt;
	int nCodePage = m_pView->m_nCodePage;

	for (; *str; )
	{
        // 현재 x좌표에 글자의 넓이를 더했더니 윈도우 보다 크다면 아래로 이동
		if ((pt.x += *pDxWidth) > nWindowWidth) {
			if( m_bShadow)
			{
				SetTextColor(hdc, RGB(10, 10, 10));
				Control::ExtTextOut(hdc, ptSave.x + ptDelta.x +1 , ptSave.y + ptDelta.y +1, 
					ETO_CLIPPED, &m_pView->m_rcClip, lpString, (int)(str - lpString), NULL);
			}
			SetTextColor(hdc, m_nColor);
			Control::ExtTextOut(hdc, ptSave.x + ptDelta.x, ptSave.y + ptDelta.y, 
				ETO_CLIPPED, &m_pView->m_rcClip, lpString, (int)(str - lpString), NULL);

			pt.x = *pDxWidth;
			pt.y += nCellHeight;
			ptSave.x = 0; 
			ptSave.y = pt.y;
			lpString = str;
		}

		pDxWidth++;
		if (Control::IsDBCSLeadByteEx(nCodePage, *str)) 
			str += 2;
		else
			str++;
	}

	if( m_bShadow)
	{
		SetTextColor(hdc, RGB(10, 10, 10));
		Control::ExtTextOut(hdc, ptSave.x + ptDelta.x +1, ptSave.y + ptDelta.y +1, 
			ETO_CLIPPED, &m_pView->m_rcClip, lpString, (int) (str - lpString), NULL);
	}
	SetTextColor(hdc, m_nColor);
	Control::ExtTextOut(hdc, ptSave.x + ptDelta.x, ptSave.y + ptDelta.y, 
		ETO_CLIPPED, &m_pView->m_rcClip, lpString, (int) (str - lpString), NULL);
	return pt;
}

void	CWord::Reset()
{
	CElement::Reset();
	m_strText.clear();
	m_nColor = COLOR_TEXT;	
}

void CWord::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute) {
		case A_NULL:
			m_strText += (LPCSTR) value;
			break;
		case A_COLOR:
			m_nColor = ToColor(value);
			break;
		case A_SHADOW:
			m_bShadow = TRUE;
			break;
		default:
			Set(nAttribute, value);
			break;
	}
}

void CLabel::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch( nAttribute) {
		case A_NULL:
			m_strName = (LPCTSTR) value;
			break;

		case A_TEXT:
			m_strText = (LPCSTR) value.pop();
			break;

		case A_WIDTH:
			m_nWidth = value.pop();
			m_nWidth *= 6;
			m_nWidth += OFFSET * 2;
			break;
		case A_NOFRAME:
			m_bNoFrame = TRUE;
			break;
		default:
			CWord::Set( nAttribute, value);
			break;
	}
}

POINT CLabel::UpdatePosition(HDC hdc, POINT pt, int nCellHeight)
{
	pt.x += OFFSET;
	CWord::UpdatePosition( hdc, pt, nCellHeight);
	pt.x -= OFFSET;

	pt.x += m_nWidth;

	return pt;
}

POINT CLabel::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
	if( !m_bShow)
		return UpdatePosition( hdc, pt, nCellHeight);

	RECT rect = {pt.x, pt.y, pt.x + m_nWidth, pt.y + nCellHeight};
	CopyRect( &m_rc, &rect);

	OffsetRect(&rect, m_pView->m_ptWindow.x, m_pView->m_ptWindow.y); 
	InflateRect(&rect, 0, -1);

	HPEN hPen = (HPEN) SelectObject(hdc, KControlDecorator::m_hEdge1);
	if( !m_bNoFrame)	
		Control::DrawBox(hdc, &rect, &m_pView->m_rcClip);
	SelectObject(hdc, hPen);

	pt.x += OFFSET;
	CWord::OnPaint( hdc, pt, nCellHeight);
	pt.x -= OFFSET;

	pt.x += m_nWidth;

	return pt;
}

BOOL CLabel::PtInElement( POINT pt) 
{ 
	pt.x -= m_pView->m_ptWindow.x;
	pt.y -= m_pView->m_ptWindow.y;

	return PtInRect( &m_rc, pt);
}

BOOL CLabel::OnLButtonDown( POINT pt)
{
	pt.x -= m_pView->m_ptWindow.x;
	pt.y -= m_pView->m_ptWindow.y;

	if( !PtInRect( &m_rc, pt))
		return FALSE;

	m_pView->SetFocus();
	m_pView->OnLink( m_strName.c_str(), lisp::nil);

	return TRUE;
}

void CLabel::GetText(LPSTR strText, int nMaxLen)
{
	sprintf( strText, "%s", m_strText.c_str());
}


POINT CLine::UpdatePosition(HDC hdc, POINT pt, int nCellHeight)
{
	int	nCount = (int) m_strText.size();
	LPCSTR	lpString = m_strText.c_str();
	LPWSTR pGlyphs = (LPWSTR) _alloca(nCount *sizeof(WCHAR));
	LPINT pDxWidth = (LPINT) _alloca(nCount * sizeof(int));

	GCP_RESULTS result;
	memset(&result, 0, sizeof(GCP_RESULTS));
	result.lStructSize = sizeof(GCP_RESULTS);
	result.lpGlyphs = pGlyphs;
	result.nGlyphs = nCount;
	result.lpDx = pDxWidth;
	Control::GetCharacterPlacement(hdc, lpString, nCount, 0, &result, GetFontLanguageInfo(hdc));
	int nWindowWidth = m_pView->m_nWrap - BORDERX*2;
	int nCodePage = m_pView->m_nCodePage;

    // 업데이트 초기화!!! 
    CEditLine::g_editmgr.m_pointUpdataFocus.x = -1;

	for (; *lpString; ) {
		if ((pt.x += *pDxWidth) > nWindowWidth) {
			pt.x = *pDxWidth;
			pt.y += nCellHeight;
		}
		pDxWidth++;
		if (Control::IsDBCSLeadByteEx(nCodePage, *lpString)) 
			lpString += 2;
		else
			lpString++;
	}
	return pt;
}

POINT CLine::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
	SetTextColor(hdc, m_nColor);

	int	nCount = (int) m_strText.size();
	LPCSTR	lpString = m_strText.c_str();
	LPWSTR pGlyphs = (LPWSTR) _alloca(nCount * sizeof(WCHAR));
	LPINT pDxWidth = (LPINT) _alloca(nCount * sizeof(int));

	GCP_RESULTS result;
	memset(&result, 0, sizeof(GCP_RESULTS));
	result.lStructSize = sizeof(GCP_RESULTS);
	result.lpGlyphs = pGlyphs;
	result.nGlyphs = nCount;
	result.lpDx = pDxWidth;
	Control::GetCharacterPlacement(hdc, lpString, nCount, 0, &result, GetFontLanguageInfo(hdc));
	int nWindowWidth = m_pView->m_nWrap - BORDERX*2;

	LPCTSTR	str = lpString;
	POINT ptDelta;
	ptDelta.x = m_pView->m_ptWindow.x + BORDERX;
	ptDelta.y = m_pView->m_ptWindow.y + (nCellHeight - m_pView->m_nFontHeight) / 2 - m_pView->m_nScroll;
	POINT ptSave = pt;
	int nCodePage = m_pView->m_nCodePage;
	for (; *str; ) {
		if ((pt.x += *pDxWidth) > nWindowWidth) {
			Control::ExtTextOut(hdc, ptSave.x + ptDelta.x, ptSave.y + ptDelta.y, 
				ETO_CLIPPED, &m_pView->m_rcClip, lpString, (int)(str - lpString), NULL);
			pt.x = *pDxWidth;
			pt.y += nCellHeight;
			ptSave.x = 0; 
			ptSave.y = pt.y;
			lpString = str;
		}
		pDxWidth++;
		if (Control::IsDBCSLeadByteEx(nCodePage, *str)) 
			str += 2;
		else
			str++;
	}

    // 드로윙 초기화!!!
    CEditLine::g_editmgr.m_pointPaintFocus.x = -1;    

	Control::ExtTextOut(hdc, ptSave.x + ptDelta.x, ptSave.y + ptDelta.y, 
		ETO_CLIPPED, &m_pView->m_rcClip, lpString, (int) (str - lpString), NULL);
	return pt;
}


CEdit::CEdit(CHyperView *pView) : CElement(pView)
{
	m_hPen = 0;
	m_bNoFrame = FALSE;

}

void	CEdit::Reset()
{
	DeleteObject(m_hPen);
	m_editor.CEditor::Destroy();

	CElement::Reset();

	m_strText.clear();
	m_strName.clear();
	m_nWidth = 8;
	m_nHeight = 1;
	m_nLimit = 0x7fffffff;
	m_nStyle = 0;
	m_hPen = 0;
	m_nColor = COLOR_TEXT;
}

int	CEdit::Layout()
{
	RECT rect = {0, 0, m_nWidth * m_pView->m_nFontHeight + 1, m_pView->m_nFontHeight * m_nHeight};

	m_editor.PresetColor(m_nColor);
	m_editor.PresetLimitText(m_nLimit);
	m_editor.PresetFont(m_pView->m_hFont, m_pView->m_nFontHeight);
	m_editor.PresetCodePage(m_pView->m_nCodePage);
	m_editor.PresetParent(m_pView);

    m_editor.Create(m_pView, &rect, m_nStyle);

	m_editor.Load(m_strText.c_str());


	m_hPen = CreatePen(PS_SOLID, 0, m_nColor);

	if (!(m_nStyle & CEditor::READONLY))
		m_pView->AddTabStop(this);

    // 레이아웃의 높이 크기는 4픽셀 크게한다.
	return m_pView->m_nFontHeight*m_nHeight + 4;
}

POINT CEdit::UpdatePosition(HDC hdc, POINT pt, int nCellHeight)
{
	SIZE sizeEditor;
    // 가로인데 폰트높이를 곱하고 거기에 4정도를 오프셋으로 준듯
	sizeEditor.cx = m_nWidth * m_pView->m_nFontHeight + 1 + 4;
    // 세로 역시 4 오프셋
	sizeEditor.cy = m_pView->m_nFontHeight * m_nHeight + 4;

    // 에디터의 넓이가 윈도우 전체 넓이 보다 크다면 아래로 이동시킨다.
	if (pt.x + sizeEditor.cx > m_pView->m_nWrap) {
		pt.x = 0;
		pt.y += nCellHeight;
	}

    // 
	int nDelta = (nCellHeight - sizeEditor.cy)/2  - m_pView->m_nScroll;
	POINT ptEditor = {pt.x + 2 + m_pView->m_ptWindow.x, pt.y + 2 + nDelta + m_pView->m_ptWindow.y};
	m_editor.CEditor::OnMove(ptEditor);
	pt.x += sizeEditor.cx;

	return pt;
}

POINT CEdit::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
	SIZE sizeEditor;
	sizeEditor.cx = m_nWidth * m_pView->m_nFontHeight + 1 + 4;
	sizeEditor.cy = m_pView->m_nFontHeight * m_nHeight + 4;

	if (pt.x + sizeEditor.cx > m_pView->m_nWrap) {
		pt.x = 0;
		pt.y += nCellHeight;
	}
	int nDelta = (nCellHeight - sizeEditor.cy)/2  - m_pView->m_nScroll;
	RECT rect = {pt.x, pt.y, pt.x + sizeEditor.cx, pt.y + sizeEditor.cy};
	OffsetRect(&rect, m_pView->m_ptWindow.x, m_pView->m_ptWindow.y + nDelta); 
    // 계산한후 -1, -1 줄인다.
	InflateRect(&rect, -1, -1);

#ifdef GAME
	HPEN hPen = (HPEN) SelectObject(hdc, KControlDecorator::m_hEdge1);

	if( !m_bNoFrame)
        Control::DrawBox(hdc, &rect, &m_pView->m_rcClip);

	SelectObject(hdc, hPen);
#else
	HPEN hPen = (HPEN) SelectObject(hdc, m_hPen);
	if( !m_bNoFrame)
		Control::DrawBox(hdc, &rect, &m_pView->m_rcClip);
	SelectObject(hdc, hPen);
#endif
//	m_editor.CEditor::OnPaint(hdc, &m_pView->m_rcClip);
	pt.x += sizeEditor.cx;
	return pt;
}

void	CEdit::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute) {
		case A_NULL:
			m_strName = (LPCSTR) value;
			break;
		case A_TEXT:
			m_strText = (LPCSTR) value.pop();
			break;
		case A_WIDTH:
			m_nWidth = value.pop();
			break;
		case A_LIMIT:
			m_nLimit = value.pop();
			break;
		case A_PASSWORD:
			m_nStyle |= CEditor::PASSWORD;
			break;
		case A_READONLY:
			m_nStyle |= CEditor::READONLY;
			break;
		case A_COLOR:
			m_nColor = ToColor(value);
			break;
		case A_MULTILINE:
			m_nStyle |= CEditor::MULTILINE | CEditor::WRAP;
			m_nHeight = value.pop();
			if (m_nHeight <= 0)
				m_nHeight = 4;
			break;
		case A_NUMBER:
			m_nStyle |= CEditor::NUMBER;
			break;
		case A_NOFRAME:
			m_bNoFrame = TRUE;
		default:
			CElement::Set(nAttribute, value);
			break;
	}
}

void	CEdit::GetText(std::string *pstrText)
{
	int n = m_editor.GetCharCount();
	char *ptr = (char *) _alloca(n + 1);
	m_editor.Save(ptr);
	*pstrText = ptr;
}

void	CEdit::GetText(LPSTR strText, int nMaxLen)
{
	ASSERT(m_editor.GetCharCount() <= nMaxLen);
    m_editor.Save(strText);
}

void	CEdit::SetText(LPCSTR szText)
{
	m_editor.Clear();
	m_editor.Load(szText);
	m_editor.OnKeyDown( VK_END);
}

CElement*	CEdit::FindElement(LPCSTR szName)
{
	if (stricmp(szName, m_strName.c_str()) == 0)
		return this;
	return 0;
}

POINT HyperElement::CLink::UpdatePosition(HDC hdc, POINT pt, int nCellHeight)
{
	m_ptStart.x = pt.x + m_pView->m_ptWindow.x;
	m_ptStart.y = pt.y + m_pView->m_ptWindow.y - m_pView->m_nScroll;
	m_nCellHeight = nCellHeight;
	pt = CWord::UpdatePosition(hdc, pt, nCellHeight);
	m_ptEnd.x = pt.x + m_pView->m_ptWindow.x;
	m_ptEnd.y = pt.y + m_pView->m_ptWindow.y -m_pView->m_nScroll + nCellHeight;

	pt.y += 5;

	return pt;
}

POINT HyperElement::CLink::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
	if (m_bHighLight) {
		COLORREF nColor = m_nColor;
		m_nColor = COLOR_LINK_HIGHLIGHT;
		pt = CWord::OnPaint(hdc, pt, nCellHeight);
		m_nColor = nColor;

		pt.y += 5;

		return pt;
	}
	else {
		pt = CWord::OnPaint(hdc, pt, nCellHeight);

		pt.y += 5;

		return pt;
	}
}

void	HyperElement::CLink::Reset()
{
	CWord::Reset();

	m_varParameter.destroy();
	m_nColor = COLOR_LINK;
	m_strName.clear();
	m_bHighLight = FALSE;
}

void	HyperElement::CLink::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute) {
		case A_NULL:
			m_strName = (LPCSTR) value;
			break;
		case A_TEXT:
			m_strText += (LPCSTR) value.pop();
			break;
		case A_PARAMETER:
			m_varParameter = value.copy();
			break;
		default:
			CWord::Set(nAttribute, value);
			break;
	}
}

BOOL	HyperElement::CLink::OnLButtonDown(POINT pt)
{
	if (pt.y < m_ptStart.y || pt.y >= m_ptEnd.y 
		|| (pt.y < m_ptStart.y + m_nCellHeight && pt.x < m_ptStart.x)
        || (pt.y >= m_ptEnd.y - m_nCellHeight && pt.x >= m_ptEnd.x))
		return FALSE;
	m_pView->SetFocus();
	m_pView->OnLink(m_strName.c_str(), m_varParameter);
	return TRUE;
}

BOOL	HyperElement::CLink::OnMouseMove(POINT pt)
{
	if (pt.y < m_ptStart.y || pt.y >= m_ptEnd.y 
		|| (pt.y < m_ptStart.y + m_nCellHeight && pt.x < m_ptStart.x)
        || (pt.y >= m_ptEnd.y - m_nCellHeight && pt.x >= m_ptEnd.x)
		|| !PtInRect(&m_pView->m_rcClip, pt)) {
			HyperElement::CLink::OnMouseLeave();
		return FALSE;
	}
	if (!m_bHighLight) {
		m_pView->SetTrackElement(this);
		m_bHighLight = TRUE;
		RECT rect = { 0, m_ptStart.y, 0x7fffffff, m_ptEnd.y};
		IntersectRect(&rect, &rect, &m_pView->m_rcClip);
		m_pView->UpdateRect(&rect);
	}
	return TRUE;
}

void	HyperElement::CLink::OnMouseLeave()
{
	if (m_bHighLight) {
		m_bHighLight = FALSE;
		RECT rect = { 0, m_ptStart.y, 0x7fffffff, m_ptEnd.y};
		IntersectRect(&rect, &rect, &m_pView->m_rcClip);
		m_pView->UpdateRect(&rect);
	}
}

CElement*	HyperElement::CLink::FindElement(LPCSTR szName)
{
	if (strcmp(szName, m_strName.c_str()) == 0)
		return this;
	return 0;
}

void	HyperElement::CBitmap::Reset()
{
	CElement::Reset();

	DeleteObject(m_hBitmap);
	m_hBitmap = 0;
	m_strBitmap.clear();
	m_nColorKey = (UINT) -1;

#ifdef GAME
	m_nDesireWidth = 0;
#endif
}

void	HyperElement::CBitmap::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute) {
		case A_NULL:
			m_strBitmap = (LPCSTR) value;
			break;
		case A_COLORKEY:
			m_nColorKey = ToColor(value);
			break;
#ifdef GAME
		case A_WIDTH:
			m_nDesireWidth = value.pop();
			break;
#endif

		default:
			CElement::Set(nAttribute, value);
			break;
	}
}

int		HyperElement::CBitmap::Layout()
{
#ifdef GAME
	if( m_nDesireWidth)
	{
		int nMin = KControlDecorator::GetSize( KControlDecorator::RES_BUTTON_LEFT).cx + 
					KControlDecorator::GetSize( KControlDecorator::RES_BUTTON_RIGHT).cx; 
		if( nMin > m_nDesireWidth)
			m_nDesireWidth = nMin;

		m_size.cx = m_nDesireWidth;
		m_size.cy = KControlDecorator::GetButtonHeight();
	}
	else
	{
#endif
		char szPath[MAX_PATH+1];

		wsprintf(szPath, "%s\\%s.bmp", m_pView->m_strDirectory.c_str(),  m_strBitmap.c_str());

		m_hBitmap = (HBITMAP) LoadImage(0, szPath, IMAGE_BITMAP, 0, 0, LR_LOADFROMFILE);

		if (m_hBitmap)
		{
			BITMAP bm;
			GetObject(m_hBitmap, sizeof(BITMAP), &bm);

			m_size.cx = bm.bmWidth;
			m_size.cy = bm.bmHeight;
		}
		else {
			m_size.cx = 0;
			m_size.cy = 0;
		}
#ifdef GAME
	}
#endif

	return m_size.cy;
}

POINT	HyperElement::CBitmap::UpdatePosition(HDC hdc, POINT pt, int nCellHeight)
{
	int wrap = m_pView->m_nWrap + ( (pt.x < 0)? pt.x * -2 : 0);

	if (pt.x + m_size.cx > wrap) {
		pt.x = 0;
		pt.y += nCellHeight;
	}

	pt.x += m_size.cx;

	return pt;
}

POINT	HyperElement::CBitmap::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
	int wrap = m_pView->m_nWrap + ( (pt.x < 0)? pt.x * -2 : 0);

	if (pt.x + m_size.cx > wrap) {
		pt.x = 0;
		pt.y += nCellHeight;
	}
	int	nDelta = (nCellHeight - m_size.cy)/2  - m_pView->m_nScroll;

	RECT rect;
	rect.left = pt.x + m_pView->m_ptWindow.x;
	rect.top = pt.y + nDelta + m_pView->m_ptWindow.y;
	rect.right = rect.left + m_size.cx;
	rect.bottom = rect.top + m_size.cy;

	RECT rcClip;
	IntersectRect(&rcClip, &rect, &m_pView->m_rcClip);
	if ( !IsRectEmpty(&rcClip)) {
#ifdef GAME 
		if( 0 != m_nDesireWidth)
		{
			KControlDecorator::DrawButtonPattern( hdc, &rect, &m_pView->m_rcClip, m_nColorKey);
		}
		else
		{
#endif
			if(m_hBitmap)
			{
				HDC hdcMemory = CreateCompatibleDC(hdc);
				ASSERT(hdcMemory);
				HBITMAP hBitmap = (HBITMAP) SelectObject(hdcMemory, m_hBitmap);

				int	nWidth = rcClip.right - rcClip.left;
				int nHeight = rcClip.bottom - rcClip.top;

				if (m_nColorKey == (UINT) -1)
					BitBlt(hdc, rcClip.left, rcClip.top, rcClip.right - rcClip.left, rcClip.bottom - rcClip.top, 
						hdcMemory, rcClip.left - rect.left, rcClip.top - rect.top, SRCCOPY);
				else
					Control::TransparentBlt(hdc, rcClip.left, rcClip.top, nWidth , nHeight , 
						hdcMemory, rcClip.left - rect.left, rcClip.top - rect.top, m_nColorKey);

				SelectObject(hdcMemory, hBitmap);
				DeleteDC(hdcMemory);
			}

#ifdef GAME
		}
#endif
		

	}
	pt.x += m_size.cx;
	return pt;
}

void	CButton::Reset()
{
	CBitmap::Reset();

	m_varParameter.destroy();
	m_strName.clear();
	m_strText.clear();
	m_nColor = RGB( 255, 255, 255);
	m_bHighLight = FALSE;
	m_bDisabled = FALSE;         
}


void	CButton::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute) {
		case A_NULL:
			m_strName = (LPCSTR) value;
			break;

		case A_TIP:
			m_strTip = ( LPCSTR) value.pop();
			break;

		case A_BITMAP:
			m_strBitmap = (LPCSTR) value.pop();
			break;
		case A_PARAMETER:
			m_varParameter = value.copy();
			break;
		case A_TEXT:
			m_strText = (LPCSTR) value.pop();
			break;
		case A_COLOR:
			m_nColor = ToColor( value);
			break;
		case A_DISABLED:
			m_bDisabled = TRUE;
			break;
		case A_COLORKEY:
			m_nColorKey = ToColor(value);
			break;
#ifdef GAME
		case A_WIDTH:
			m_nDesireWidth = 6 * ( (int) value.pop() + 2);
			break;
#endif

		default:
			CBitmap::Set(nAttribute, value);
			break;
	}
}


POINT	CButton::UpdatePosition(HDC hdc, POINT pt, int nCellHeight)
{
	m_nDelta = (nCellHeight - m_size.cy)/2  - m_pView->m_nScroll;

	m_pView->m_nWrap--;
	pt = CBitmap::UpdatePosition(hdc, pt, nCellHeight);
	m_pView->m_nWrap++;
	m_pt.x = pt.x - m_size.cx;
	m_pt.y = pt.y;
	pt.x++;
	return pt;
}

POINT	CButton::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
	if( !m_bShow)
		return UpdatePosition( hdc, pt, nCellHeight);

	m_pView->m_nWrap--;

    if (m_bHighLight) {
		m_pView->m_ptWindow.x++;
		m_pView->m_ptWindow.y++;
		pt = CBitmap::OnPaint(hdc, pt, nCellHeight);
		m_pView->m_ptWindow.x--;
		m_pView->m_ptWindow.y--;
	}
	else {
		pt = CBitmap::OnPaint(hdc, pt, nCellHeight);
	}

//#ifdef DEF_UI_RENEWALL_081016
//    if ( m_bFocus )
//    {
//        RECT rect;
//        rect.left = m_pt.x + m_pView->m_ptWindow.x;
//        rect.top = m_pt.y + m_nDelta + m_pView->m_ptWindow.y;
//        rect.right = rect.left + m_size.cx+1;
//        rect.bottom = rect.top + m_size.cy+1;
//
//        KControlDecorator::DrawBitmap(hdc, m_hBitmapEx[FOCUS], &rect, &m_pView->m_rcClip, -1);
//    }
//#endif   

	if( !m_strText.empty())
	{
		RECT rect;
		rect.left = m_pt.x + m_pView->m_ptWindow.x;
		rect.top = m_pt.y + m_nDelta + m_pView->m_ptWindow.y;
		rect.right = rect.left + m_size.cx+1;
		rect.bottom = rect.top + m_size.cy+1;

        COLORREF color;
		COLORREF frontColor = m_nColor;

		
        if (m_bHighLight)
		{
			OffsetRect( &rect, 1, 1);
			frontColor = RGB( 255, 255, 255);
		}

        // 폰트를 2번 그려 음영 효과를 준다.
		OffsetRect( &rect, 1, 1);
		color = SetTextColor( hdc, RGB( 100, 100, 100));
		Control::DrawText( hdc, m_strText.c_str(), (int) m_strText.size(), &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE );        
		OffsetRect( &rect, -1, -1);
		SetTextColor( hdc, frontColor);
		Control::DrawText( hdc, m_strText.c_str(), (int) m_strText.size(), &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE );

		SetTextColor( hdc, color);
	}

	m_pView->m_nWrap++;
	pt.x++;

	return pt;
}

BOOL	CButton::OnLButtonDown(POINT pt)
{
    

	RECT rect;
	rect.left = m_pt.x + m_pView->m_ptWindow.x;
	rect.top = m_pt.y + m_nDelta + m_pView->m_ptWindow.y;
	rect.right = rect.left + m_size.cx+1;
	rect.bottom = rect.top + m_size.cy+1;

    if (!PtInRect(&rect, pt))
        return FALSE;


	if( m_bShow) {
		m_pView->SetFocus();
        // 버튼 다운시가 아니라 버튼 업시 링크 처리를 위해 이 부분을 막는다.
        m_pView->OnLink(m_strName.c_str(), m_varParameter);
	}

	return TRUE;
}

void	CButton::OnMouseLeave()
{

	CElement::OnMouseLeave();


	if (m_bHighLight) {
		// CElement::OnMouseLeave();
		m_bHighLight = FALSE;        
		RECT rect;
		rect.left = m_pt.x + m_pView->m_ptWindow.x;
		rect.top = m_pt.y + m_nDelta + m_pView->m_ptWindow.y;
		rect.right = rect.left + m_size.cx+1;
		rect.bottom = rect.top + m_size.cy+1;

		IntersectRect(&rect, &rect, &m_pView->m_rcClip);
		m_pView->UpdateRect(&rect);
	}
}

BOOL CButton::PtInElement( POINT pt)
{
    RECT rect;
    rect.left = m_pt.x + m_pView->m_ptWindow.x;
    rect.top = m_pt.y + m_nDelta + m_pView->m_ptWindow.y;
    rect.right = rect.left + m_size.cx+1;
    rect.bottom = rect.top + m_size.cy+1;
    return PtInRect(&rect, pt);
}

BOOL	CButton::OnMouseMove(POINT pt)
{
	if( m_bDisabled)
		return FALSE;

	CElement::OnMouseMove( pt);

	RECT rect;
	rect.left = m_pt.x + m_pView->m_ptWindow.x;
	rect.top = m_pt.y + m_nDelta + m_pView->m_ptWindow.y;
	rect.right = rect.left + m_size.cx+1;
	rect.bottom = rect.top + m_size.cy+1;

	if (!PtInRect(&rect, pt)) {
		CButton::OnMouseLeave();
		return FALSE;
	}


	if (!m_bHighLight) {
		m_pView->SetTrackElement(this);
		m_bHighLight = TRUE;
		IntersectRect(&rect, &rect, &m_pView->m_rcClip);
		m_pView->UpdateRect(&rect);
	}

	return TRUE;
}

CElement*	CButton::FindElement(LPCSTR szName)
{
	if (strcmp(szName, m_strName.c_str()) == 0)
		return this;
	return 0;
}

POINT	CBackground::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
	int nScroll = m_pView->m_nScroll;
	RECT rcClip = m_pView->m_rcClip;

	m_pView->m_nScroll = 0;
	m_pView->m_rcClip.left = -0x40000000;
	m_pView->m_rcClip.top = -0x40000000;
	m_pView->m_rcClip.right = 0x40000000;
	m_pView->m_rcClip.bottom = 0x40000000;
	
	CFrame::OnPaint(hdc, pt, nCellHeight);

	m_pView->m_rcClip = rcClip;
	m_pView->m_nScroll = nScroll;

	return pt;
}

//----------------------------------------------------------------------------------------------------
// 콤보 박스
//----------------------------------------------------------------------------------------------------


void CComboBox::KillFocus()
{
}


POINT CComboBox::UpdatePosition(HDC hdc, POINT pt, int nCellHeight)
{

    return pt;
}

POINT CComboBox::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{	


	return pt;
}

void CComboBox::Reset()
{
    CBitmap::Reset();
}

void CComboBox::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute)
	{
		case A_PARAMETER:
			{
				for ( ; value.consp() ; ) {
					LPCSTR pStr = value.pop();
					m_vList.push_back( pStr);
				}
			}
			break;
		case A_BITMAP:
			{
				m_strBitmap = (LPCSTR) value.pop();
			}
			break;
		default:

			CElement::Set(nAttribute, value);
			break;
	}
}

BOOL CComboBox::OnLButtonDown(POINT pt)
{
	RECT rect;
	rect.left = m_pt.x + m_pView->m_ptWindow.x;
	rect.top = m_pt.y + m_pView->m_ptWindow.y;
	rect.right = rect.left + m_size.cx;
	rect.bottom = rect.top + m_size.cy;

	if (!PtInRect(&rect, pt))
		return FALSE;

	m_pView->SetFocus();
	m_pView->m_pFocusElement = this;

	m_pView->UpdateRect(&rect);
	return TRUE;
}

//------------------------------------------------------------------------------------------------
// 리스트 박스
//------------------------------------------------------------------------------------------------

// CList

//void CList::OnSelChange()
//{
//	m_pView->SetFocus();
//	m_pView->OnLink(m_strName.c_str(), lisp::var());
//}

int	CList::Layout()
{
	RECT rect = { 0, 0, m_nWidth, m_nHeight};

	InflateRect( &rect, - BORDER, - BORDER);
    
	m_listbox.PresetFont( m_pView->m_hFont, m_pView->m_nFontHeight);
	m_listbox.PresetParent(m_pView);

    // 하위 리스트 컨트롤을 생성 기본적으로 리스트에 스크롤을 달도록 한다
	m_listbox.Create(m_pView, &rect, CControl::VSCROLL);

    //m_listbox.m_pList = this;
	return m_nHeight;
}

POINT CList::UpdatePosition( HDC hdc, POINT pt, int nCellHeight)
{
	m_pt.x = pt.x;
	m_pt.y = pt.y;

	POINT lbpt = { pt.x + m_pView->m_ptWindow.x + BORDER, pt.y - m_pView->m_nScroll + m_pView->m_ptWindow.y + BORDER};
    m_listbox.CListBox::OnMove( lbpt);

	pt.x += m_nWidth;

	if( pt.x > m_pView->m_nWrap)
		pt.x = 0;

	return pt;
}

POINT CList::OnPaint( HDC hdc, POINT pt, int nCellHeight)
{
	RECT rect = { pt.x , pt.y , pt.x + m_nWidth, pt.y + m_nHeight};
	OffsetRect( &rect,m_pView->m_ptWindow.x, m_pView->m_ptWindow.y - m_pView->m_nScroll);

	if( !m_bDisabled && !m_listbox.m_bNoFrame)
	{
#ifdef GAME
        // 리스트 박스의 외곽을 그려준다.
        // 실제 글짜는 CListBox에서 그려준다. 이곳은 외곽만 그린다.


		KControlDecorator::DrawEdge(hdc, &rect, &m_pView->m_rcClip);

#else
		DrawEdge( hdc, &rect, EDGE_BUMP, BF_RECT);
#endif
	}

	pt.x += m_nWidth;
	// pt.y += m_nHeight;

	if( pt.x > m_pView->m_nWrap)
		pt.x = 0;

	return pt;
}


void CList::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute)
	{
	case A_LIMIT:
		m_listbox.m_nMaxElement = (int) value.pop();
		break;

	case A_WIDTH:
		m_nWidth = value.pop();
		break;

	case A_HEIGHT:
		m_nHeight = value.pop();
		break;
			
	case A_PARAMETER:
		{
			for ( ; value.consp() ; )
			{
				LPCSTR pStr = value.pop();
				m_listbox.AddString( pStr, RGB( 255, 255, 255) );
			}
		}
		break;

	case A_READONLY:
		{
			m_listbox.m_bReadOnly = TRUE;
		}break;
		
	case A_NULL:
		m_strName = (LPCSTR) value;
		break;
	case A_DISABLED:
		m_bDisabled = TRUE;
		break;
	case A_NOSCROLL:
		m_listbox.m_bNoScroll = TRUE;
		break;
	case A_NOFRAME:
		m_listbox.m_bNoFrame = TRUE;
		break;
	}
}

void CList::AddString( LPCTSTR pStr, int nColor, bool bMark ) 
{
	m_listbox.AddString( pStr, nColor, bMark );

#ifdef GAME

	RECT rect = { m_pt.x , m_pt.y , m_pt.x + m_nWidth, m_pt.y + m_nHeight};
	OffsetRect( &rect, m_pView->m_ptWindow.x, m_pView->m_ptWindow.y);
	IntersectRect(&rect, &rect, &m_pView->m_rcClip);
	m_pView->UpdateRect(&rect);
#endif
}

void CList::AllClear()
{
	m_listbox.AllClear();
}

void CList::OnVScroll(WPARAM wParam)
{
	m_listbox.OnVScroll( wParam);
}

int CList::GetSize()
{
	return m_listbox.GetSize();
}



// DecoLine
void CDecoLine::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute)
	{
	case A_NULL:
		if( 0x80000000 == m_ptBegin.x)
			m_ptBegin.x = (int) value;
		else if( 0x80000000 == m_ptBegin.y)
			m_ptBegin.y = (int) value;
		else if( 0x80000000 == m_ptEnd.x)
			m_ptEnd.x = (int) value;
		else if( 0x80000000 == m_ptEnd.y)
			m_ptEnd.y = (int) value;
		break;
	}
}

POINT CDecoLine::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
	if( m_ptBegin.x != m_ptEnd.x)
		KControlDecorator::DrawHLine( hdc, m_pView->m_ptWindow.x + m_ptBegin.x, m_pView->m_ptWindow.x + m_ptEnd.x, m_pView->m_ptWindow.y + m_ptBegin.y, &m_pView->m_rcClip);
	else
		KControlDecorator::DrawVLine( hdc, m_pView->m_ptWindow.y + m_ptBegin.y, m_pView->m_ptWindow.y + m_ptEnd.y, m_pView->m_ptWindow.x + m_ptBegin.x, &m_pView->m_rcClip);

	return pt;
}


// CDotLine
void CDotLine::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute)
	{
	case A_NULL:
		if( 0x80000000 == m_ptBegin.x)
			m_ptBegin.x = (int) value;
		else if( 0x80000000 == m_ptBegin.y)
			m_ptBegin.y = (int) value;
		else if( 0x80000000 == m_ptEnd.x)
			m_ptEnd.x = (int) value;
		else if( 0x80000000 == m_ptEnd.y)
			m_ptEnd.y = (int) value;
		else if( 0x80000000 == m_nDraw)
			m_nDraw = (int)value;
		else if( 0x80000000 == m_nEmpty)
			m_nEmpty = (int)value;
		break;
	}
}

POINT CDotLine::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{
	int i;
	if( m_ptBegin.x != m_ptEnd.x)		
	{		// 수평 	horizontality.
		for(i = m_ptBegin.x ; i < m_ptEnd.x - m_nDraw; i+= m_nDraw )
		{			
			OnDraw(hdc, i , m_ptBegin.x + i + m_nDraw, 1);		// H -> 1
			i+= m_nEmpty;
		}
	}
	else		
	{
		for(i = m_ptBegin.y ; i < m_ptEnd.y - m_nDraw; i+= m_nDraw )
		{			
			OnDraw(hdc, CPoint(m_ptBegin.x, i) ,  CPoint(m_ptBegin.x, m_ptBegin.y + i + m_nDraw), 0);		// H -> 1
			i+= m_nEmpty;
		}
	}

	return pt;
}

void CDotLine::OnDraw(HDC hdc, CPoint ptStart, CPoint ptEnd, bool flag)
{
	if( flag)
		KControlDecorator::DrawHLine( hdc, m_pView->m_ptWindow.x + ptStart.x, m_pView->m_ptWindow.x + ptEnd.x, m_pView->m_ptWindow.y + ptStart.y, &m_pView->m_rcClip);
	else
		KControlDecorator::DrawVLine( hdc, m_pView->m_ptWindow.y + ptStart.y, m_pView->m_ptWindow.y + ptEnd.y, m_pView->m_ptWindow.x + ptStart.x, &m_pView->m_rcClip);

}


BOOL CElement::OnMouseMove(POINT pt) 
{
	if( !m_strTip.empty()) {

		if( !PtInElement( pt))
			OnMouseLeave();
		else if( m_pView->m_pTrackElement != this) {
			m_pView->SetTrackElement(this);
			m_bTipOwner = TRUE;
			KGameSys::SetToolTip( m_strTip.c_str());
		}	
	}

	return FALSE;
}

void CElement::OnMouseLeave() 
{
	if( !m_strTip.empty() && m_bTipOwner)
	{
		KGameSys::SetToolTip( "");
		m_bTipOwner = FALSE;
	}
}

// CCheckButton
POINT CCheckButton::UpdatePosition( HDC hdc, POINT pt, int nCellHeight)
{
	m_pt = pt;

	int wrap = m_pView->m_nWrap + ( (pt.x < 0)? pt.x * -2 : 0);

	if (pt.x + WIDTH > wrap )
	{
		pt.x = 0;
		pt.y += nCellHeight;
	}

	pt.x += WIDTH;

	return pt;
}

POINT CCheckButton::OnPaint( HDC hdc, POINT pt, int nCellHeight)
{
	int wrap = m_pView->m_nWrap + ( (pt.x < 0)? pt.x * -2 : 0);

	if (pt.x + WIDTH > wrap)
	{
		pt.x = 0;
		pt.y += nCellHeight;
	}

	m_nDelta = (nCellHeight - HEIGHT)/2  - m_pView->m_nScroll;

	m_pt = pt;

	RECT rect;
	rect.left = m_pt.x + m_pView->m_ptWindow.x;
	rect.top = m_pt.y + m_nDelta + m_pView->m_ptWindow.y;

	rect.right = rect.left + WIDTH;
	rect.bottom = rect.top + HEIGHT;

	RECT rcClip;
	IntersectRect( &rcClip, &rect, &m_pView->m_rcClip );
	if ( !IsRectEmpty( &rcClip ) )
	{
		if ( m_bCheck )
		{
			HBRUSH hbr = CreateSolidBrush( KControlDecorator::EDGE0COLOR );
			FillRect( hdc, &rcClip, hbr );
			DeleteBrush( hbr );
		}
		else
		{
			KControlDecorator::DrawEdge( hdc, &rect, &rcClip, TRUE );
		}
	}

	pt.x += WIDTH;
	return pt;
}

BOOL CCheckButton::OnLButtonDown( POINT pt)
{
	RECT rect;
	rect.left = m_pt.x + m_pView->m_ptWindow.x;
	rect.top = m_pt.y + m_nDelta + m_pView->m_ptWindow.y;

	rect.right = rect.left + WIDTH;
	rect.bottom = rect.top + HEIGHT;

	if ( PtInRect( &rect, pt ) )
	{
		m_bCheck = !m_bCheck;
		m_pView->UpdateRect(&rect);
		m_pView->OnMessage( CControl::CM_CHECKBUTTON_CLICK, m_pView);
		return TRUE;
	}

	return FALSE;
}

void CCheckButton::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute)
	{
	case A_NULL:
		m_strName = (LPCSTR) value;
		break;
	default:
		CElement::Set(nAttribute, value);
		break;
	}
}

POINT CSeparator::UpdatePosition( HDC hdc, POINT pt, int nCellHeight)
{
	if( pt.x == 0){
		pt.y += HEIGHT;
	} else { 
		pt.x = 0;
		pt.y += (nCellHeight + HEIGHT);
	}

	return pt;
}

POINT CSeparator::OnPaint( HDC hdc, POINT pt, int nCellHeight)
{
	if( pt.x == 0){
		KControlDecorator::DrawHLine( 
			hdc, 
			m_pView->m_ptWindow.x + pt.x,
			m_pView->m_ptWindow.x + pt.x + m_pView->m_sizeWindow.cx, 
			m_pView->m_ptWindow.y + pt.y + HEIGHT / 2, 
			&m_pView->m_rcClip, 
			TRUE);

		pt.y += HEIGHT;
	} else { 
		pt.x = 0;
		pt.y += nCellHeight;
		KControlDecorator::DrawHLine( 
			hdc, 
			m_pView->m_ptWindow.x + pt.x, 
			m_pView->m_ptWindow.x + pt.x + m_pView->m_sizeWindow.cx, 
			m_pView->m_ptWindow.y + pt.y + HEIGHT / 2, 
			&m_pView->m_rcClip, 
			TRUE);

		pt.y += HEIGHT;
	}

	return pt;
}


// CProgressBar

int	CProgressBar::Layout()
{
	RECT rect = {
		0, 0,
		m_nWidth, CControlEx::LAYOUT_BAR_HEIGHT,
	};

	m_bar.m_fProgress = 1.0f;
	m_bar.m_nColor = RGB( 255, 255, 255);
	m_bar.m_nBrush = CControlEx::CProgress::HPIMG;

	m_bar.Create( m_pView, &rect);

	return CControlEx::LAYOUT_BAR_HEIGHT;
}

POINT CProgressBar::UpdatePosition( HDC hdc, POINT pt, int nCellHeight)
{
	if (pt.x + m_nWidth > m_pView->m_nWrap) {
		pt.x = 0;
		pt.y += nCellHeight;
	}

	int nDelta = (nCellHeight - CControlEx::LAYOUT_BAR_HEIGHT)/2  - m_pView->m_nScroll;
	POINT ptProgress = {pt.x + 2 + m_pView->m_ptWindow.x, pt.y + 2 + nDelta + m_pView->m_ptWindow.y};
	m_bar.CProgress::OnMove( ptProgress);
	pt.x += m_nWidth;
	return pt;
}

POINT CProgressBar::OnPaint( HDC hdc, POINT pt, int nCellHeight)
{
	return UpdatePosition( hdc, pt, nCellHeight);
}

void CProgressBar::Set(ATTRIBUTE nAttribute, lisp::var value)
{
	switch (nAttribute)
	{
	case A_WIDTH:
		m_nWidth = ( int) value.pop();
		break;

	case A_NULL:
		m_strName = ( LPCSTR) value;
		break;

	default:
		CElement::Set(nAttribute, value);
		break;
	}
}


void CFileChk::Set(ATTRIBUTE nAttribute, lisp::var value)
{	
	switch (nAttribute)
	{
		case A_COUNTRY_TYPE:
			{
				LPCSTR countrytype = (LPCTSTR) value.pop();
				if( !strcmp( countrytype, "KOR"))
					m_nCountryType = 1;
				if( !strcmp( countrytype, "ENG"))			
					m_nCountryType = 2;
				if( !strcmp( countrytype, "CHI"))			
					m_nCountryType = 3;
			} break;
		case A_FILENAME:
			m_strFilename = (LPCSTR)value.pop();
			break;
		case A_NULL:
			m_strName = ( LPCSTR) value;
			break;
	}	
}

CElement*	CFileChk::FindElement(LPCSTR szName)
{
	if (strcmp(szName, m_strName.c_str()) == 0)
		return this;
	return 0;
}

void	CEditLine::GetText(LPSTR strText, int nMaxLen)
{

    memcpy(strText, m_strTextChanged.c_str(), nMaxLen);
}

void	CEditLine::SetText(LPCSTR szText)
{
    m_strText.clear();
    m_strText.append(szText);
}

CElement*	CEditLine::FindElement(LPCSTR szName)
{
    if (stricmp(szName, m_strName.c_str()) == 0)
        return this;
    return 0;
}

void	CEditLine::Set(ATTRIBUTE nAttribute, lisp::var value)
{
    switch (nAttribute) {
        case A_NULL:
            m_strName = (LPCSTR) value;
            break;
        case A_TEXT:
            m_strText = (LPCSTR) value.pop();
            m_strTextChanged = m_strText;
            break;
        //case A_WIDTH:
        //    m_nWidth = value.pop();
        //    break;
        //case A_LIMIT:
        //    m_nLimit = value.pop();
        //    break;
        //case A_PASSWORD:
        //    m_nStyle |= CEditor::PASSWORD;
        //    break;
        //case A_READONLY:
        //    m_nStyle |= CEditor::READONLY;
        //    break;
        case A_COLOR:
            m_nColor = ToColor(value);
            break;
        //case A_MULTILINE:
        //    m_nStyle |= CEditor::MULTILINE | CEditor::WRAP;
        //    m_nHeight = value.pop();
        //    if (m_nHeight <= 0)
        //        m_nHeight = 4;
        //    break;
        //case A_NUMBER:
        //    m_nStyle |= CEditor::NUMBER;
        //  break;
        case A_ENDPOS:
            m_pointEndPos.x = (int)value.pop();
            m_pointEndPos.y = (int)value.pop();
            break;
        default:
            CElement::Set(nAttribute, value);
            break;
    }
}

POINT CEditLine::OnPaint(HDC hdc, POINT pt, int nCellHeight)
{

    SetTextColor(hdc, m_nColor);

    int	nCount = (int) m_strText.size();
    LPCSTR	lpString = m_strText.c_str();
    LPWSTR pGlyphs = (LPWSTR) _alloca(nCount * sizeof(WCHAR));
    LPINT pDxWidth = (LPINT) _alloca(nCount * sizeof(int));

    GCP_RESULTS result;
    memset(&result, 0, sizeof(GCP_RESULTS));
    result.lStructSize = sizeof(GCP_RESULTS);
    result.lpGlyphs = pGlyphs;
    result.nGlyphs = nCount;
    result.lpDx = pDxWidth;
    Control::GetCharacterPlacement(hdc, lpString, nCount, 0, &result, GetFontLanguageInfo(hdc));
    int nWindowWidth = m_pView->m_nWrap - BORDERX*2;

    LPCTSTR	str = lpString;
    POINT ptDelta;
    ptDelta.x = m_pView->m_ptWindow.x + BORDERX;
    ptDelta.y = m_pView->m_ptWindow.y + (nCellHeight - m_pView->m_nFontHeight) / 2 - m_pView->m_nScroll;
    POINT ptSave = pt;

    // 처음 좌표를 이전좌표로 교체
    POINT pt2 = pt;

    // 이어질 경우 이어서 쓴다.
    if (g_editmgr.m_pointPaintFocus.x != -1)
    {
        pt2 = g_editmgr.m_pointPaintFocus;
        ptSave = g_editmgr.m_pointPaintFocus;
    }
    // 라인을 클리어시에 포인트를 저장한다.
    else
        g_editmgr.m_pointPaintFocus = pt;

    int nCodePage = m_pView->m_nCodePage;

    // 글자 수로 중앙 정렬 실시
    int nSize = 0;
    // int nFontSize = pDxWidth;

    for (; *str; ) {
        // 글짜 한줄이 다 더해지고 나면 한줄을 뿌리고 계산
        if ((pt2.x += *pDxWidth) > nWindowWidth) {
            // 중앙 정렬
            if (m_pointEndPos.x != 0)
            {
                int moveX = (m_pointEndPos.x - g_editmgr.m_pointPaintFocus.x) / 2;        
                int posX = ptSave.x + moveX;

                Control::ExtTextOut(hdc, posX + ptDelta.x, ptSave.y + ptDelta.y, 
                    ETO_CLIPPED, &m_pView->m_rcClip, lpString, (int)(str - lpString), NULL);
            }
            else
            // 하나의 글짜를 화면에 뿌려준다.
            Control::ExtTextOut(hdc, ptSave.x + ptDelta.x, ptSave.y + ptDelta.y, 
                ETO_CLIPPED, &m_pView->m_rcClip, lpString, (int)(str - lpString), NULL);

            // 그리고 다시 다음글짜로 초기화
            pt2.x = *pDxWidth;
            pt2.y += nCellHeight;
            ptSave.x = 0; 
            ptSave.y = pt2.y;
            lpString = str;
            
            g_editmgr.m_pointPaintFocus.x = 0;
            nSize = pt2.x;
        }
        
        // 다음 글짜로 이동
        g_editmgr.m_pointPaintFocus.x += *pDxWidth;
        g_editmgr.m_pointPaintFocus.y = ptSave.y;
        //nSize = g_editmgr.m_pointPaintFocus.x;

        pDxWidth++;          

        if (Control::IsDBCSLeadByteEx(nCodePage, *str)) 
            str += 2;
        else
            str++;
    }

    // 중앙 정렬
    if (m_pointEndPos.x != 0)
    {
        int moveX = (m_pointEndPos.x - g_editmgr.m_pointPaintFocus.x) / 2;        
        int posX = ptSave.x + moveX;

        Control::ExtTextOut(hdc, posX + ptDelta.x, ptSave.y + ptDelta.y, 
            ETO_CLIPPED, &m_pView->m_rcClip, lpString, (int)(str - lpString), NULL);
    }
    else
    // 마지막을 출력하여 이동 줄이동시킨다?
    Control::ExtTextOut(hdc, ptSave.x + ptDelta.x, ptSave.y + ptDelta.y, 
        ETO_CLIPPED, &m_pView->m_rcClip, lpString, (int) (str - lpString), NULL);
    //return pt;
    return g_editmgr.m_pointPaintFocus;
}

POINT CEditLine::UpdatePosition(HDC hdc, POINT pt, int nCellHeight)
{

    int	nCount = (int) m_strText.size();
    LPCSTR	lpString = m_strText.c_str();
    LPWSTR pGlyphs = (LPWSTR) _alloca(nCount *sizeof(WCHAR));
    LPINT pDxWidth = (LPINT) _alloca(nCount * sizeof(int));

    GCP_RESULTS result;
    memset(&result, 0, sizeof(GCP_RESULTS));
    result.lStructSize = sizeof(GCP_RESULTS);
    result.lpGlyphs = pGlyphs;
    result.nGlyphs = nCount;
    result.lpDx = pDxWidth;
    Control::GetCharacterPlacement(hdc, lpString, nCount, 0, &result, GetFontLanguageInfo(hdc));
    int nWindowWidth = m_pView->m_nWrap - BORDERX*2;
    int nCodePage = m_pView->m_nCodePage;

    // 처음 좌표를 이전좌표로 교체
    //POINT pt2;

    // 이어질 경우 이어서 쓴다.
    if (g_editmgr.m_pointUpdataFocus.x != -1)
    {
        pt = g_editmgr.m_pointUpdataFocus;        
    }
    // 라인을 클리어시에 포인트를 저장한다.   
    else
        g_editmgr.m_pointUpdataFocus = pt;

    for (; *lpString; ) {
        if ((pt.x += *pDxWidth) > nWindowWidth) {
            pt.x = *pDxWidth;
            pt.y += nCellHeight;

            g_editmgr.m_pointUpdataFocus.x = 0;
        }

        // 다음 글짜로 이동
        g_editmgr.m_pointUpdataFocus.x += *pDxWidth;
        g_editmgr.m_pointUpdataFocus.y = pt.y;

        pDxWidth++;
        if (Control::IsDBCSLeadByteEx(nCodePage, *lpString)) 
            lpString += 2;
        else
            lpString++;
    }
    //return pt;
    return g_editmgr.m_pointUpdataFocus;
}