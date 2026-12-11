#pragma once

#include "Control.h"
#include "CControlEx.h"

class CEditor 
    : public CControl
{
public:
	enum {
		WRAP = 1,
        MULTILINE = 2,
		READONLY = 4,
		PASSWORD = 8,
		NUMBER = 16,
	};

	class CChar {
	public:
		wchar_t	m_nCode;
	};
	class CIndex {
	public:
		int m_nLine;
		int m_nColumn;

		CIndex() {}
		CIndex(int nLine, int nColumn) : m_nLine(nLine), m_nColumn(nColumn) {}
	};

protected:
	class CLine {
	public:
        CLine() { m_pChar = NULL; }

		CChar	*m_pChar;
		int	m_nChar;
		int	m_nHeight;
		int	m_nReserve;
		void	Init();
		void	SetChar(int nChar);
	};

	int	    m_xPos;
	int	    m_yPos;
	CLine   *m_pLine;
	int	    m_nLine;
	int	    m_nReserve;
	POINT   m_ptScroll;
	POINT   m_ptCaret;
	SIZE    m_sizeCaret;
	int	    m_nCharW;
	int		m_nCharA;
	int	    m_nLimit;                           //@ 최대 문제 제한 수를 가진다.
	int	    m_nWidth;                           //@ 한 줄 너비를 가진다.
	int	    m_nHeight;                          //@ 전체 줄 높이를 가진다.
	CIndex    m_idxCaret;
	CIndex    m_idxAnchor;
	int	    m_nStyle;
	int	    m_nWrap;                            //@ 가로 최장 거리
	HWND	m_hWnd;
	HFONT	m_hFont;
	int	m_nCodePage;
	Control::LANGUAGE	m_nLanguage;
	COLORREF	m_nColor;
	int		m_nComSize;
	int		m_nComCursorPos;
	char	*m_szComStr;
	BYTE	*m_byComAttr;
	int		m_nComReserve;
	CControl *m_pParent;


public:
	CEditor(void);
	virtual ~CEditor(void) { Reset(); }

	BOOL	Create(CControl *pctrParent, LPRECT prcWindow, int nStyle = 0);


	virtual void	Destroy() { Reset(); CControl::Destroy(); }
	void	PresetColor(COLORREF nColor) { m_nColor = nColor; }
	void	PresetCodePage(int nCodePage) { /*m_nCodePage = nCodePage;*/ }
	void	PresetFont(HFONT hFont, int nFontHeight) { m_hFont = hFont; m_sizeCaret.cy = nFontHeight; }
	void	PresetParent(CControl *pParent) { m_pParent = pParent; }
	void	Clear();
	void    PresetLimitText(int nMax) { m_nLimit = nMax; }
	void    Load(const char *pBuffer);
	int		Save(char *pBuffer);
	int	    GetCharCount() { return m_nCharA; }
	int	    GetCharCountW() { return m_nCharW; }
	CIndex	CharFromPos(POINT *ppt);
	POINT   PosFromChar(CIndex idx);

	/**
	 *  모든 에디트의 키보드 문자 처리를 당담한다!
	 * \param *pChar 입력 문자열
	 * \param nChar 개수?
	 */
	void	ReplaceSel(CChar *pChar, int nChar);

	void	SetSel(CIndex idxStart, CIndex idxEnd);
	void    HScroll(int dx);
	void    VScroll(int dy);
	void	SetStyle( int nStyle) { m_nStyle = nStyle;}
	HWND	GetHwnd()	{ return m_hWnd;}

	virtual void	OnPaint(HDC hdc, LPRECT prcClip);
	virtual void	OnLButtonDown(POINT pt, WPARAM wParam);
	void	OnVScroll(WPARAM wParam);
	virtual void	OnMove(POINT ptWindow);
	virtual void	OnSetFocus();
	virtual void	OnKillFocus();
	virtual void	OnKeyDown(UINT nChar);
	virtual void	OnChar(UINT nChar);
	virtual void	OnImeChar(UINT nChar) { OnChar(nChar); }
	virtual void	OnImeStartComposition();
	virtual void	OnImeComposition(LPARAM lParam);
	virtual void	OnImeEndComposition();
    virtual void	OnImeNotify(WPARAM wParam);
	virtual	void	OnHScroll(WPARAM wParam);
	virtual	void	OnMouseWheel(WPARAM wParam);
    virtual BOOL	IsEditor( void) { return TRUE;}


protected:
	void	Reset();
	void    SetLine(int nLine);
	void	SetCompositionWindowPos();
	void	DisplayCaret();
	void	UpdateComposition();
	void	DrawComposition(HDC hdc, BOOL bUpdateCaret);
	int		LineFromPos(int* pY);
	void	DrawLine(HDC hdc, int y, int line);
	int		GetTextExtent(HDC hdc, LPCTSTR lpString, int nCount, LPINT pDxWidth, LPWSTR lpGlyphs);
	void	GetTextExtent(CChar *pChar, int nChar, LPINT pDxWidth);
	void    LoadW(const wchar_t *pBuffer);
	POINT	XPosFromChar(int nLine, int nColumn);
	int		YPosFromChar(int nLine);
	void	UpdateCaret();
	int		ColumnFromPos(int nLine, POINT *ppt);

};
