#pragma once

#include "link.h"


namespace Control
{
	class CDC;
	enum LANGUAGE {
		LANGUAGE_DEFAULT,
		TRADITIONAL_CHINESE,
		JAPANESE,
		KOREAN,
		SIMPLIFIED_CHINESE,
		ENGLISH,
	};

	enum CODEPAGE {
		CP_TRADITIONAL_CHINESE = 950,
		CP_KOREAN = 949,
		CP_SIMPLIFIED_CHINESE = 936,
		CP_ENGLISH = 1252,
	};

	enum {
		STATE_FOCUS = 1,
		STATE_COMPOSE = 2,
		STATE_CANDIDATE = 4,
	};
	extern int	m_nCodePage;
	extern int	m_nClientCP;
	extern int  m_bHongKong;

	LANGUAGE CodePageToLanguage(int nCodePage);
	LANGUAGE LanguageIdToLanguage(int nLanguageId);
	HFONT	CreateFont(LANGUAGE nLanguage, int nHeight, int nWeight = FW_NORMAL);
	DWORD	_GetCharacterPlacement(HDC hdc, LPCTSTR lpString, int nCount, int nMaxExtent, LPGCP_RESULTS lpResults, DWORD dwFlags);
	DWORD	GetCharacterPlacement(HDC hdc, LPCTSTR lpString, int nCount, int nMaxExtent, LPGCP_RESULTS lpResults, DWORD dwFlags);
	void	DrawBox(HDC hdc, LPRECT pRect, LPRECT prcClip);
	void	TransparentBlt(HDC hdcDest, int nXDest, int nYDest, int nWidth, int nHeight, 
		HDC hdcSrc, int nXSrc, int nYSrc, UINT cTransparent);
	BOOL	ExtTextOut(HDC hdc, int X, int Y, UINT fuOptions, CONST RECT *lprc, LPCTSTR lpString, UINT cbCount, CONST INT *lpDx);
	BOOL	TextOut(HDC hdc, int nXStart, int nYStart, LPCTSTR lpString, int cbString);
	int		DrawText(HDC hdc, LPCTSTR lpString, int nCount, LPRECT lpRect, UINT uFormat);
	__forceinline BOOL IsDBCSLeadByte(BYTE TestChar) { return (signed char) TestChar < 0; }
	__forceinline BOOL IsDBCSLeadByteEx(UINT CodePage, BYTE TestChar) { return (signed char) TestChar < 0; }
}

/*
******************************************************************

클  래  스  명 : CControl

설          명 : 모든 창의 기본이 되는 속성 클래스!!!(다양한 추상함수가 존재)

******************************************************************
*/
class CControl
{
public:
	enum STYLE { 
		OVERLAPPED  =	(1 << 0),
		VSCROLL		=	(1 << 1),
		DONTMOVE	=	(1 << 2)

	};

	enum MESSAGE {
		CM_LIST_SELCHANGE,
		CM_LIST_CLICK,
		CM_LIST_DBCLICK,
		CM_BUTTON_CLICK,
		CM_SLOT_CLICK,
		CM_SLOT_SELCOUNT,
		CM_SLOT_BUTTONUP,
		CM_EDIT_CHANGE,
		CM_TAB_SELPAGE,
		CM_CHECKBUTTON_CLICK,
		CM_VIEW_LBDOWN,
		CM_VIEW_RBDOWN,
		CM_SCROLL_MOVE,
		CM_TAB_OUT_OF_SELPAGE,


	};
	// protected:

	//! 윈도우 좌표 ( 주의 !!! 외곽 선 및 타이틀을 뺀 좌표)
	POINT	m_ptWindow;
	//! 윈도우 크기 ( 주의 !!! 외곽 선 및 타이틀을 뺀 영역)
	SIZE	m_sizeWindow;
	//! 현재 윈도우 클립 영역 ( 주의 !!! 외곽 선 및 타이틀을 뺀 영역)
	RECT	m_rcClip;

	//! 부모 윈도우
	CControl	*m_pctrParent;
	//! 오너 윈도우
	CControl	*m_pctrOwner;
	//! 스크롤 윈도우
	CControl	*m_pScroll;

	CLink	m_linkParent;
	CLink	m_linkChild;
	BOOL	m_bDisabled;
	int		m_nStyle;
	BOOL	m_bHide;

#ifdef	GAME
	Control::CDC	*m_pDC;
#endif

public:
	CControl(void) 
	{ 
		m_linkParent.m_pNext = 0; 
		m_pScroll = 0; 
		m_bDisabled = FALSE; 
		Reset(); 
		m_bHide = FALSE;
	}

	virtual ~CControl() { Reset(); }
	inline	BOOL	IsInitialized() { return m_linkParent.m_pNext != 0; }
	virtual BOOL	Create(CControl *pctrParent, LPRECT prcWindow, int nStyle=0);
	void	Create();

	BOOL FindChild( CControl* p) {
		for (CLink *pLink = m_linkChild.m_pPrev; pLink != &m_linkChild; pLink = pLink->m_pPrev) {
			CControl *pControl = LINK_POINTER(pLink, CControl, m_linkParent);
			if( p == pControl) {
				return TRUE;
			}
		}
		return FALSE;
	}

#ifdef	GAME
	void	CreateDC();
#endif
	virtual void	Destroy() { Reset(); }
	CControl *GetParent() { return m_pctrParent; }
	inline void	SetCapture();
	inline void ReleaseCapture();
	inline CControl *GetCapture();

	// inline void	SetFocus();
	virtual void	CControl::SetFocus();

	inline CControl *GetFocus();
	inline void	SetTrack();
	inline CControl	*ControlFromPoint(POINT pt);
	virtual void	BringControlToTop();
	void	InvalidateRect(LPRECT lpRect);
	inline void	UpdateRect(LPRECT lpRect);
#ifdef	GAME
	/**
	*  무효화 영역을 갱신한다.
		*  컨트롤은 자신의 영역을 가지고 있으므로 자신의 영역만 갱신하도록 한다.
		*/
		void	InvalidateRect() { UpdateRect(&m_rcClip); }
		void	InvalidateRectScreen( LPRECT lpRect);
#else 
	inline void	InvalidateRect(); 
#endif


	virtual CControl	*OnControlFromPoint(POINT pt);
	virtual void	OnPaint(HDC hdc, LPRECT prcClip);
	virtual void	OnSize( int cx, int cy);
	virtual void	OnLButtonDblClk( POINT pt, WPARAM wParam){}
	virtual void	OnLButtonDown(POINT pt, WPARAM wParam) {}
	virtual void	OnLButtonUp(POINT pt, WPARAM wParam) {}
	virtual void	OnRButtonDown(POINT pt, WPARAM wParam) {}
	virtual void	OnRButtonUp(POINT pt, WPARAM wParam) {}
	virtual void	OnMouseLeave(POINT pt, WPARAM wParam) {}
	virtual	void	OnVScroll(WPARAM wParam) {}
	virtual void	OnHScroll(WPARAM wParam) {}
	virtual	BOOL	GetScrollInfoVert( int& nFull, int& nPage, int& nCur) { return FALSE;}
	virtual void	OnChildCreate(CControl *pChild) {}
	virtual void	OnMouseMove(POINT pt, WPARAM wParam) {}
	virtual void	OnMove(POINT ptWindow);
	virtual void	OnSetFocus() {}
	virtual void	OnKillFocus() {}
	virtual void	OnKeyDown(UINT nChar) {}
	virtual void	OnChar(UINT nChar) {}
	virtual void	OnImeChar(UINT nChar) {}
	virtual void	OnImeStartComposition() {}
	virtual void	OnImeComposition(LPARAM lParam) {}
	virtual void	OnImeEndComposition() {}
	virtual void	OnImeNotify(WPARAM wParam) {}
	virtual	void	OnMouseWheel(WPARAM wParam) {}
	virtual void	OnMessage( int nType, CControl* pFrom){ if( m_pctrParent) m_pctrParent->OnMessage( nType, pFrom);}
	virtual BOOL	IsEditor( void) { return FALSE;}

	virtual BOOL	OnDrop() { return FALSE;}



#ifdef	GAME
	/**
	 *  paint with dc 말 그대로 화면을 그리는데 dc와 같이 그린다는 뜻이다.
	 *  DC는 배경을 의미한다. 칼에서는 배경을 검은색 투명 비트맵으로 처리한다.
	 *  자세한 사항은 CDC를 참조하면 될듯.
	 * \date 2008-04-12
	 */
	void	PaintWithDC();
	virtual void	OnPaint();
	virtual void	OnViewportChange();
	virtual void	OnInitDevice();
	virtual void	OnDeleteDevice();
	virtual Control::CDC	*OnCreateDC();
	virtual	BOOL	WantPerFramePaint() { return FALSE;}
#endif

protected:
	void	Reset();
};

namespace Control
{
	/**
	 *	루트 클래스
     *  문맥의 최상위 컨트롤로 이 클래스를 통해 모든 메시지가 하위 컨트롤로 전달된다.
	 *	
	 * \date 2008-04-07
	 * \developer oen 
	 */
	class CRoot : public CControl {
	public:
		virtual void	OnMouseMove(POINT pt, WPARAM wParam);
		virtual void	OnLButtonDown(POINT pt, WPARAM wParam);
		virtual void	OnLButtonUp(POINT pt, WPARAM wParam);
		virtual void	OnRButtonDown(POINT pt, WPARAM wParam);
		virtual void	OnRButtonUp(POINT pt, WPARAM wParam);		
	};

	/**
     *  컨텍스트 문맥
     *  문맥 클래스는 모든 컨트롤의 인터페이스를 가지고 있다.
     *  문맥 클래스를 통해 모든 컨트롤들에게 메시지를 전해준다.
     *  루트를 가지고 있으면 이 루트를 통해 모든 컨트롤에 메시지 전송     
	 *	
	 * \date 2008-04-07
	 * \developer oen 
	 */
	class CContext {

	public:
		//	protected:
		static CRoot m_ctrRoot;
		static HWND	m_hWnd;
		static DWORD   m_dwProperty;
		static int   m_nState;
		static LANGUAGE m_nLanguage;
		static int m_bCaptureLocked;
		static CControl *m_pctrFocus;
		static CControl *m_pctrCapture;
		static CControl *m_pctrTrack;
#ifdef	GAME
#ifdef	OPENGL
		static SIZE	m_sizeViewport;
#else
		static LPDIRECT3DDEVICE9	m_pd3dDevice;
#endif
#endif
	public:

		static BOOL	Create(HWND hWnd);
		static void	Destroy();
		static CControl *GetRoot() { return &m_ctrRoot; }
		static HWND	GetHwnd() { return m_hWnd; }
		static LANGUAGE GetLanguage() { return m_nLanguage; }
		static void	SetFocus(CControl *pControl);
		static CControl *GetFocus();
		static CControl *GetCapture() { return m_pctrCapture; }
		static void LockCapture() {	m_bCaptureLocked = true; }
		static void UnlockCapture() { m_bCaptureLocked = false; }
		static void	SetCapture(CControl *pControl)
		{ 
			if (!m_bCaptureLocked)
				m_pctrCapture = pControl; 
		}
		static void	ReleaseCapture() { if (!m_bCaptureLocked) m_pctrCapture = 0; }
		static void	SetTrack(CControl *pControl) { m_pctrTrack = pControl; }
		static CControl	*ControlFromPoint(POINT pt) { return m_ctrRoot.OnControlFromPoint(pt); }


		static void	OnInputLangChange();
		static void	OnSetFocus();
		static void	OnKillFocus();
		static BOOL	OnKeyDown(UINT nChar) { if (!m_pctrFocus) return FALSE; m_pctrFocus->OnKeyDown(nChar); return TRUE;}
		static BOOL	OnChar(UINT nChar) 	{ if (!m_pctrFocus) return FALSE; m_pctrFocus->OnChar(nChar); return TRUE; }			
		static BOOL	OnImeChar(UINT nChar) 	{ if (!m_pctrFocus) return FALSE; m_pctrFocus->OnImeChar(nChar); return TRUE;}
		static BOOL	OnImeStartComposition();
		static BOOL	OnImeComposition(LPARAM lParam);
		static BOOL	OnImeEndComposition();
		static void 	OnImeNotify(WPARAM wParam);

		// static BOOL	OnMouseWheel(WPARAM wParam) { if (!m_pctrFocus) return FALSE; m_pctrFocus->OnMouseWheel(wParam); return TRUE; }
		static BOOL	OnMouseWheel( POINT pt, WPARAM wParam) {
			CControl *pControl = ControlFromPoint(pt); 
			if (!pControl || pControl == &m_ctrRoot) 
				return FALSE; 
			pControl->OnMouseWheel(wParam); 
			return TRUE;
		}

		static BOOL	OnLButtonDown(POINT pt, WPARAM wParam);
		static BOOL	OnLButtonUp(POINT pt, WPARAM wParam);
		static BOOL	OnRButtonDown(POINT pt, WPARAM wParam);
		static BOOL	OnRButtonUp(POINT pt, WPARAM wParam);
		static BOOL	OnMButtonDown(POINT pt, WPARAM wParam);
		static BOOL	OnMButtonUp(POINT pt, WPARAM wParam);
		static BOOL	OnMouseMove(POINT pt, WPARAM wParam);
		static BOOL OnLButtonDblClk( POINT pt, WPARAM wParam);
		static void OnSize( int cx, int cy);
#ifdef	GAME
		static void	OnPaint() { m_ctrRoot.OnPaint(); }
#else
		static void	OnPaint(HDC hdc, LPRECT prcClip) { m_ctrRoot.OnPaint(hdc, prcClip); }
#endif
#ifdef	OPENGL
		static void	OnViewportChange(SIZE size) { m_sizeViewport = size; m_ctrRoot.CControl::OnViewportChange(); }
#endif

		//	protected:
		static void	Destroy(CControl *pControl);
	};


#ifdef	GAME
#ifndef	OPENGL
	struct VERTEX { D3DXVECTOR4 p;   FLOAT tu, tv; };
	struct CARET_VERTEX { D3DXVECTOR4 p; DWORD color; };
#endif

	class CDC {
	public:
		CControl	*m_pControl;
		POINT	m_pt;
		SIZE	m_size;
		DWORD	m_xrgbColorKey;
		HBITMAP		m_hBitmap;      //@ 생성한 비트맵 핸들
		DWORD	*m_pBits;           //@ 생성한 비트맵 데이터 주소
		float	m_fSizeX;
		float	m_fSizeY;
		HBRUSH		m_hbr;
		RECT		m_rcCaret;
		DWORD		m_nCaretTick;
		COLORREF	m_nCaretColor;
#ifdef	OPENGL
		GLuint	m_nTexture;
		DWORD	m_agbrColor;
		float	m_fLeft;
		float	m_fTop;
		float	m_fRight;
		float	m_fBottom;
		float	m_fCaretLeft;
		float	m_fCaretTop;
		float	m_fCaretRight;
		float	m_fCaretBottom;
#else
		LPDIRECT3DTEXTURE9	m_pTexture;
		WORD	m_argbColor;
		VERTEX	m_vVertex[4];
		CARET_VERTEX m_vCaretVertex[4];
#endif


		CDC(); 
		~CDC() { Destroy(); }


		void	Create(CControl *pControl, POINT pt, SIZE size, DWORD nColor = 0, COLORREF nColorKey = RGB(0, 0, 0));
		void	Destroy();
		void	UpdateRect(LPRECT pRect);
		virtual void	OnPaint();

		virtual void	UpdateTexture(LPRECT pRect);
		void	OnViewportChange();
		void	OnMove(SIZE size);
		void	CreateCaret(COLORREF nColor, LPRECT pRect) 
		{ m_nCaretColor = nColor; m_rcCaret = *pRect; m_nCaretTick = GetTickCount(); OnViewportChange(); }
		void	DestoryCaret() { SetRectEmpty(&m_rcCaret); }

		void	OnInitDevice();
		void	OnDeleteDevice();
	};
#endif
}

inline void	CControl::SetCapture() { Control::CContext::SetCapture(this); }
inline void CControl::ReleaseCapture() { Control::CContext::ReleaseCapture(); }
inline CControl *CControl::GetCapture() { return Control::CContext::GetCapture(); }
// inline void	CControl::SetFocus() { Control::CContext::SetFocus(this); }
inline CControl	*CControl::GetFocus() { return Control::CContext::GetFocus(); }
inline void CControl::SetTrack() { Control::CContext::SetTrack(this); }
inline CControl	*CControl::ControlFromPoint(POINT pt) { return Control::CContext::ControlFromPoint(pt); }
#ifdef	GAME
inline void	CControl::UpdateRect(LPRECT pRect)
{
	if( m_pDC)
		m_pDC->UpdateRect(pRect);
	else if( m_pctrParent)
		m_pctrParent->UpdateRect( pRect);
}
#else
inline void CControl::UpdateRect(LPRECT pRect)
{
	::InvalidateRect(Control::CContext::m_hWnd, pRect, TRUE);
}

inline void	CControl::InvalidateRect()
{
	// 자기 자신의 클립 영역을 갱신!!!
	::InvalidateRect(Control::CContext::m_hWnd, &m_rcClip, TRUE);
}
#endif
