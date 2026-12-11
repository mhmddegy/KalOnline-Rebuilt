#ifndef __KGAMESYS_H__INCLUDED_
#define __KGAMESYS_H__INCLUDED_

#pragma once

class CD3DFont;

#include "Utility.h"
#include "HyperView.h"
#include "xmacro.h"



class CItemInfo;
class CPrefix;
class CGameTarget;

// UTILITY MACRO

#define VALIDATESETTING( value, count) \
value = max( 0, min( count-1, value))

#define SAFE_FINDUPDATE( name)		\
KHyperView* name = ( KHyperView*) KWindowCollector::Find( #name);	\
if( name)															\
name->UpdateData();

#define SAFE_FINDUPDATE_EX( name)		\
KHyperView* name = ( KHyperView*) KWindowCollector::Find( #name);	\
if( name) {															\
name->UpdateData();													\
name->OnSetType( 0); }



struct sVertex2D
{
	D3DXVECTOR4 vPos;
	float fU, fV;
};

namespace KUserHelper
{
	void AddHistroy( LPCTSTR pStr);
	void ClearHistroy();

	LPCTSTR GetHistroy();
};


namespace KMainCharInfo
{
	class KnownSkill {
	public:
		BYTE byIndex;
		BYTE byLevel;
	};

	class QuestInfo{
	public:
		WORD byNumber;
		BYTE byFlag;
		BYTE byClear;

		QuestInfo() 
			: byNumber( 0)
			, byFlag( 0)
			, byClear( 0) {}

			bool operator == ( const QuestInfo& r) const { return r.byNumber == byNumber;}
	};

	typedef std::vector< CItemInfo>		t_itemInfo;
	typedef std::vector< KnownSkill>	t_skillinfo;
	typedef std::vector< QuestInfo>		t_QuestInfo;

	extern t_skillinfo	m_vSkillInfo;
	extern t_itemInfo	m_vItemInfo;                // 최종 캐릭터 아이템 정보
	extern t_itemInfo	m_vItemInfoTemp;            // 초기 캐릭터 접속시 서버에서 보내주는 아이템 정보를 임시로 저장하는 곳
	extern t_itemInfo	m_vItemInfoLoad;            // 프로필 파일로 부터 읽은 아이템 정보 ( 마지막 종료시의 아이템 정보가 저장되어 있다 )
	extern t_QuestInfo	m_vQuestInfo;
	extern t_itemInfo	m_vItemInfoTmp;

	extern int	m_nPID;
	extern int	m_nSelServer;
	extern bool m_bLoginEnable;
	extern std::string m_szName;
	extern std::string m_szGuildName;
	extern std::string m_szGuildClass;
	extern BYTE m_byServerID;
	extern BYTE m_byJob;
	extern BYTE m_byLevel;
	extern int  m_nGID;

    extern BYTE m_byStr;
    extern BYTE m_byHth;
    extern BYTE m_byInt;
    extern BYTE m_byWis;
    extern BYTE m_byDex;

	extern BYTE m_byFace;
	extern BYTE m_byHair;
	extern BYTE m_byGrade;
	extern WORD m_wSupoint;
	extern int  m_nMoney;
	extern int  m_nGuildClass;
	extern BOOL m_bGuildMaster;
	extern BOOL m_bReStart;
	extern BOOL m_bPVPSrart;
	extern BOOL m_bCastle;







	extern BOOL	m_bArcherSkill_LongShot;
	extern BYTE	m_bArcherSkill_LongShot_Level;

	extern BOOL	m_bMageSkill_ReinforceSigh;
	extern BOOL	m_bMageSkill_ControlAppetite;


	void SetItemInfoChk();
	BOOL SetItemInfo(char* p, int size);
	void SetSkillInfo( char* p);
	void UpdateSkillInfo( char* p);
	void OnWearAllItem();
	void OnChangeItemList( BYTE byType = 0);
	void BeginMoneyChange();
	void EndMoneyChange(BYTE nType);
	void ClearDate();
	int  GetGuildID();
	BOOL Chk_ArcherSkill_LongShot();
	BYTE Get_ArcherSkill_LongShot_Level();
	void Set_ArcherSkill_LongShot();

	BOOL Chk_MageSkill_ReinforceSight();
	BOOL Chk_MageSkill_ControlAppetite();
	void Set_MageSkill_ReinforceSight();
	void Set_MageSkill_ControlAppetite();

	char* InsertItem(char* p, BYTE nType, int size);
	char* DeleteItem( char* p);
	char* InsertOrChangeQuestInfo( char* p);



	/**
	*  자신이 가진 아이템 중에 동일한 인덱스를 가진 아이템의 갯수를 출력
	* \param itemIndex_ 아이템 인덱스
	* \return 가진 개수
	*/
	int FindItemFromItemIndex(int itemIndex_);



	CItemInfo* FindItemFromIID( int iid);
	CItemInfo* FindTmpItemFromIID( int iid);
	KMacro::CItem* GetWearWeapon();
	KMacro::CItem* GetWearShield();

	int LearnSkillLevel( int nSkillIndex);
	void DeleterSkillInfo( BYTE bySkill);
	void InventoryLoadTable();
	void InventorySaveTable();

	extern WORD m_wMinmagic;
	extern WORD m_wMaxmagic;

	extern __int64 m_dwGState;
	extern __int64 m_dwGState_Halloween;		// 할로윈 이벤트용

	extern __int64 m_n64MState;
	extern __int64 m_n64MState_EX;



#ifdef HONOR_MEMBER_INFO
	extern HONOR_MEMBER_INFO honorinfo;
#endif
};

namespace KGameSys
{
	enum E_MOB_INDEX
	{
	};

	enum E_NPC_INDEX
	{
	};

	enum E_GRADE3_SKILL_INDEX
	{
	};

	enum E_NPC_MODEL
	{
	};

	enum E_ITEM_INDEX
	{
	};




	// 텍스트 색상
	enum TextColor
	{
		TEXTCOLOR_GENERAL   = RGB( 255, 255, 255 ),
		TEXTCOLOR_INFOMSG   = RGB(  70, 227, 232 ),
		TEXTCOLOR_SHUTDOWN  = RGB( 240, 116,  15 ),
		TEXTCOLOR_ORANGE    = RGB( 255, 128,  64 ),
		TEXTCOLOR_BLUE      = RGB(   0, 128, 255 ),
		TEXTCOLOR_YELLOW    = RGB( 255, 255, 128 ),
		TEXTCOLOR_RED       = RGB( 255,   0,   0 ),
		TEXTCOLOR_PARTY     = RGB( 210,  64,   0 ),
		TEXTCOLOR_GUILD     = RGB(  10, 255, 229 ),
		TEXTCOLOR_ALLIANCE  = RGB( 128, 128, 192 ),
		TEXTCOLOR_GREEN     = RGB(   0, 255,   0 ),
		TEXTCOLOR_DARKGREEN = RGB(   0, 170,   0 ),
		TEXTCOLOR_FAILED    = RGB( 250, 210,   0 ),
		TEXTCOLOR_CLASSMATE = RGB(   0, 128,   0 ),
		TEXTCOLOR_PUPIL     = RGB( 255, 128,  64 ),
		TEXTCOLOR_PINK      = RGB( 255, 155, 255 ),
	};

	enum MsgType
	{
		MSG_DAMAGE		= 0,
		MSG_SKILL		= 1,
		MSG_HP			= 2,
		MSG_MP			= 3,
		MSG_RAGE		= 4,
		MSG_EXP			= 5,
		MSG_TRANSFORMEXP = 6,
		MSG_ITEMUSE		= 7,
		MSG_ITEMGET		= 8,		
	};

	// 서버 본섭
	enum COUNTRYCODE // KGameSys::ChkCountryCode( KGameSys::KOR )
	{
		KOR = 0,
		CHI = 1,
		ENG = 2
	};

	// 서버 테섭
	enum
	{
		KOR_TEST = 1,
		CHI_TEST = 2,
	};

	enum ProductionBarType
	{
		COOKING,
		POTIONS,
		ITEMBOX,
		LUCKY_BAG,
		LUCKY_POT,
		SIEGEGUN,
		//#ifdef DEF_SCENARIO3_2_SEA_20070105							// 시나리오 3-2 군주보호
		REMOVE_SIEGEGUN,
		PRAYER,
		TOPRAYER,
		RESTORE_EXP,

		//#else 
		//		REMOVE_SIEGEGUN
		//#endif

	};

	//#ifdef DEF_CANNON_ANGLE_KENSHIN_2006_01_24 // 대포 시스템
	struct P3CVERTEX
	{
		D3DXVECTOR3			vp;          
		D3DCOLOR			vc;          
	};

	extern P3CVERTEX		m_LineVert[2];
	//#endif

#define SK_NONE -1
#define CK_ITEM 9


	//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 시스템
	extern BOOL	m_bMoveLockCannon;
	extern BOOL m_bCannonReady;
	extern BYTE m_bCannonContinue;

	extern BYTE m_byCannonRtating;

	extern float m_fCannonFirstRotate;
	extern float m_fCannonTransperRotate;
	extern BOOL m_bCannonRangeCheck;
	//#endif
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
	extern	BOOL	bItemMixing;
#endif





	extern	std::string m_szLocale;
	extern  BOOL m_bLoginEffect;
	extern 	Secure<int> m_nHP;
	extern	int m_nSelUID;
	extern	int m_nSelKind;
	extern	int m_nSelAction;	
	extern	int m_nMP;
	extern	int m_nMaxHP;
	extern	int m_nMaxMP;
	extern	int m_nMoveLock;
	extern	int m_nAge;
	extern	BYTE m_byPCBang;
	extern	DWORD m_dwSystem;
	extern	DWORD m_dwEvent;

	extern  int m_nDelayDamageTime;
	extern	int m_nSaveDamege;	
	extern  int m_nButtonClickTime;
	extern  BOOL m_bDelayDamege;

	extern  int  m_nACP;
	extern 	int  m_nAnger;
	extern 	BOOL m_bShowMsg[9];
	extern  BOOL m_bDebugClient;
	extern  BYTE m_byTestClient;		// 테스트 서버용이면 true
	extern 	BYTE m_byMortal;	
	extern  BYTE m_byTaxRate;
	extern	BYTE m_byPileSkill_TypeB_Cast;

	extern	int	 m_nChattingMacro_KeyTime;
	extern	int	 m_nChattingMacro_KeyTotalTime;
	extern	int  m_nChattingMacro_DelayTime;
	extern	int	 m_nChattingMacro_Count;
	extern	BOOL m_bChattingMacro_Delay;

	extern	int	m_nTempMoveSpeed;
	extern	int	m_nFriendListUpdateTime;
	extern	int	m_nMailListUpdateTime;
	extern  int m_nChkCRCTime;
	extern  BOOL m_bChkCRC_GameExit;	
	extern  BOOL m_bHyperText_TXT;	

	extern  BYTE m_byCountry;
	extern  int  m_nClientCountry;

	extern D3DCOLOR m_flagColorMap[16];

	extern std::string m_strSendMailItemName;





	BOOL IsMovable();
	BOOL IsAdultVersion(); // 성인버전유무
	BOOL IsPvPSystem();
	BOOL IsPlayerAttack();

	void FreeData();
	void MoveLock();	
	void ReleaseMoveLock();
	void InitMoveLock();

	enum SEL_ACTION
	{
		SK_LBUTTON,
		SK_RBUTTON,
	};





	BOOL InGamePlay();
	BOOL OnKeyDown( WPARAM wParam, LPARAM lParam);
	BOOL OnChar( WPARAM wParam, LPARAM lParam);
	BOOL OnMoveEnd();
	BOOL DrawLoadingAndLogin();

	void OnChattingFocus();
	void OnChattingEditInitEX( BYTE byType);
	void BeginPlay();
	void EndPlay();
	void ValidateLayout(int previousWidth = 0, int previousHeight = 0);
	void SelUID( int uid, int kind, int action);
	void OnLButtonDown( CGameTarget* pTarget, D3DXVECTOR3 vPick, BOOL bSHIFT= FALSE);
	BOOL OnRButtonDown( CGameTarget* pTarget, D3DXVECTOR3 vPick, BOOL bSHIFT= FALSE);
	void SetProperty( char* p);
	void UpdateProperty( char* p);
	void ClearHP();
	void ChangeTargetMaxHp( int nID, int nMaxHp);
	void OnDamage( int nID, int nCurHP, int nCurHP_ADD, int pID, BYTE byType, BYTE byNormalAttack = FALSE, BOOL bDelayDamage = FALSE);


	void ShowAttackAvoided(int targetId, bool blocked);
	void DrawBattleDamage(CD3DFont* font);
	void DrawPlayerVitals();
	void RestorePlayerVitalsDeviceObjects();
	void InvalidatePlayerVitalsDeviceObjects();
	void OnDamageEX();
	void Indirect_Damage( int nID, int nDamage);
	void SetToolTip(LPCTSTR pTip);
	void SetDrag( DWORD dwKey, int nIID=0);
	void DrawTipAndDrag();
	void UpdateInventory();
	void UpdateGuide();
	void ValidateQuickslot();
	void UpdateWeaponUpgrageWindow();
	void SetActionMacro( DWORD dwKey);	// 오른쪽 버튼을 눌렀을때 사용할 매크로를 지정한다.
	void SetActionMacro_Buffer( DWORD dwKey);
	void LoginEffect( BOOL bEnable);
	void AddInfoMessage( LPCSTR pMsg, int nColor = TEXTCOLOR_GENERAL, int nType = -1);
	void AddChattingMessage( char chType, LPCSTR pChatting, int nColor = TEXTCOLOR_GENERAL);
	void DeleteDevice();
	int	 GetSelSkillActionNumber( void);
	char* LoadQuickSlot_ToServer( char* p);
	void SaveQuickSlot_ToServer();
	void ShowMapSubMenu( int nShow = -1);
	POINT GetMenuBarSlotPos( int nIndex);
	void MoveMapSubMenu();
	void InsertBuff( int nID, int nTargetID, __int64 n64Index, BYTE bySkillLevel, __int64 n64State, BYTE byType, __int64 extension_ = 0);
	void ChangeChattingWindow();
	BYTE GetChattingWindowType();

	/**
	*  채팅 창의 전체 영역을 리턴한다.
	* \return Rect 구조체
	*/
	RECT GetChattingRect();
	void AddChattingString( LPCTSTR szText, int nColor);
	void AddMessageString( LPCTSTR szText, int nColor);
	void SetMoveWindow_HelpTip();
	void AddNoticeString( LPCTSTR szText, int nColor);
	void SetPileSkillName( const char* pName );
	void SetPileSkillTime( float fTime);
	void HidePileSkillBar( BOOL bHide);
	void DrawPileSkillBar();
	void OpenChattingMacro();
	void Chk_ChattingMacroKey( WPARAM wParam);
	int	 GetPileSkillBarCount();
	BOOL Chk_BuffItemUse( DWORD dwItemIndex);

	KMacro::CItem* GetWearWeapon();

	BOOL SendAttack();
	BOOL SendAttack_Player();
	BOOL SendAskNpc();
	BOOL SendAskMonster();
	BOOL SendAskPlayer();
	BOOL SendPickUpItem();
	BOOL SendOpenStall();
	BOOL SendOpenGuildWindow();
	BOOL SendOpenSFriendWindow();
	BOOL SendOpenTransformWindow();
	BOOL SendOpenMasterSystemWindow();
	BOOL SendOpenSavePositionWindow();
	BOOL SendAskTrade();	
	BOOL SendAskParty();
	BOOL OnWisperCandidate();
	BOOL SelectPlayer( LPCSTR szName, int action);
	BOOL ChkCastleMonster( CGameTarget* pTarget);
	BOOL ChkEventBoxMonster( CGameTarget* pTarget);


	BOOL ChkShowMonsterName( CGameTarget* pTarget);
	BOOL ChkItem_Index( int nIndex, int nNum);
	BOOL IsTransformSkill( BYTE bySkill);
	BOOL IsTransformStep( BYTE byStep);
	BYTE IsTransformItem( BYTE byStep);
	BYTE  GetTransformSkillNumber( BYTE byType);
	void ChattingClear();
	void UpdateStatus();
	void UpdateAnger();
	void UseSkillMSG( CGameTarget* pTarget, BYTE byIndex, BYTE bSuccess);



	void DrawRangeSkillCast();
	BOOL ChkRangeSkillCast( UINT msg);
	void CancelRangeSkillCast();

	/**
	*  입력 타켓과 마스터(주인공) 사이의 장애물을 검사 한다.
		* \date 2008-05-20
		* \author oen
		* \param pTarget 입력 타켓
		* \return 장애물이 있다면 FALSE 없다면 TRUE
		*/
		BOOL ChkObjectCrash_Point( CGameTarget* pTarget);	
	void OpenPostKeep();
	void Friend_Post_UpdateList();
	void Friend_Post_UpdateMailList();
	void Friend_Post_ReSetMailInfo( BYTE byType);
	void Friend_Post_OnCancel();
	void Friend_Post_UpdateList_Namcheon();
	BOOL ChkGState_OpenStall();


	/**
	*  프로그래스 바 오픈 함수
		* \param byType 타입?
		* \param byTime 시간
		* \param name_ 스크립트명 기본값은 productionbar 이다. 월래 이 값이었으나 이 함수를 활용하기 위해 확장
		*/
	void BeginProductionbar(BYTE byType, BYTE byTime = 0, LPCSTR name_ = "productionbar");
	void EndProductionbar();
	char* OpenReviveWindow( char* p);
	void SetScreeninfo( BYTE byType, LPCTSTR lpMsg);
	void UpDataProductionbar();
	BOOL ChkOnActionGState( CGameTarget* pTarget, DWORD dwGState);	
	void FreeGameSystem_Fish();
	void SetSendMailItemName( CItemInfo* pInfo, int nItemNum);
	char* SuccessSendMailMessage( char* p);
	void SetChangeName_MsgBox( const char* p, BOOL bSuccess);
	void ChkSystemCorrupt();
	BOOL ChkFile_Country( LPCTSTR lpFileName);
	BOOL IsConfigForClientCountry(const char* buffer, DWORD size);
	BOOL ChkCountryCode( BYTE byCountry); // 국가체크 // KGameSys::ChkCountryCode( KGameSys::KOR )
	BOOL ReadClientCountryCode();
	void InitializeClientCodePage();
	int  GetClientCountryCode();
	BOOL ChkShowQuestPosition();
	int  GetQuestPosition_X();
	int  GetQuestPosition_Y();	
	void NoObjectModel( LPCTSTR lpStr);


	int  GetMouseCursorIndex( CGameTarget* pTarget);
	void OpenChangeNameWindow( BYTE byType);
	void OpenDiceEvent_SelectWindow();
	char* OpenDiceEvent_ResultWindow( char* p, BYTE byType);
	DWORD GetMonsterNameColor( CGameTarget* pTarget);

	void SetTip_InGuildWar( CGameTarget* pTarget);
	void BuyStallItem();
	void CancelStallItem();
	BOOL SetWhisper();
	void ChangeHelmetOption();
	BOOL GetCannonID(int nID);

#ifdef _DEBUG
	void DrawTrace();
#else
	inline void DrawTrace(){}
#endif

};

namespace KCamera
{
	enum CS 
	{
		CAMERA_FOLLOW_PLAYER,
		CAMERA_LOGIN,
		CAMERA_CHARSEL_VIEW_ALL,
		CAMERA_CHARSEL_VIEW_ONE,
		CAMERA_CHARSEL_VIEW_FACE,
		CAMERA_CHANGEFACE_VIEW_FACE,
		CAMERA_CHARSEL_VIEW_NONE,
		CAMERA_CANNON,
	};
	
	extern BYTE m_nCameraAnimation;

	BOOL SetCamera( D3DXVECTOR3& rFrom, D3DXVECTOR3& rAt, float& fYaw, float& fPitch);
	BOOL FrameMove( float fTime);

	void SetCameraState( BYTE nState, int nDetail = -1);
	void SetCameraAnimation( BYTE bFlag);

	inline BOOL IsCameraAnimation( void) { return m_nCameraAnimation > 0;}
}

class CControl;

class KHyperView : public CHyperView
{
public:
	KHyperView() : CHyperView(), m_dwBackgroundColor( 0x80000000){}	


	std::string m_szName;
	DWORD m_dwBackgroundColor;


	HyperElement::CElement* FindElement( LPCSTR szName);

protected:
	virtual void Close();

public:
	virtual BOOL IsScript() { return FALSE;}
	virtual BOOL Load( LPCSTR  szFileName, CControl* pParent, BOOL bReadText_ = FALSE, char* extension_ = NULL);

	virtual void OnLink( LPCSTR szName, lisp::var param);
	virtual void PreCreate() {};
	virtual void OnInit(){}
	virtual void OnCreate(){}
	virtual void OnDelete(){}



	/**
	 *  기본적으로 엔터를 치면 OnOK가 실행되어 채팅창으로 포커스를 이동 시키도록 한다.
	 */
	virtual void OnOK() { KGameSys::OnChattingFocus(); }

	virtual void OnCancel() { Close();}
	virtual void UpdateData(){}
	virtual char* ProcessPacket( char* p){return p;}
	virtual void OnMessage( int nType, CControl* pFrom){}
	virtual void OnSize( int cx, int cy);
	virtual void OnPaint( HDC hdc, LPRECT prcClip);
	virtual void OnSetCount( int nCount){}

	virtual Control::CDC	*OnCreateDC();
	HyperElement::CElement* FindBackground();

	static KHyperView* CreateObject() { return new KHyperView();}
	static KHyperView* CreateView( LPCSTR name);
};

namespace KWindowCollector
{

	typedef std::vector< CControl*> t_ctrlptrvec;
	extern t_ctrlptrvec m_ctrlptrvec;

	CHyperView* Load( LPCSTR name, BOOL bScript = FALSE, CControl* pParent = NULL, BOOL bReadText_ = FALSE, CHAR* extension_ = NULL);
	CHyperView* Find( LPCSTR name);

	/**
	 *  기존에 Load 와 Find가 따로 쓰던 부분을 통합 한다.
	 *  즉 해당 스크립트가 존재하면 존재하는 스크립트를 리턴하고 없다면 로드해서 리턴한다.!
	 * \param name 스크립트명
	 * \param bScript ?
	 * \param pParent ?
	 * \param bReadText_ txt를 읽을것이냐 dat(암호화된파일)을 읽을 것이냐 선택
	 * \param extension_ 확장
	 * \return 해당 스크립트 주소
	 */
	KHyperView* LoadAndFind(LPCSTR name, BOOL bScript = FALSE, CControl* pParent = NULL, BOOL bReadText_ = FALSE, CHAR* extension_ = NULL);

	void InitDevice( PDIRECT3DDEVICE9 device);
	void DeleteDevice();
	void CloseScript();
	void CloseReservation( LPCSTR name);
	void CloseReservation( CControl* p);
	void ProcessDestroy( void);
	void CloseAll();
	void HideAll( BOOL bShow, LPCTSTR szName);

	BOOL CloseTop();

	void SetViewPort( int nWidth, int nHeight);
	int GetViewWidth();
	int GetViewHeight();

	void GameExit( void);

	enum {
		ACTION_NONE,
		ACTION_RELOGIN,
		ACTION_SELSERVER,
		ACTION_TRASH,
		ACTION_DELETECHAR,
		ACTION_GAMEEXIT,
		ACTION_TRADE,
		ACTION_PARTY,
		ACTION_ENCHANTITEM,
		ACTION_REPAIRITEM,
		ACTION_CALLGAMEEXIT,
		ACTION_PVP,
		ACTION_COPYPLAYER,
		ACTION_BILLINGALERT,
		ACTION_MLM,
		ACTION_MLMOUT,
		ACTION_USEREVIVEITEM,
		ACTION_SAVEPOSITION_ADD,
		ACTION_SAVEPOSITION_DELETE,
		ACTION_SAVEPOSITION_MOVE,
		ACTION_WEAPONUPGRADE_DESTROY,
		ACTION_WEAPONUPGRADE_RATEUP,
		ACTION_WEAPONUPGRADE_LEVEL,
		ACTION_PROTECTENCHANTITEM,
		ACTION_BUYSTALLITEM_ANS,
		ACTION_CHANGEFACE,
		ACTION_DELETECHAR_FAIL,
		ACTION_CHANGEGRADE,
		ACTION_EXCHANGEOFMONEY,	
		ACTION_COOKUPBOARD,
		ACTION_ITEMMIXING,

		ACTION_BUY_HONORITEM,






		ACTION_RESTORE_EXP,
	};

	enum MOVEITEMTYPE
	{
		MOVEITEM_TRASH,
		MOVEITEM_BUY,
		MOVEITEM_SELL,
		MOVEITEM_DROP,
	};

	/**
	*  메시지 박스 출력한다.
		* \date 2008-04-11
		* \param pText 메시지 박스 내용
		* \param nType 메시지 박스 타입
		* \param nAction 메시지 박스 액션(버튼을 누를시 하는 일)
		* \param nDest ?
		* \param nDest2 ?
		* \param yesStr_ YESNO 스타일시 YES 버튼에 들어갈 문자열
		* \param noStr_ YESNO 스타일시 NO 버튼에 들어갈 문자열
		*/
		void MBox(LPCTSTR pText, int nType, int nAction = ACTION_NONE, int nDest = 0, int nDest2 = 0, char* yesStr_ = NULL, char* noStr_ = NULL);

	//! MBOX의 내용을 메시지 DB의 인덱스로 표시할 수 있는 확장형
	void MBox(int nMessageID, int nType, int nAction = ACTION_NONE, int nDest = 0,int nDest2 = 0, char* yesStr_ = NULL, char* noStr_ = NULL);


	void MoveItemDlg( int nType, int nIID, int nItemIndex, int nMaxCount);
	void Trade( int destid);	
}

void DestroyCreatures();

namespace KMessageBox
{
	extern std::string m_szDeviceMessage;

	void ProcessReservation();
	void Reservation( HWND hWnd, LPCSTR lpText, LPCSTR lpCaption, UINT uType);
}

void Render2D( int nX, int nY, int nWidth, int nHeight, PDIRECT3DTEXTURE9 pTexture, DWORD clr = 0xffffffff );
void FillRectWithD3D( float left, float top, float right, float bottom, DWORD color, PDIRECT3DTEXTURE9 pTexture = NULL, float fRotation = 0.0f, bool t_ = true);
void FillRectWithD3D_AnisotropicFiltering( float left, float top, float right, float bottom, DWORD color, PDIRECT3DTEXTURE9 pTexture = NULL, float fRotation = 0.0f);
void FillRectClipWithD3D( float left, float top, float right, float bottom, float Tleft, float Ttop, float Tright, float Tbottom, DWORD color, PDIRECT3DTEXTURE9 pTexture = NULL, float fRotation = 0.0f, BOOL bBlend_One = FALSE);

/**
*	텍스처를 화면에 랜더링 한다.
*  디폴트 크기와 높이로 랜더링 하려면 반드시 텍스처를 읽을 때 높이와 넓이가 셋팅 되어 있는지 확인 하여야 한다.
*  
* \param pTexture      렌더링 할 텍스처 ( Dx9texture 가 아니라 CTexture 이다. )
* \param nX            랜더링 위치 X
* \param nY            랜더링 위치 Y
* \param nWidth        랜더링 할 텍스처 넓이 ( default = -1 ( 자신의 이미지 크기 ) )
* \param nHeight       랜더링 할 텍스처 높이 ( default = -1 ( 자신의 이미지 크기 ) )
* \param dwColorkey    컬러키
*/
void Render2DEx(CTexture* pTexture, int nX, int nY, int nWidth = -1, int nHeight = -1, DWORD dwColorkey = 0xffffffff );


extern bool KUset_bMsgAccept[3];


#endif //__KGAMESYS_H__INCLUDED_