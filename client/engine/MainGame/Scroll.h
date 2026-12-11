#pragma once

// #include "../boost/smart_ptr.hpp"

#include "control.h"

class CTexture;

#ifdef GAME
#include "XMacro.h"
#endif

class CItemInfo
{
public:
	enum ITEMID {
		INVALIDITEMID = 0x7FFFFFFF,
	};

	int nIID;
	int nNum;
	WORD wIndex;
	BYTE byPrefix;
	BYTE byInfo;
	BYTE bySetGem;	// 각인
	BYTE byMaxEnd;	// 내구도 최대
	BYTE byCurEnd;	// 내구도 현재
	// 추가 능력치
	BYTE byXAttack;	// 공격력
	BYTE byXMagic;	// 마법 공격력
	BYTE byXDefense;// 방어력
	BYTE byXHit;	// 명중점수
	BYTE byXDodge;	// 공격속도

	BOOL IsWearItem();	// 입고있는지

	CItemInfo() { Reset(); }
	CItemInfo( const CItemInfo& r) { memcpy( this, &r, sizeof( CItemInfo));}

	void Reset() {
		nIID = INVALIDITEMID;
		wIndex = 0;
		byPrefix = 0;
		byInfo = 0;
		nNum = 0;
		bySetGem = 0;
		byMaxEnd = 0;
		byCurEnd = 0;
		byXAttack = 0;
		byXMagic = 0;
		byXDefense = 0;
		byXHit = 0;
		byXDodge = 0;
	};

	void PutOn();
	void PutOff();
	
	operator int () { return nIID;}
};


namespace CControlEx
{
	void BltBitmap( HDC hdc, HDC hdcMem, RECT& rRect, HBITMAP hBitmap, int nColorKey);

class CScroll :
	public CControl
{
public:
	CScroll(void);
	virtual ~CScroll(void);

	void OnPaint(HDC hdc, LPRECT prcClip);
	void Reset();
	void OnLButtonDown(POINT pt, WPARAM wParam);
	void OnMouseMove(POINT pt, WPARAM wParam);
	void OnLButtonUp(POINT pt, WPARAM wParam);

	BOOL UpdateScrollState();

private:
	UINT	m_nColorKey;
	int		m_nBar;
};

class CScrollFrame : public CControl
{
public:
	CScrollFrame (void);
	virtual ~CScrollFrame (void);

	void OnPaint(HDC hdc, LPRECT prcClip);
	void OnVScroll(WPARAM wParam);
	void OnMessage( int nType, CControl* pFrom) { if( m_pctrParent) m_pctrParent->OnMessage( nType, pFrom);}
	void VScroll(int dy);
	void Reset();

	BOOL Create( CControl *pctrParent, LPRECT prcWindow, int nStyle = 0);
	BOOL GetScrollInfoVert( int& nFull, int& nPage, int& nCur) {
		nFull = m_nFull;
		nPage = m_nPage;
		nCur = m_nScroll;

		if( nFull <= nPage)	{
			m_nScroll = 0;
			return FALSE;
		}
		return TRUE;
	}

public:
	int m_nCellHeight;
	int m_nPage;
	int m_nFull;
	int m_nScroll;

	CScroll	m_ctrlScroll;
};

class CListElementSimpleString // : public CListElement
{
public:
	enum { LINEHEIGHT = 12, MAXLEN = 255};

	CListElementSimpleString( LPCTSTR pString, int nColor) 
		: m_nColor( nColor)
		, m_bValidated( FALSE)
		, m_nLine( 0)
		, m_nWidth( 0) 
	{
		strncpy( m_vString, pString, MAXLEN);
		m_vString[ MAXLEN] = '\0';
	}

	void OnPaint( HDC hdc, LPRECT prcClip, int x, int y, bool sel);
	void Layout( HDC hdc, int nWidth);
	int GetHeight( void);

private:
	void OnPaintText( HDC, int, int, UINT, RECT* pClip);
	char m_vString[ MAXLEN + 1];
	int m_nColor;
	int m_nHeight;
	int m_nLine;
	int m_nWidth;
	BOOL m_bValidated;
};

class CListBox : public CControl
{
public:
	CListBox( void);
	~CListBox( void);

	virtual CControl	*OnControlFromPoint(POINT pt) {CControl* pRet = CControl::OnControlFromPoint( pt);if( m_bReadOnly && pRet == this)return NULL;return pRet;}

	void	OnPaint( HDC hdc, LPRECT prcClip);
	void	OnVScroll(WPARAM wParam);	
	void	OnLButtonDown(POINT pt, WPARAM wParam);
	void	PresetFont( HFONT hFont, int nFontHeight) {m_hFont = hFont;m_nFontHeight = nFontHeight;}
	void	PresetParent(CControl *pParent) { m_pParent = pParent;}
	void	Reset();
	void	VScroll( int dy);
	void	AddString( LPCTSTR pStr, int nColor) {m_list.push_back( CListElementSimpleString( pStr, nColor));if( -1 != m_nMaxElement) {if( int ( m_list.size() ) > m_nMaxElement)m_list.erase( m_list.begin());}}
	void	SetCurSel( int sel);

	int  GetCurSel() { return m_nCurSel;}
	BOOL GetScrollInfoVert( int& nFull, int& nPage, int& nCur);

private:
	typedef std::vector< CListElementSimpleString> t_list;

	t_list m_list;

	int	m_nScrollPos;
	int m_nCurSel;
	int m_nFontHeight;
	int m_nColor;
	
	HFONT m_hFont;

	CControl	*m_pParent;

public:
	BOOL m_bReadOnly;
	int m_nMaxElement;
};

#ifdef GAME

class CDragControl : public CControl
{
public:
	CDragControl() : m_pMacro( 0) {}

	BOOL Create();
	void OnPaint(HDC hdc, LPRECT prcClip);
	void SetMacro( DWORD dwMacro);
	void ClearMacro();
	void Reset() { ClearMacro();}
	virtual void Destroy() { Reset();}

#ifdef GAME
	virtual Control::CDC *OnCreateDC();
	void	OnPaint() {};
	void	Draw();
#endif

	KMacro::CMacroBase* m_pMacro;
};


class CToolTip : public CControl
{
public:
	CToolTip() : m_hFont( 0){} 

	enum {
		MAX_WIDTH = 128*3,
		MAX_HEIGHT = 128*3,
	};

	void SetTip( LPCTSTR pTipString);

	BOOL Create();
	void OnPaint(HDC hdc, LPRECT prcClip);

	void Reset();

	virtual void	Destroy() { Reset(); }
	virtual CControl *OnControlFromPoint(POINT pt) { return NULL;}

#ifdef	GAME
	virtual Control::CDC *OnCreateDC();
	void	OnPaint() {};
#endif

	void Draw();

	HFONT m_hFont;
	std::string m_szTip;
};

class CPositionRememberControl : public CControl
{
public:
	virtual ~CPositionRememberControl();

	void SavePosition();
	void SetPosition( LPCSTR pKey, int nDefaultX, int nDefaultY);
private:
	std::string m_szKey;
};

class CMovableControl : public CPositionRememberControl
{
public:
	CMovableControl() { m_ptFrom.x = -1; m_ptFrom.y = -1;}

	POINT m_ptFrom;

	void OnLButtonDown(POINT pt, WPARAM wParam);
	void OnLButtonUp(POINT pt, WPARAM wParam);
	void OnMouseMove(POINT pt, WPARAM wParam);

	BOOL Create();

	virtual CControl* OnControlFromPoint(POINT pt) { if( PtInRect( &m_rcClip, pt)) return this; return 0;}
	virtual void	OnSize( int cx, int cy);

#ifdef	GAME
	virtual Control::CDC	*OnCreateDC();
	void	OnPaint()  { PaintWithDC();}
#endif

	RECT m_rcInfo;
};

class CProgress : public CControl
{
public:
	
	enum STYLE { 
		LINEAR,
		POINT,
	};

	enum BRUSH { 
		SOLID,
		HPIMG,
		MPIMG,
		XPIMG,
	};

	CProgress() 
		: m_fProgress( 0.0f)
		, m_nColor( 0)
		, m_hBrush( 0)
		, m_nBrush( SOLID)
		, m_nProgressStyle( LINEAR) {}

	virtual ~CProgress();

	void SetProgress( float f);
	void OnPaint(HDC hdc, LPRECT prcClip);
	
	virtual void	Destroy() { Reset(); }
	
private:
	BOOL ValidateBrush();
	void Reset();

protected:
	HBRUSH		m_hBrush;

public:
	float m_fProgress;
	COLORREF	m_nColor;
	
	int m_nBrush;
	int m_nProgressStyle;

	std::string	m_szText;
};

enum LAYOUT_DEFINE
{
	LAYOUT_BAR_WIDTH = 120,
	LAYOUT_BAR_HEIGHT = 7,
	LAYOUT_BORDER = 3,
	LAYOUT_FONTHEIGHT = 12,
	LAYOUT_ICON_SIZE = 32,
};

class CStatus : public CMovableControl
{
public:
	enum 
	{
		COMPASS_X = 176,		// 58.0f
		COMPASS_Y = 26,			// 26.0f 
	};

	CStatus();
	virtual ~CStatus();

	void SetStatus( float fHP, float fMP, float fXP);

	void	Create();

	virtual void	Destroy() { Reset(); }

private:
	virtual void	OnPaint(HDC hdc, LPRECT prcClip);

#ifdef GAME
	virtual void	OnPaint();
#endif

	void	OnMouseLeave(POINT pt, WPARAM wParam);
	void	OnMouseMove(POINT pt, WPARAM wParam);

	void Reset();

protected:
	CProgress* m_pProgressHP;
	CProgress* m_pProgressMP;
	CProgress* m_pProgressXPMain;
	CProgress* m_pProgressXPSub;

	CTexture*	m_pCompasTexture;
};

class CDestInfo : public CMovableControl
{
public:

	CDestInfo();
	
	virtual ~CDestInfo();
	virtual void	Destroy() { Reset(); }
	void Create();
	void OnPaint(HDC hdc, LPRECT prcClip);
	void SetInfo( float fHP, LPCSTR pName, BYTE byKind);

protected:

	void Reset();

	int m_nHP;
	int m_nLevel;
	int m_nColor;
	BYTE m_byKind;
	std::string m_szName;
	CProgress* m_pProgressHP;
	HFONT m_hFont;
};

class CButton : public CControl
{
public:
	CButton() : m_nImageID( 0) {}
	void Create( CControl* pctrParent, int x, int y, LPCTSTR pName, int nImage);

	void OnLButtonDown( POINT pt, WPARAM wParam);
	void OnLButtonUp( POINT pt, WPARAM wParam);
	void OnPaint(HDC hdc, LPRECT prcClip);
	
	std::string m_szName;

private:
	int m_nImageID;
};

class CSlot : public CControl
{
public:
	enum CLASS { 
		UNKNOWN,
		WEAR_INVENTORY,
		INVENTORY,
		QUICKSLOT,
		QUICKSLOT_SEL,
		MAINBAR,
		SKILL_BALDONG,
		SKILL_JUKYONG,
		SKILL_HANGDONG,
		TRASH,
		STORE,
		STOREBUY,
		STORESELL,
		TRADE_UPLOAD,
		TRADE_PARTNERSLOT,
		TRADE_MYSLOT,
	};

	enum COLORKEY {
		ITEMCOLORKEY = RGB( 15, 15, 15),
	};

	CSlot()
		: m_pMacro( NULL)
		, m_nClass(UNKNOWN)
		, m_nID( -1)
		, m_nSelCount( 0)
		, m_nItemID( CItemInfo::INVALIDITEMID)
		, m_nSelMax( 0){}

	virtual ~CSlot();

	void Create( CControl* pctrParent, int x, int y, int nClass, int nID);
	void SetMacro( DWORD dwKey);
	void SetMacro( BYTE byClass, DWORD dwIndex);
	void SetInfo( CItemInfo& rInfo) { m_nItemID = rInfo.nIID;}
	void OnLButtonDown(POINT pt, WPARAM wParam);
	void OnLButtonUp(POINT pt, WPARAM wParam);
	void OnRButtonDown(POINT pt, WPARAM wParam);
	void OnRButtonUp(POINT pt, WPARAM wParam);
	void OnMouseLeave(POINT pt, WPARAM wParam);
	void OnMouseMove(POINT pt, WPARAM wParam);
	void OnLButtonDblClk( POINT pt, WPARAM wParam);
	void OnPaint(HDC hdc, LPRECT prcClip);
	void OnPaint();
	void SetSelectCount( int nSel);
	void ClearMacro();
	void OnPutOnOff();
	void OnBuy();
	void OnSell();
	void Run();
	void OnUseItem();

	int	 GetSelectCount() { return m_nSelCount;}
	
	DWORD GetMacro( void ) { if( m_pMacro) return m_pMacro->m_dwKey; return 0;}

	BOOL OnDrop();
	BOOL IsStore( int nClass) { return ( nClass == STORE || nClass == STOREBUY || nClass == STORESELL);}
	BOOL WantPerFramePaint() { return TRUE;}

	KMacro::CMacroBase *m_pMacro;

	class CDrag
	{
	public:
		CSlot* m_pFromSlot;
	};

	int m_nClass;
	int m_nID;
	int	m_nSelCount;
	int m_nSelMax;
	int m_nItemID;

	static CDrag m_sDragInfo;
	POINT m_pt;
	
	KControlDecorator::CBitmap m_bg;
};

class CQuickSlot : public CMovableControl
{
public:
	enum {
		SLOT_COUNT = 10,
		PAGE_COUNT = 10,
		SMALL_FONT_HEIGHT = 11,
	};

	CQuickSlot();
	virtual ~CQuickSlot();
	virtual void	Destroy() { Reset(); }
	
	void Create();
	void OnPaint(HDC hdc, LPRECT prcClip);
	void OnLButtonDown(POINT pt, WPARAM wParam);
	void OnMessage( int nType, CControl* pFrom);
	void OnChangePage( int nPage);
	void Run( int index);
	void Validate( void);

	CControl* OnControlFromPoint(POINT pt) {return CControl::OnControlFromPoint( pt);}
	CSlot m_SelSlot;

private:
	void LoadTable();
	void SaveTable();
	void UpdateSlotData( BOOL bToTable);

protected:
	
	CSlot m_vSlot[ SLOT_COUNT];

	void Reset();

	HFONT	m_hFont;
	HFONT	m_hFontSmall;
	CButton m_ctrlLeftButton;
	CButton m_ctrlRightButton;
	int		m_nPage;
	DWORD	m_dwSelSlotKey;

	class CQuick {
	public:
		CQuick()
			: m_dwMacroKey( 0)
			, m_nItemID( CItemInfo::INVALIDITEMID) {}

		void Clear() {
			m_dwMacroKey = 0;
			m_nItemID = CItemInfo::INVALIDITEMID;
		}

		DWORD m_dwMacroKey;
		int m_nItemID;
	};

	CQuick m_vTable[ PAGE_COUNT][SLOT_COUNT];
};

class CMainBar: public CMovableControl
{
public:

	enum { SLOT_COUNT = 6};

	CMainBar();
	void	Create();

	void OnPaint(HDC hdc, LPRECT prcClip);
	void OnLButtonDown(POINT pt, WPARAM wParam);

	CControl* OnControlFromPoint(POINT pt) { return CControl::OnControlFromPoint( pt);}

protected:
	CSlot m_vSlot[ SLOT_COUNT];
};

class CTab: public CControl
{
public:
	CTab(void)		{ Reset();}
	virtual ~CTab() { Reset();}

	typedef std::pair< std::string, CControl*> t_page;
	typedef std::vector< t_page> t_vPages;
	t_vPages m_vPages;

	void AddPage( CControl* pControl, LPCTSTR pName){ m_vPages.push_back( t_page( pName, pControl));}
	void OnPaint( HDC hdc, LPRECT prcClip);
};

}

#endif