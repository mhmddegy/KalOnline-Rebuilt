#pragma once

#include "control.h"

class	CTexture;
class   CHyperView;

#ifdef GAME
#include "XMacro.h"
#endif

#define KW_BORDER 3
#define ANGERHEIGHT 15

class CItemInfo
{
public:
	enum ITEMID {
		INVALIDITEMID = 0x7FFFFFFF,
	};

	int nIID;
	WORD wIndex;
	BYTE byPrefix;
	int nNum;

	BYTE byMaxEnd;	// 내구도 최대
	BYTE byCurEnd;	// 내구도 현재
	BYTE bySetGem;  // 각인

	// 추가 능력치
	BYTE byXAttack;	// 공격력
	BYTE byXMagic;	// 마법 공격력
	BYTE byXDefense;// 방어력
	BYTE byXHit;	// 명중점수
	BYTE byXDodge;	// 공격속도	

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
	DWORD wInfo;
#else
	BYTE byInfo;
#endif 

	BYTE byProtectNum;	                // 연마제 사용 횟수

	BYTE byWeaponLevel;                 // 무기 업그레이드 등급(무기만 적용)
	BYTE byCorrectionAddNum;            // 보정석 사용 개수



    // 입고있는지
	BOOL IsWearItem();




	CItemInfo() { Reset(); }
	CItemInfo( const CItemInfo& r) { memcpy( this, &r, sizeof( CItemInfo));}

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
	void Reset() {
		nIID = INVALIDITEMID;
		wIndex = 0;
		byPrefix = 0;
		wInfo = 0;
		nNum = 0;
		bySetGem = 0;
		byMaxEnd = 0;
		byCurEnd = 0;
		byXAttack = 0;
		byXMagic = 0;
		byXDefense = 0;
		byXHit = 0;
		byXDodge = 0;
		byProtectNum = 0;
		byWeaponLevel = 0;
		byCorrectionAddNum = 0;
	};
#else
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
		byProtectNum = 0;
		byWeaponLevel = 0;
		byCorrectionAddNum = 0;
	};
#endif 



	void PutOn();
	void PutOff();	

	operator int () { return nIID;}
};

class KControlDecorator
{
public:
	KControlDecorator();
	virtual ~KControlDecorator();
	static void EnsureInitialized();

	enum
	{
		FONTHEIGHT		= 12,
		SMALLFONTHEIGHT = 10,
		EVENTFONTHEIGHT	= 16,
	};

	enum RES_COLOR
	{
		EDGE0COLOR = RGB( 197,	148,	92),
		EDGE1COLOR = RGB( 118,	74,		42),
		EDGE2COLOR = RGB( 41,	14,		3),
		EDGE3COLOR = RGB( 120,	100,	60),
	};

	enum RES_INDEX
	{
		RES_TITLE_LEFT = 0,
		RES_TITLE_CENTER = 1,
		RES_TITLE_RIGHT = 2,

		RES_BUTTON_LEFT = 3,
		RES_BUTTON_CENTER = 4,
		RES_BUTTON_RIGHT = 5,

		RES_SCROLL_TAB = 6,

		RES_ARROW_UP = 7,
		RES_ARROW_DOWN = 8,
		RES_ARROW_LEFT = 9,
		RES_ARROW_RIGHT = 10,

		RES_STATUS_LEFT = 11,
		RES_STATUS_RIGHT = 12,

		RES_DESTINFO_LEFT  = 13,
		RES_DESTINFO_RIGHT  = 14,

		RES_QUICKSLOT_TOP  = 15,
		RES_QUICKSLOT_BOTTOM  = 16,

		RES_MAINBAR_LEFT = 17,
		RES_MAINBAR_RIGHT = 18,

		RES_HPBAR_L = 19,
		RES_HPBAR_C = 20,
		RES_HPBAR_R = 21,

		RES_MPBAR_L = 22,
		RES_MPBAR_C = 23,
		RES_MPBAR_R = 24,

		RES_XPBAR_L = 25,
		RES_XPBAR_C = 26,
		RES_XPBAR_R = 27,

		RES_DECOBAR_L = 28,
		RES_DECOBAR_C = 29,
		RES_DECOBAR_R = 30,

		RES_ENCHANTBAR_L = 31,
		RES_ENCHANTBAR_C = 32,
		RES_ENCHANTBAR_R = 33,

		RES_ANGER_L = 34,
		RES_ANGER_R = 35,
		RES_ANGER_C = 36,

		// 이건 DEF_UI_RENEWALL_081016 버전 부터 사용하지 않는다. 추후에 정리 하자
		RES_RILESKILLBAR_R = 37,

		RES_LOCK = 38,
		RES_UNLOCK = 39,

		RES_LUCKYBAG_L = 40,
		RES_LUCKYBAG_C = 41,
		RES_LUCKYBAG_R = 42,

		RES_LUCKYBAGS_L = 43,
		RES_LUCKYBAGS_C = 44,
		RES_LUCKYBAGS_R = 45,

		RES_VIOLETBAR_L = 46,
		RES_VIOLETBAR_C = 47,
		RES_VIOLETBAR_R = 48,

		RES_ORANGEBAR_L = 49,
		RES_ORANGEBAR_C = 50,
		RES_ORANGEBAR_R = 51,


		RES_GAMEUI			= 124,
		RES_D0				= 125,
		RES_GAE				= 126,
		RES_GUL             = 127,
		RES_YUTT			= 128,
		RES_MO				= 129,	
		RES_BASE			= 130,

		RES_RED_MINUS		= 131,
		RES_BLUE_MINUS		= 132,
		RES_UI_BK_2			= 133,



		RES_COUNT
	};

	enum KDF
	{
		KDF_LEFT	= 1<<0,
		KDF_TOP		= 1<<1,
		KDF_RIGHT	= 1<<2,
		KDF_BOTTOM	= 1<<3,
		KDF_LTRB	= KDF_LEFT | KDF_TOP | KDF_RIGHT | KDF_BOTTOM,
	};

	static BOOL Clipping( int &v0, int &v1, int vMin, int vMax);

	static void DrawEdge( HDC hDC, LPRECT pRect, LPRECT pRectClip, BOOL bSingle = FALSE, BYTE byColorType = 0);
	static void DrawFrame( HDC hDC, LPRECT pRect, LPRECT pClip, DWORD dwFlag = KDF_LTRB);
	static void DrawVLine( HDC hDC, int y0, int y1, int x, LPRECT pClip, BOOL bSingle = FALSE);
	static void DrawHLine( HDC hDC, int x0, int x1, int y, LPRECT pClip, BOOL bSingle = FALSE);

	static void DrawButtonPattern( HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey);
	static void DrawTitlePattern( HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey);
	static void DrawHPBarPattern( HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey);
	static void DrawMPBarPattern( HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey);
	static void DrawXPBarPattern( HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey);
	static void DrawEnchantBarPattern( HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey);
	static void DrawLuckyBagBarPattern( HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey);
	static void DrawSilverLuckyBagBarPattern( HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey);
	static void DrawEnchantVioletBarPattern(HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey);	// sea 2006-01-18 점령전 2차 패치 
	static void DrawEnchantOrangeBarPattern(HDC hDest, LPRECT pRect, LPRECT pClip, int nColorKey);	// sea 20060628

	static void DrawPatternBitmapH( HDC hDest, int vPattern[], LPRECT pDestRect, LPRECT pClip, int nColorKey);
	static void DrawBitmap( HDC hDest, HBITMAP hBitmap, LPRECT pRect, LPRECT pClip, int nColorKey);
	static void DrawBitmap( HDC hDest, int x, int y, int nImageIndex, LPRECT pClip, int nColorKey = -1); 
	static void DrawBitmap_StretchBlt( HDC hDest, HBITMAP hBitmap, LPRECT pRect, LPRECT pClip, int nColorKey = -1, int nZoom=1); 




	static int GetTitleHeight();
	static int GetScrollWidth();
	static int GetButtonHeight();
	static HBITMAP GetBitmap( int nResIndex);
	static SIZE GetSize( int nResIndex);

	static HPEN	m_hEdge0;
	static HPEN	m_hEdge1;
	static HPEN	m_hEdge2;
	static HPEN	m_hEdge3;

	static HFONT m_hFont;
	static HFONT m_hFont10;
	static HFONT m_hEventFont;
	static bool m_bInitialized;

	class CBitmap
	{
	public:
		CBitmap()
			: m_hBitmap( 0)
		{ 
			m_size.cx = 0;
			m_size.cy = 0;
		}

		void Reset() { DeleteObject( m_hBitmap); m_hBitmap = 0;}
		~CBitmap() 
		{ 
			Reset();
		}	

		void Load( LPCTSTR lpBitmapName
			);

		HBITMAP GetBitmap() { return m_hBitmap;}
		SIZE GetSize() { return m_size;}

	private:
		HBITMAP m_hBitmap;
		SIZE	m_size;
	};

private:
	static CBitmap m_vBitmap[ RES_COUNT];
};


typedef struct SlotEffect_Texture
{
	CTexture* m_pTexture;
} t_SlotEffect_Texture;

class CSlotEffect
{
public:	
	enum
	{
		EFF_FRAME		= 6,
		EFF_SIZE		= 32,
		EFF_IMGTOTALSIZE = 192
	};

	enum EFF_INDEX
	{
		EFF_SLOT_00 = 0,
		EFF_COUNT
	};

	CSlotEffect();
	~CSlotEffect();
	void Init();
	void Free();
	CTexture* GetSlotEffTexture( int nIndex);

private:
	t_SlotEffect_Texture	m_pEffTexture[ EFF_COUNT];
};

extern CSlotEffect g_SlotEffect;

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
		void SetScrollBlt( BOOL bBlt);


	private:
		UINT	m_nColorKey;
		int		m_nBar;
		BOOL	m_bScrollBlt;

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
		int m_nCellHeight;  //@ 하나의 쉘 픽쉘 사이즈 ( 스크롤되는 단위 )
		int m_nPage;        //@ 페이지와 연동시 페이지 개수
		int m_nFull;        //@ 전체 쉘 개수
		int m_nScroll;      //@ 스크롤 수?

		CScroll	m_ctrlScroll;
	};

	class CListElementSimpleString // : public CListElement
	{
	public:
		enum { LINEHEIGHT = 12, MAXLEN = 255};

		// bMark 마크 위치 플래그를 만들어야 하나.. 귀차..
		CListElementSimpleString( LPCTSTR pString, int nColor, bool bMark = false );
		~CListElementSimpleString();

		void OnPaint( HDC hdc, LPRECT prcClip, int x, int y, bool sel);

		void OnPaint();

		void Layout( HDC hdc, int nWidth);
		int GetHeight( void);
		char* GetText() { return m_vString;}
		int GetColor() { return m_nColor;}


	private:
		void OnPaintText( HDC, int, int, UINT, RECT* pClip);

		char m_vString[ MAXLEN + 1];
		int	m_vDxWidth[MAXLEN];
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

		//virtual CControl	*OnControlFromPoint(POINT pt) {CControl* pRet = CControl::OnControlFromPoint( pt);if( m_bReadOnly && pRet == this)return NULL;return pRet;}
		virtual void	OnMouseWheel(WPARAM wParam);
		void	OnPaint( HDC hdc, LPRECT prcClip);


		void	OnVScroll(WPARAM wParam);
		void	OnLButtonDown(POINT pt, WPARAM wParam);
		void	OnLButtonUp(POINT pt, WPARAM wParam);
		void	OnLButtonDblClk( POINT pt, WPARAM wParam);
		void	PresetFont( HFONT hFont, int nFontHeight) {m_hFont = hFont;m_nFontHeight = nFontHeight;}
		void	PresetParent(CControl *pParent) { m_pParent = pParent;}
		void	Reset();
		void	VScroll( int dy);

        void	AddString( LPCTSTR pStr, int nColor, bool bMark = false );
		void	AllClear();
		void	SetCurSel( int sel);
		void	Clear() { m_list.clear(); m_nCurSel = -1;}
		void	SetScrollPos( int nScrollPos) { m_nScrollPos = nScrollPos; }
		int 	GetScrollPos() { return m_nScrollPos; }

		LPCTSTR	GetSelText() {
			unsigned int index = ( unsigned int) m_nCurSel;
			if( index < 0 || index >= m_list.size())
				return NULL;
			return m_list[ index].GetText();
		}

		int  GetCurSel() { return m_nCurSel;}
		int	 GetSize() { return m_list.size();}
		BOOL GetScrollInfoVert( int& nFull, int& nPage, int& nCur);
		void SetCurser_Bottom();


	private:
		typedef std::vector< CListElementSimpleString> t_list;

		t_list	m_list;
		int		m_nScrollPos;
		int		m_nCurSel;
		int		m_nFontHeight;
		int		m_nColor;
		HFONT	m_hFont;
		CControl	*m_pParent;
	public:
		BOOL m_bReadOnly;
		int m_nMaxElement;
		BOOL m_bNoScroll;
		BOOL m_bNoFrame;
		BOOL m_bySetCurser;



	};

	/*
	******************************************************************

	클  래  스  명 : CPositionRememberControl

	설          명 : 이전 포지션(위치) 기억 창

	******************************************************************
	*/
	class CPositionRememberControl : public CControl
	{
	public:
		virtual ~CPositionRememberControl();

		void SavePosition();
		void SetPosition( LPCSTR pKey, int nDefaultX, int nDefaultY);
	private:
		std::string m_szKey;
	};

	/*
	******************************************************************

	클  래  스  명 : CMovableControl

	설          명 : 움직임 가능한 창!!!

	******************************************************************
	*/
	class CMovableControl : public CPositionRememberControl
	{
	public:
		CMovableControl() { m_ptFrom.x = -1; m_ptFrom.y = -1; m_dwBackgroundColor = 0x80000000;}

		POINT m_ptFrom;

		virtual void OnLButtonDown(POINT pt, WPARAM wParam);
		virtual void OnLButtonUp(POINT pt, WPARAM wParam);
		virtual void OnMouseMove(POINT pt, WPARAM wParam);

		BOOL Create();

		virtual CControl* OnControlFromPoint(POINT pt) { if( PtInRect( &m_rcClip, pt)) return this; return 0;}
		virtual void	OnSize( int cx, int cy);

#ifdef	GAME
		virtual Control::CDC	*OnCreateDC();
		void	OnPaint()  { PaintWithDC();}
#endif

		RECT m_rcInfo;      //@ 윈도우 영역 정보 ( 0, 0 )부터 시작

		DWORD m_dwBackgroundColor;
	};

	class CProgress : public CControl
	{
	public:

		enum STYLE { 
			LINEAR,
			POINTS,
		};

		enum BRUSH { 
			SOLID,
			HPIMG,
			MPIMG,
			XPIMG,
			ENCHANTIMG,
			LUCKYBAG,
			SILVERLUCKYBAG,
			VIOLET,
			ORANGE,
		};

		CProgress() 
			: m_fProgress( 0.0f)
			, m_nColor( 0)
			, m_hBrush( 0)
			, m_nBrush( SOLID)
			, m_nProgressStyle( LINEAR) {
				m_szText = "";
			}

			virtual ~CProgress();

			void SetProgress( float f) { 
				m_fProgress = f;
				InvalidateRect();
			}

			/**
			*  현재 프로그래스바 정도를 출력
			* \return 프로그래스바 정도
			*/
			float GetProgress() { return m_fProgress; }

			void OnPaint(HDC hdc, LPRECT prcClip);
			void OnMouseMove(POINT pt, WPARAM wParam);
			void OnMouseLeave(POINT pt, WPARAM wParam);
			void SetTip( LPCTSTR pStr);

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

	class CButton : public CControl
	{
	public:
		CButton() : m_nImageID( 0), m_nColorKey( 0)
		{}
		void Create( CControl* pctrParent, int x, int y, LPCTSTR pName, int nImage
			);

		void OnLButtonDown( POINT pt, WPARAM wParam);
		void OnLButtonUp( POINT pt, WPARAM wParam);
		void OnMouseMove(POINT pt, WPARAM wParam);
		void OnPaint(HDC hdc, LPRECT prcClip);


		void SetTip( char* szTip);

		std::string m_szName;
		std::string m_szTip;
		DWORD	m_nColorKey; 

	private:
		int m_nImageID;
	};

	/*
	*************************************************************

	클  래  스  명 : CSlot

	설          명 : CControl(기본적인 창클래스)를 상속받아 구현

	*************************************************************
	*/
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
			SKILL_SHINSU,
			TRASH,
			STORE,
			STOREBUY,
			STORESELL,
			TRADE_UPLOAD,
			TRADE_PARTNERSLOT,
			TRADE_MYSLOT,
			STOREHOUSE_DOWN,
			STOREHOUSE_UP,
			BAZAA_MYSLOT,
			BAZAA_SELL,
			SKILL_BUFF,
			TIPSYSTEM,
			ITEM_MIXING,			// sea 2006-02-28 조합 시스템 클래스 특성 추가 
		};

		enum COLORKEY {
			ITEMCOLORKEY = RGB( 15, 15, 15),
		};

		CSlot()
			: m_pMacro( NULL)
			, m_nClass(UNKNOWN)
			, m_nID( -1)
			, m_nSelCount( 0)
			, m_nSelWear( 0)
			, m_nSelPrice( 0)
			, m_nItemID( CItemInfo::INVALIDITEMID)
			, m_nSelMax( 0)
			, m_nSlotEffect_Time( 0)
			, m_nSlotEffect_Count( 0)
			, m_bReady( 0)
			, m_fPutOnItemTime( 0) 
		{
		}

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
		void SetSelectWear( int nSel);
		void SetSelectPrice( int nSel);
		void ClearMacro();
		void OnPutOnOff();
		void OnBuy();
		void OnSell();
		void Run();
		void OnUseItem();
		void OnSetDelayTiem_AllUseItem( KMacro::CItem* pItem);

		int	 GetSelectCount() { return m_nSelCount;}
		int	 GetSelectPrice() { return m_nSelPrice;}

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
		int m_nSelCount;
		int	m_nSelWear;
		int m_nSelPrice;
		int m_nSelMax;
		int m_nItemID;
		int m_nSlotEffect_Time;
		int m_nSlotEffect_Count;
		BOOL m_bReady;

		float m_fPutOnItemTime;


		static CDrag m_sDragInfo;
		POINT m_pt;

		KControlDecorator::CBitmap m_bg;

	};

	class CDragControl : public CControl
	{
	public:
		CDragControl() : m_pMacro( 0), m_nIID( 0) {}

		BOOL Create();
		void OnPaint(HDC hdc, LPRECT prcClip);
		void SetMacro( DWORD dwMacro);
		void ClearMacro();
		void Reset() { ClearMacro();}
		void SetIID( int nIID);
		virtual void Destroy() { Reset();}

#ifdef GAME
		virtual Control::CDC *OnCreateDC();
		void	OnPaint() {};
		void	Draw();
#endif

		KMacro::CMacroBase* m_pMacro;
		int  m_nIID;
	};


	class CTab: public CMovableControl
	{
	public:
		enum
		{ 
			BUTTON_HEIGHT = 20,
			BUTTON_BORDER = 1,
			BUTTON_OFFSET = 5,
			BORDER = 2,
		};

	public:
		CTab();
		virtual ~CTab();

		typedef std::pair< std::string, CControl*> t_page;
		typedef std::vector< t_page> t_vPages;
		t_vPages m_vPages;


		virtual void OnLButtonDown( POINT pt, WPARAM wParam);

		virtual CControl *OnControlFromPoint(POINT pt);
		virtual void Create( CControl* pControl, int x, int y, int client_width, int client_height, int nStyle = 0)
		{
			RECT rc = { x, y, x + client_width + BORDER * 2, y + client_height + BORDER * 2 + m_nButtonHeight };
			CControl::Create( pControl, &rc, nStyle);
		}

		void AddPage( CControl* pControl, LPCTSTR pName, int nStyle = 0, int nGapHeight = 0, LPCTSTR pTexNormal = NULL, LPCTSTR pTexCheck = NULL );
		void AddPageEX( CControl* pControl, LPCTSTR pName, int nStyle = 0, int nGapHeight = 0, LPCTSTR pTexNormal = NULL, LPCTSTR pTexCheck = NULL );
		void DeletePage(){ m_vPages.clear(); Reset(); }
		void SelectPage( int index);
		int  GetPage(){return m_nSelPage;}
		void SetButtonWidth( int nWidth){m_nButtonWidth = nWidth;}
		BOOL WantPerFramePaint() { return FALSE;}
		void OnPaint( HDC hdc, LPRECT prcClip);


	private:
		void _RenderButton( RECT rcButton );
		void DrawButton( HDC hdc, LPRECT prcDest, LPCTSTR pName);

		int m_nSelPage;
		int m_nButtonWidth;
		int m_nButtonHeight;

	};
}