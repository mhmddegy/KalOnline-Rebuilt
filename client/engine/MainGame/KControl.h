#pragma once

#include"CControlEx.h"
#include"CControlEX.h"
#include"hyperview.h"
#include"Editor.h"

class CGameTarget;



/*
******************************************************************

클  래  스  명 : CToolTip

설          명 : 게임화면에서 툴팁(마우스 타켓 도움말) UI클래스

******************************************************************
*/
class CToolTip : public CControl
{
public:
	CToolTip();
	~CToolTip();

	enum {
		MAX_WIDTH = 128*3,
		MAX_HEIGHT = 128*4,
	};

	void SetTip( LPCTSTR pTipString);

	BOOL Create();
	void OnPaint(HDC hdc, LPRECT prcClip);

	void Reset();

	virtual void	Destroy();
	virtual CControl *OnControlFromPoint(POINT pt) { return NULL;}

#ifdef	GAME
	virtual Control::CDC *OnCreateDC();
	void	OnPaint() {};
#endif

	void Draw();

	HFONT m_hFont;
	std::string m_szTip;

private:

};

/*
******************************************************************

클  래  스  명 : CStatus

설          명 : mp,hp,경험치,나침반 UI클래스

******************************************************************
*/

class CStatus : public CControlEx::CMovableControl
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
	CControlEx::CProgress* m_pProgressHP;
	CControlEx::CProgress* m_pProgressMP;
	CControlEx::CProgress* m_pProgressXPMain;
	CControlEx::CProgress* m_pProgressXPSub;
	std::string m_strHP;
	std::string m_strMP;
	std::string m_strEXP;  

	CTexture*	m_pCompasTexture; // 나침판

	HFONT m_hFont;
};


/*
******************************************************************

클  래  스  명 : CStatusEx

설          명 : UI 가 리뉴얼 되면서 경험치와 단무지가 따로 분리되었다

******************************************************************
*/


/*
******************************************************************

클  래  스  명 : CAnger

설          명 : 분노 UI 클래스(둔갑술을 사용하기 위한 게이지)

******************************************************************
*/
class CAnger 
    : public CControlEx::CMovableControl
{
public:
	CAnger();
	virtual ~CAnger();

	void Create();

    /// 현재 분노 퍼센티지를 출력한다.
	void SetAnger( float fXP);

	virtual void	Destroy() { Reset(); }

	void OnSize(int width, int height) override;

private:
	virtual void	OnPaint(HDC hdc, LPRECT prcClip);
#ifdef GAME
	virtual void	OnPaint();
#endif
	void	DrawNumber( HDC hdc, RECT rc);

	void	OnMouseLeave(POINT pt, WPARAM wParam);
	void	OnMouseMove(POINT pt, WPARAM wParam);

	void Reset();

protected:
	CControlEx::CProgress* m_pProgressXP;

	HFONT m_hFont;
};

/*
******************************************************************

클  래  스  명 : CDestInfo

설          명 : 타켓 정보 클래스

******************************************************************
*/

class CDestInfo : public CControlEx::CMovableControl
{
public:

	CDestInfo();

	virtual ~CDestInfo();
	virtual void	Destroy() { Reset(); }
	void Create();
	void OnPaint(HDC hdc, LPRECT prcClip);

	CGameTarget* GetTarget() { return m_pDest; }

#ifdef GAME
	virtual void	OnPaint();
#endif
	/**
	*  게임내에서 마우스 왼쪽 버튼으로 캐릭터들 클릭시 정보 출력
	* \param fHP 표시물체의 체력
	* \param pName 표시물체 이름
	* \param byKind 표시물체 종류
	* \param nIID 표시물체 id
	* \param dwColor 표시물체 색상
	* \param pTarget 표시타켓 
	*/
	void SetInfo( float fHP, LPCSTR pName, BYTE byKind, int nIID, DWORD dwColor=RGB(255,255,255), CGameTarget* pTarget=NULL);

protected:

	void Reset();

	int m_nHP;
	int m_nLevel;
	int m_nColor;
	int m_nIID;
	BYTE m_byKind;
	std::string m_szName;
	CControlEx::CProgress* m_pProgressHP;
	HFONT m_hFont;
	CGameTarget* m_pDest;
};
/*
******************************************************************

클  래  스  명 : CQuickSlot

설          명 : 퀵슬롯 창

******************************************************************
*/
class CQuickSlot 
//#ifndef DEF_UI_RENEWALL_081016
    : public CControlEx::CMovableControl
// #else
//     : public CMainBarResolutionNotify
// #endif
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

    // 생성 함수
	void Create();
    // 출력 함수(테스트용, debug용)
	void OnPaint(HDC hdc, LPRECT prcClip);
#ifdef GAME
    // 출력 함수(게임용)
	virtual void	OnPaint();
#endif
    // 마우스 다운 함수
	void OnLButtonDown(POINT pt, WPARAM wParam);
    // 윈도우 메시지 처리 함수
	void OnMessage( int nType, CControl* pFrom);
    // 페이지 변경 함수(페이지가 10개가 있으므로 필요)
	void OnChangePage( int nPage);
    // 슬롯 실행 함수
	void Run( int index);
	void Validate( void);
    // 테이블을 서버로 저장하는 함수
	void SaveTable_ToServer();
    // 서버로부터 테이블을 읽어오는 함수
	char* LoadTable_ToServer( char* p);
	void ValidateSkill( int page, int slot);

    // 현재 좌표로 부터 컨트롤을 얻는 함수
	CControl* OnControlFromPoint(POINT pt) {return CControl::OnControlFromPoint( pt);}
    // 퀵슬롯에서 가장 최상에 선택된 슬롯
	CControlEx::CSlot m_SelSlot;


private:
	void LoadTable();
	void SaveTable();
	void UpdateSlotData( BOOL bToTable);

protected:

	CControlEx::CSlot m_vSlot[ SLOT_COUNT];

	void Reset();

	HFONT	m_hFont;
	HFONT	m_hFontSmall;
	CControlEx::CButton m_ctrlLeftButton;
	CControlEx::CButton m_ctrlRightButton;
	int		m_nPage;
	DWORD	m_dwSelSlotKey;

    /*
    *****************************************************

    클  래  스  명 : CQuick

    설          명 : 슬롯과 item을 연결하기 위한 클래스

    *****************************************************
    */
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

//#ifndef DEF_UI_CONTENTS_KUMADORI_090227
/*
******************************************************************

클  래  스  명 : CMainBar

설          명 : 메뉴들을 모아놓은 메인바!!!

******************************************************************
*/
class CMainBar
    : public CControlEx::CMovableControl
{
public:
    enum { SLOT_COUNT = 7, MAPSLOT_COUNT = 4};

	CMainBar();
	void	Create();

	void OnPaint(HDC hdc, LPRECT prcClip);
#ifdef GAME
	virtual void	OnPaint();
#endif
	void OnLButtonDown(POINT pt, WPARAM wParam);
	void OnMouseMove(POINT pt, WPARAM wParam);
	POINT GetMenuPos( int nIndex);


	CControl* OnControlFromPoint(POINT pt) { return CControl::OnControlFromPoint( pt);}

protected:
	CControlEx::CSlot m_vSlot[ SLOT_COUNT];
	CControlEx::CSlot m_vMapSlot[ MAPSLOT_COUNT];


};

/*
******************************************************************

클  래  스  명 : CSinsuMenu

설          명 : 신수 창!!! ( 기존에 H를 누르면 나오던 것을 다이나믹 하게 수정 )

******************************************************************
*/

//#endif // #endif DEF_UI_CONTENTS_KUMADORI_090227

/*
******************************************************************

클  래  스  명 : CMapSubMenu

설          명 : 맵창 클래스

******************************************************************
*/
class CMapSubMenu: public CControlEx::CMovableControl
{
public:
	enum { MAPSLOT_COUNT = 4};

	CMapSubMenu();
	void	Create();

	void OnPaint(HDC hdc, LPRECT prcClip);
#ifdef GAME
	virtual void	OnPaint();
#endif
	void OnLButtonDown(POINT pt, WPARAM wParam);
	void ShowMapSubMenu( int nShow = -1);
	void MoveSubMenu();

	CControl* OnControlFromPoint(POINT pt) { return CControl::OnControlFromPoint( pt);}

protected:
	CControlEx::CSlot m_vMapSlot[ MAPSLOT_COUNT];

	POINT	m_LastPos[ MAPSLOT_COUNT];
	BOOL	m_bShowMapSubMenu;	
	BOOL	m_bMoveEnd;
};

/*
******************************************************************

클  래  스  명 : CInfoSubMenu

설          명 : 명예정보창 클래스

******************************************************************
*/

/*
******************************************************************

클  래  스  명 : CCharBuff

설          명 : 캐릭터 버프 클래스

******************************************************************
*/
class CCharBuff: public CControlEx::CMovableControl
{
public:

	enum
	{
		BORDER                  =  3,
		SLOTX                   =  7,
		SLOTY                   =  3,
		OFF                     =  0,
		ON                      =  1,
		GSTATE                  =  2,
		CREATEPLAYER            =  3,
		ETC                     =  4,
		ETCOFF                  =  5,
		MSTATE                  =  6,
		EVENT4_ON               =  7,
		EVENT4_OFF              =  8,
		CBSSTATE_ON             =  9,
		CBSSTATE_OFF            = 10,
		CHK_MAIL                = 11,
		MSTATE_EX               = 13,
		FORCE_TO_BUFF_ON        = 14,
		FORCE_TO_BUFF_OFF       = 15,


		MSG_CHANGEMODE          = 18, 




	};

	CCharBuff();
	void	Create();

	void OnPaint(HDC hdc, LPRECT prcClip);
#ifdef GAME
	virtual void	OnPaint();
#endif	
	CControl* OnControlFromPoint(POINT pt) { return CControl::OnControlFromPoint( pt);}

	/**
	 *  버프를 삽입한다.
	 * \param nID 
	 * \param nTargetID 
	 * \param n64Index 
	 * \param bySkillLevel 
	 * \param n64State 
	 * \param byType 
	 */
	void Insert_Buff( int nID, int nTargetID, __int64 n64Index, BYTE bySkillLevel, __int64 n64State, BYTE byType, __int64 extension_ = 0);
	int ClearSlot_SkillBuff( DWORD dwKey, int nMsg=0);

	/**
	 *  삽입된 버프를 설정한다.
	 * \param byIndex 
	 * \param n64Time 
	 * \param nMsg 
	 */
	void SetBuff( BYTE byIndex, __int64 n64Time, int nMsg=0);

	/**
	 *  최종 버프를 삽입하는 함수
	 * \param byIndex 버프 인덱스
	 * \param n64Time 버프 시간
	 * \param byType 버프 타입
	 * \param nMsg 메시지 타입
	 */
	void SetBuffEX( BYTE byIndex, __int64 n64Time, BYTE byType, int nMsg=0);
	int Chk_SkillBuff( BYTE byIndex);
	void ActionMacro( DWORD dwKey);


protected:
	CControlEx::CSlot m_vSlot[ SLOTX*SLOTY];
};


/*
******************************************************************

클  래  스  명 : CFrameControl

설          명 : 채팅창용 프래임 윈도우

******************************************************************
*/
class CFrameControl: public CControl
{
public:
	void OnPaint(HDC hdc, LPRECT prcClip) {
		RECT rc = { 
			m_ptWindow.x,
			m_ptWindow.y,
			m_ptWindow.x + m_sizeWindow.cx,
			m_ptWindow.y + m_sizeWindow.cy,
		};
		KControlDecorator::DrawFrame( hdc, &rc, prcClip, KControlDecorator::KDF_LTRB);
		CControl::OnPaint( hdc, prcClip);
	}
};

/*
******************************************************************

클  래  스  명 : CHelpTip

설          명 : f1을 누르면 나오는 도움말창

******************************************************************
*/
class CHelpTip: public CControlEx::CMovableControl
{
public:

	CHelpTip();
	void	Create();

	void OnPaint(HDC hdc, LPRECT prcClip);
#ifdef GAME
	virtual void	OnPaint();
#endif	
	CControl* OnControlFromPoint(POINT pt) { return CControl::OnControlFromPoint( pt);}

	void SetLine( LPCTSTR pInfoStr, BYTE dwColorType);
	void AddLine( LPCTSTR pInfoStr, BYTE dwColorType);
	void AddNoticeString( LPCTSTR szText, int nColor);

	void MoveHelpTipWindow( POINT pos);

protected:
	unsigned int m_nCount;
	unsigned int m_nAddTime;
	BOOL m_bClear;
	int	 m_nClearCount;
	BOOL m_bGetTip;
	BOOL m_bNotice;
	int	 m_nNoticeCount;

	CControlEx::CSlot		m_vSlot;
	CControlEx::CListBox	m_TipList;
	CControlEx::CListBox	m_NoticeList;
};

/*
******************************************************************

클  래  스  명 : CChatting

설          명 : 채창

******************************************************************
*/
class CChatting : public CControlEx::CMovableControl
{
public:
	enum {
		WIDTH	= 420,
		BORDER	= 4,
		OFFSET	= 2,
		MESSAGE_LINE_COUNT	= 4,
		CHATTING_LINE_COUNT = 6,
		HEIGHT	= ( MESSAGE_LINE_COUNT + CHATTING_LINE_COUNT + 1 ) * 
		( KControlDecorator::FONTHEIGHT) + BORDER * 4 + CControlEx::CTab::BORDER * 2 + CControlEx::CTab::BUTTON_HEIGHT + OFFSET * 2,
	};

	CChatting( BYTE byType);
	virtual ~CChatting();

	virtual CControl* OnControlFromPoint(POINT pt) { return CControl::OnControlFromPoint( pt);}
	virtual void	OnPaint(HDC hdc, LPRECT prcClip);
#ifdef GAME
	virtual void	OnPaint();
#endif
	virtual void	OnKeyDown(UINT nChar);
	virtual void	OnMessage( int nType, CControl* pFrom);	
	void OnMouseMove(POINT pt, WPARAM wParam);

	void Create();
	void AddChatting( char chType, LPCSTR pChatting, int nColor);
	void EditInit();
	void EditInitEX( BYTE byType);
	void UpdataChattingBox();
	void SelectTab( int nTab);

	void AddMsg( LPCSTR pChatting, int nColor, int nType);
	void ChangeLock();

	int GetWindowHeight();
	POINT GetWidowPosition();

public:
	// Tab
	CControlEx::CTab		m_tab;
	CControlEx::CListBox	m_CommonPage;
	CControlEx::CButton		m_ctrlLockButton;
	CControlEx::CButton		m_ctrlUnLockButton;

	CHyperView				m_SettingPage;
	CHyperView				m_MsgSettingPage;

	// Msg List
	CControlEx::CListBox	m_Msg;
	CFrameControl			m_MsgListFrame;

	// Edit
	CEditor					m_Edit;

	int						m_nSelectTab;

	BYTE					m_byWindowType;
	int						m_nChatting_Width;
	int						m_nMessage_line_count;
	int						m_nChatting_line_count;
	int						m_nChatting_Height;
	BOOL					m_bLock;

};

/*
******************************************************************

클  래  스  명 : CPileSkillBar

설          명 : 쌓아서 사용하는 스킬(?) 

******************************************************************
*/
class CPileSkillBar : public CControlEx::CMovableControl
{
public:
	CPileSkillBar();
	virtual ~CPileSkillBar();

	void Create();
	void SetPileSkillTime( float fTime);
	void HidePileSkillBar( BOOL bHide);
	void DrawPileSkillBar();
	void DrawNumber( HDC hdc, RECT rc);
	int  GetPileSkillBarCount();

	virtual void	Destroy() { Reset(); }

private:
	virtual void	OnPaint(HDC hdc, LPRECT prcClip);
#ifdef GAME
	virtual void	OnPaint();
#endif

protected:

	float m_fMaxTime;
	int m_nTime;	
	int m_nCount;
	CControlEx::CProgress* m_pProgress;

	int m_nEffectBarTime;
	BYTE m_byShowEffectBar;
	int m_nEffectBarCount;

	CTexture	*m_pTexture;
	HFONT		m_hFont;
};


/**
 * 이벤트 클래스
 *
 * \date 2007-08-24
 * write oen
 */
class CEvent : public CControl
{
	enum { WIDTH = 512, HEIGHT = 100, VGAP = 4,HGAP = 50, BORDER = 10};
	BOOL	m_bEventActive;
	BYTE	m_bChkFade;
public:
	CEvent() : m_uiSection(0), m_bEventActive( FALSE), m_bChkFade(0) {}

	void Begin( int nEvent);
	void End();

	void	OnPaint(HDC hdc, LPRECT prcClip);
	void	OnPaint();

	BOOL	IsActive() { return m_bEventActive;}

	virtual Control::CDC	*OnCreateDC();
	virtual void			OnLButtonDown(POINT pt, WPARAM wParam);

	unsigned int m_uiSection;
	float	m_fStartTime;
	float	m_fEndTime;
};
extern CEvent	g_cEvent;

#define MAX_MESSAGE_LENGTH 128		// 채팅 한계

/*
******************************************************************

클  래  스  명 : CDic

설          명 : CFillter클래스에 쓰이는 사전 클래스

******************************************************************
*/
class CDic
{
public:
	CDic( std::wstring key)
	{
		m_key = key;
	}
	std::wstring m_key;
};

/*
******************************************************************

클  래  스  명 : CFilter

설          명 : 욕설 제어 클래스

******************************************************************
*/
class CFilter  
{
private:	
	typedef std::vector< CDic> StringVec;
public:
	CFilter()
	{
		readKey();	
		readChangeKey();
	}
	~CFilter()	{}

	BOOL process( std::string& line)
	{
		BOOL bRet = execFiltering( line);
		// 걸리는게 하나도 없으면 그냥 나가고 있으면 없을때 까지 계속하자
		if( bRet)
		{
			while( execFiltering( line))
				;
		}
		return bRet;
	}
	// 필터에 걸리는지 보자.
	BOOL bad( LPCTSTR line)
	{
		std::string s( line);
		return execFiltering( s);
	}
	friend const char* operator<<( CFilter& rFilter, const char* line)
	{
		static std::string buffer;
		buffer = line;

		rFilter.process( buffer);

		// 글에 한계가 있다 한계를 넘어선 뒤는 지우자.(한계는 위에서 설정하자)
		if( buffer.length() > MAX_MESSAGE_LENGTH)
			buffer.erase( MAX_MESSAGE_LENGTH, buffer.length());

		return buffer.c_str();
	}

	void FilterTest( std::string& line);	
	char* FilterTest( LPCTSTR line);

private:
	void readKey();
	void readChangeKey();
	inline BOOL IsHangluSyllables( wchar_t wc)					// 자모를 제외한 한글...
	{
		return ( 0xAC00 <= wc ) && ( wc <= 0xD7AF);
	}

public:
	BOOL execFiltering( std::string& line);						// 데이터가 많아지면 최적화 하자.
	std::string setMark( std::wstring line, std::wstring key, int end);
	std::string setMarkEX( std::wstring line, std::wstring key, int end);
	std::wstring AnsiToUnicode( const std::string& s);			// convert mbcs -> unicode string	
	std::string UnicodeToAnsi( const std::wstring& ws);			// convert unicode -> ansi string

public:	
	// Attributes
private:	
	StringVec		m_stlData;				// 욕설 
	StringVec		m_stlData_Change;		// 대처 단어	
	std::vector<char>	buffer;
};
extern CFilter	g_cFilter;