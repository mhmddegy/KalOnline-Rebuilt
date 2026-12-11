#pragma once
#include "control.h"
#include "lisp.h"

#ifdef GAME
#include "CControlEX.h"
#endif

class XFile;
namespace HyperElement
{
	class CElement;
	class CFrame;


}

class CScroll;

#ifdef GAME
class CHyperView : public CControlEx::CPositionRememberControl 
#else
class CHyperView : public CControl
#endif
{
public:
	typedef std::vector<HyperElement::CElement *> ElementVector;

// protected:
	HyperElement::CFrame	*m_pRoot;

	HFONT	m_hFont;
	int		m_nHeight;
	int		m_nScroll;

    //! 실제 윈도우 넓이(스크롤이 있을 경우 스크롤 뺀 x값)
	int		m_nWrap;

	int		m_nFontHeight;
	int		m_nCellHeight;
	std::string m_strDirectory;
	ElementVector	m_vTabStop;
	int	m_nTabStop;
	int		m_nCodePage;
	HyperElement::CElement	*m_pTrackElement;
	HyperElement::CElement	*m_pFocusElement;

	POINT	m_ptFrom;

	enum { 
		KWS_TITLE =		( 1 << 0),
		KWS_EDGE =		( 1 << 1),
		KWS_OVERLAPPED =( 1 << 2),
		KWS_VSCROLL =	( 1 << 3),
		KWS_SYSTEM =	( 1 << 4),
		KWS_CENTER =	( 1 << 5)
	};

	DWORD m_dwStyle;


public:
	CHyperView(void) { 	m_pRoot = 0; Reset(); }
	virtual ~CHyperView(void) { Reset(); }
	// void	Create(CControl	*pctrParent, LPRECT prcWindow);  
	virtual BOOL	Create(CControl	*pctrParent, LPRECT prcWindow, int nStyle = 0);  

	virtual void	Destroy();
	void	PresetCodePage(int nCodePage) { m_nCodePage = nCodePage; }
	void	PresetFont(HFONT hFont, int nFontHeight) { m_hFont = hFont; m_nFontHeight = nFontHeight; }
	BOOL	Load(LPCSTR szFilename, BOOL bReadTxt_ = FALSE);
	BOOL	Load(XFile *pFile);
	void	PresetDirectory(LPCSTR szDirectory) { m_strDirectory = szDirectory; }
	void	GetText(LPCSTR szName, std::string *pstrText);
	void	GetText(LPCSTR szName, LPSTR strText, int nMaxLen);
	void	SetText(LPCSTR szName, LPCSTR szText);
    void	SetTextafterRefresh(LPCSTR szName, LPCSTR szText);
	void	SetTexti(LPCSTR szName, int nNumber);

    /**
     *  인자1의 요소(CElement)를 찾아 인자2로 변환하여 삽입한다.
     * \param szName_ 요소의 명
     * \param nText_  변환값
     */
    void    SetChangedText(LPCSTR szName_, int nChangedText_, char* pzTextName_ = NULL, BOOL bExtension_ = FALSE);
    void    SetChangedText(LPCSTR szName_, LPCSTR szChangedText_, char* pzTextName_ = NULL, BOOL bExtension_ = FALSE);
    void    SetChangedText(LPCSTR szName_, int nChangedText_,  int nChangedText2_, char* pzTextName_ = NULL, BOOL bExtension_ = FALSE);
    void    SetChangedText(LPCSTR szName_, int nChangedText_,  int nChangedText2_, int nChangedText3_, int nChangedText4_, char* pzTextName_ = NULL, BOOL bExtension_ = FALSE);

	lisp::var GetParameter(LPCSTR szName);

	virtual void	VScroll(int dy);


#ifdef	GAME

	/**
	 *  프레임 별 처리 함수
	 * \date 2008-04-10
	 */
	void	OnPaint() { PaintWithDC(); }

#endif
	virtual CControl*	OnControlFromPoint(POINT pt);
	virtual void	OnPaint(HDC hdc, LPRECT prcClip);
	virtual void 	OnLButtonDown(POINT pt, WPARAM wParam);
	virtual void 	OnRButtonDown(POINT pt, WPARAM wParam);
	virtual void	OnMouseMove(POINT pt, WPARAM wParam);
	virtual void	OnMouseLeave(POINT pt, WPARAM wParam);
	virtual void	OnMove(POINT ptWindow);
	virtual void	OnVScroll(WPARAM wParam);
	virtual	BOOL	GetScrollInfoVert( int& nFull, int& nPage, int& nCur);
	virtual	void	OnMouseWheel(WPARAM wParam);
	virtual void	OnKeyDown(UINT nChar);
	virtual	void	OnOK();
	virtual void	OnCancel() {}
	virtual void	OnLink(LPCSTR szName, lisp::var varParameter);
	virtual void	OnSetType( BYTE byType) {}
// protected:
	void	AddTabStop(HyperElement::CElement *pElement) { m_vTabStop.push_back(pElement); }
	void	SetTrackElement(HyperElement::CElement *pElement);

    /**
     *  컨트롤을 갱신 시켜준다.
     *  settext너 setchangedtext 등으로 내부 요소를 변경후에 호출해주어야 갱신된다.
     * \date 2008-04-11
     * \param bLayOut 외부(프레임) 수정 여부
     */
    void    refresh(bool bLayOut = true);

protected:
	virtual void	Reset();
	virtual void	Initialize();
	void	UpdatePosition(HDC hdc);
};