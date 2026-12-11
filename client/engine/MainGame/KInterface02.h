#ifndef __KINTERFACE02_H__INCLUDED_
#define __KINTERFACE02_H__INCLUDED_

#pragma once

#include "Utility.h"
#include "HyperView.h"
#include "kgamesys.h"
#include "kgamesysex.h"

#include "lisp.h"
#include "Editor.h"
#include "CControlEX.h"
#include "KControl.h"
#include "HyperElement.h"
#include "Control.h"

class CControl;

#define SAFE_LISTSEL( name, index)		\
	HyperElement::CList* name = (HyperElement::CList*) FindElement( #name); \
	if( name)							\
		name->SetCurSel( index)

#define SAFE_LISTGET( name, index)		\
	HyperElement::CList* name = (HyperElement::CList*) FindElement( #name); \
	if( name && ( name->GetCurSel() != -1) )								\
		index = name->GetCurSel()
///////////////////////////////////////////////////////////////////////////////
//View_GraphicsOption
class View_GraphicsOption : public KHyperView
{			
public:

	View_GraphicsOption() { OnCreate();}
	virtual ~View_GraphicsOption() { OnDelete();}
	static KHyperView* CreateObject() { return new View_GraphicsOption();}

    void OnInit();
	void OnMessage( int nType, CControl* pFrom);
	void OnOK();
	void OnCancel();	
	void OnLink( LPCTSTR szName, lisp::var var);
	void OnPaint();

	void OnApply();

public:
	KSetting::t_op m_opPrev;
	KSetting::t_op m_opEdit;
};

//View_SoundOption
class View_SoundOption : public KHyperView
{			
public:
	View_SoundOption() { OnCreate();}
	virtual ~View_SoundOption() { OnDelete();}
	static KHyperView* CreateObject() { return new View_SoundOption();}

	void OnInit();
	void OnMessage( int nType, CControl* pFrom);	
	void OnOK();	

public:
	KSetting::t_op m_opPrev;
	KSetting::t_op m_opEdit;
};

//View_GameEtcOption
class View_GameEtcOption : public KHyperView
{			
public:
	View_GameEtcOption() { OnCreate();}
	virtual ~View_GameEtcOption() { OnDelete();}
	static KHyperView* CreateObject() { return new View_GameEtcOption();}

	void OnInit();

	void OnMessage( int nType, CControl* pFrom);	

	void OnOK();

public:
	KSetting::t_op m_opPrev;
	KSetting::t_op m_opEdit;
};

//View_EnchantItem
class View_EnchantItem : public KHyperView
{			
public:
	View_EnchantItem() { OnCreate();}
	virtual ~View_EnchantItem() { OnDelete();}
	static KHyperView* CreateObject() { return new View_EnchantItem();}

	virtual void OnInit();
	void OnMove(POINT ptWindow)	{}

	void OnCancel()			{}
	void OnMouseMove()		{}
	void OnLButtonDown()	{}
	void OnLButtonUp()		{}
	void OnRButtonDown()	{}
	void OnRButtonUp()		{}
	void OnMButtonDown()	{}
	void OnMButtonUp()		{}
	void OnDelete();
	void OnPaint();
	void OnSetType( BYTE byType);

	void SetIID(int iidCharm,int iidTarget);

public:
	enum
	{
		ENCHANT					= 0,
		PROTECTENCHANT			= 1,
		WEAPON_UPGRADE_DESTROY	= 2,
		WEAPON_UPGRADE_RATEUP	= 3,
		WEAPON_UPGRADE_LEVEL	= 4,
		ITEM_MIXING		= 5,

	};

	HyperElement::CProgressBar	*m_pProgressBar;
	float						m_progress;
	int							m_iidCharm;
	int							m_iidTarget;
	bool						m_bEnchanted;
	BYTE						m_byType;
};


//View_MoveItem
class View_MoveItem : public KHyperView
{			
public:
	View_MoveItem() { OnCreate();}
	virtual ~View_MoveItem() { OnDelete();}
	static KHyperView* CreateObject() { return new View_MoveItem();}
	
	void OnMessage( int nType, CControl* pFrom);	
	void OnLink( LPCTSTR szName, lisp::var varParameter);
	void OnOK();
	void OnCancel();
	BOOL IsTransform();

	void ValidateCount( BOOL bUpdateEdit = TRUE);
	void Set( int nType, int nIID, int nItemIndex, int nMaxCount);

public:
	int m_nCount;
	int m_nMaxCount;
	int m_nType;
	int m_nItemIndex;
	int m_nIID;
};

//View_CookingList
class View_CookingList : public KHyperView
{			
public:
	View_CookingList() { OnCreate();}
	virtual ~View_CookingList() { OnDelete();}
	static KHyperView* CreateObject() { return new View_CookingList();}

	void OnInit();
	void UpdateData();	
	void OnOK();
	void OnCancel() { Close(); }
	void OnLink( LPCSTR szName, lisp::var param);
	void OnSetType( BYTE byType) ;
	void OnMessage( int nType, CControl* pFrom);
	void ValidateCount();

public:
	typedef struct
	{
		int nIndex;
		int nMoney;
	} t_Table;

	BYTE m_byType;
	BYTE m_byCount;
	t_Table  m_nTable[2][7];
	int  m_nCount;
};

//View_Production_Bar
class View_Production_Bar : public KHyperView
{			
public:
	View_Production_Bar() { OnCreate();}
	virtual ~View_Production_Bar() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Production_Bar();}

	void OnInit();
	void OnDelete();	
	void OnCancel();
	void OnLink( LPCTSTR szName, lisp::var var);
	void UpdateData();
	void OnPaint();
	void UpdataProgress();
	void OnSetType( BYTE byType);
	void SetTime( BYTE byTime);

public:
	HyperElement::CProgressBar	*m_pProgressBar;
	int m_nTime;
	float m_fMaxProgress;
	BYTE m_byType;
	BOOL m_bStart;

	// 이벤트성으로 만들어 놓은 금복주머니, 은복주머니다. 지금은 경험치 복구 아이템을 사용할때 경험치 보존으로 쓰인다.
	int m_nTemp0;
};

//View_Skill
class View_Skill : public KHyperView
{			
public:
	View_Skill() { OnCreate();}
	virtual ~View_Skill() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Skill();}

	void OnInit();
	void OnCancel() { Close();}
	void UpdateData();
	void CreateSlots( POINT pt, CControlEx::CSlot vSlot[], int nKind);	
	void SetBaldongMacro( BYTE byClass, DWORD dwIndex);
	void SetJukyongMacro( BYTE byClass, DWORD dwIndex);
	void SetHangdongMacro( BYTE byClass, DWORD dwIndex);
	void ClearIt();


	void OnApply();

public:

	enum 
    { 
		SLOT_COUNT = 12,    //@ 슬롯 수?
		BORDER = 2,         //@ 외곽 2?
		SLOTX = 6,          //@ 슬롯 X 축 개수
		SLOTY = 9,          //@ 슬롯 Y 축 개수
		PAGE = 5            //@ 보여지는 Y축 슬롯 개수


	};

	int m_nBaldong;         //@ 발동 수?
	int m_nJukyong;         //@ 적용 수?
	int m_nHangdong;        //@ 행동 수?

	CControlEx::CSlot m_vBaldong[ SLOTX * SLOTY];   //@ 발동 슬롯
	CControlEx::CSlot m_vJukyong[ SLOTX * SLOTY];   //@ 적용 슬롯
	CControlEx::CSlot m_vHangdong[ SLOTX * SLOTY];	//@ 행동 슬롯

	CControlEx::CTab m_tab;                         //@ 모든 슬롯을 담는 텝
	CControlEx::CScrollFrame m_BaldongFrame;        //@ 발동 슬롯을 스크롤 시키기 위한 프레임
	CControlEx::CScrollFrame m_JukyongFrame;        //@ 적용 슬롯을 스크롤 시키기 위한 프레임
	CControlEx::CScrollFrame m_HangdongFrame;       //@ 행동 슬롯을 스크롤 시키기 위한 프레임
};

//View_Transform
class View_Transform : public KHyperView
{			
public:
	View_Transform() { OnCreate();}
	virtual ~View_Transform() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Transform();}

	void OnInit();
	void OnCancel() { Close();}
	void UpdateData();
	void CreateSlots( POINT pt, CControlEx::CSlot vSlot[], int nKind);	
	void SetSkillMacro( BYTE byClass, DWORD dwIndex);
	void ClearIt();

	void OnApply();


public:
	enum { 
		BORDER = 2,
		SLOTX = 4,
		SLOTY = 2,
		MAX_SKILL = 9
	};
	int m_nSkill;
	CControlEx::CSlot m_vSkill[ SLOTX * SLOTY];
	CControlEx::CSlot m_vTransform[ 3];
};

//View_ChangeFace
class View_ChangeFace : public KHyperView
{			
public:
	View_ChangeFace() { OnCreate();}
	virtual ~View_ChangeFace() { OnDelete();}
	static KHyperView* CreateObject() { return new View_ChangeFace();}

	void OnInit();
	void OnLink( LPCSTR szName, lisp::var param);
	void OnCancel();
	void EndChangeFace();
	void OnDelete();
	void SetCharInfo( CGameTarget* pTarget);
	void OnOffHelmet( BOOL bOn);

public:
	enum 
	{
		MAX_SHAPE = 6,
		EDITABLE_SHAPE_COUNT = 2
	};
	int m_vShape_Save[ EDITABLE_SHAPE_COUNT];
	int m_vShape[ EDITABLE_SHAPE_COUNT];
	int m_nPID;
	int m_nHelmet;
	CGameTarget* m_pUser;
};

//View_Limit18Warning
class View_Limit18Warning : public KHyperView
{			
public:
	View_Limit18Warning() { OnCreate();}
	virtual ~View_Limit18Warning() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Limit18Warning();}

	void OnInit();
	void OnCancel() {}
public:
	CGameTarget* m_pUser;
};

//View_BillingInfo
class View_BillingInfo : public KHyperView
{			
public:
	View_BillingInfo() { OnCreate();}
	virtual ~View_BillingInfo() { OnDelete();}
	static KHyperView* CreateObject() { return new View_BillingInfo();}

	void OnInit();
	void OnCancel() {}	
};


//- sea 2006-02-02	2006-02-08 수정 ---------------------------------------------------------------------------------------

class View_GuideBook : public KHyperView
{				
public:
	View_GuideBook() { OnCreate();}
	virtual ~View_GuideBook() { OnDelete();}
	static KHyperView* CreateObject() { return new View_GuideBook();}

	void OnInit();
	void OnCancel() { Close();}
	void OnDelete();	
	void UpdateData();	
	void OnPaint();
	void LoadData();
	void CreateTab();
	void OnSetType( BYTE byType);
	void OnLink( LPCSTR szName, lisp::var param);
	int OnGetItemCount(int nItemNumber);

public:		

	BYTE guide_level;		// 초보자 가이드의 레벨 	
	int m_nBeforePage;
	int m_nPageCount;
	int m_nTapCount;
	HyperElement::CList* m_pGuideList;

	CControlEx::CTab m_guidetab;
	CControlEx::CScrollFrame m_SystemFrame;
	CControlEx::CScrollFrame m_MonsterFrame;
	CControlEx::CScrollFrame m_orderFrame;
	CControlEx::CScrollFrame m_QuestFrame;

	enum
	{
		LEVEL_MIN = 1,
		LEVEL_MAX  = 20,
		OFFSETX = 5,
		OFFSETY = 5,
		BORDER = 1,
		SLOTX = 6,
		SLOTY_NORMAL = 12,
		SLOTY_QUEST = 12,
		WEARSLOT = 13,
		PAGE = 4,
		LINE = 1,
		SCROLLOFFSET = 2,
		FRAME_WIDTH = 240,	
		FRAME_HEIGHT = 150,

	};

};

//--------------------------------------------------------------------------------------------------------------//
// View_CookUpBoard
//--------------------------------------------------------------------------------------------------------------//
//- sea 2006_03_21  통합 제작 시스템---------------------------------------------------------------------------------------

class View_CookUpBoard : public KHyperView
{			
public:
	View_CookUpBoard() { OnCreate();}
	virtual ~View_CookUpBoard() { OnDelete();}
	static KHyperView* CreateObject() { return new View_CookUpBoard();}

	void OnInit();
	void OnCancel() { Close(); }
	void OnDelete();

	void UpdateData();		
	void OnLink( LPCSTR szName, lisp::var param);
	void OnMessage( int nType, CControl* pFrom);		// 클릭할때의 메세지 받아와서 창띄우기
	void OnSetType( BYTE byType) ;			// 요리인지 비약인지 특성 정하기 
	void OnSetCount(int ncount);			// 카운트의 갯수를 받아오기 위해서 	
	
	void Setting_Data();		// 기본적인 데이타 셋팅 
	void Setting_Table();		// 테이블의 필요한 데이타 설정 
	void Reset_Data();	// 모든 데이타를 리셋 한다. 
	void Display_Table(BOOL bDis);	// 목록 리스트 보여주기 
	void Selchange_ListControl( int nType, CControl* pFrom);		// 선택한 리스트의 콘트롤 

	int GetCountOfItemIndex( int nIndex );			// 현재 유저가 가지고 있는 아이템의인덱스로 갯수를 가져 오기 
	int Made_MaxCount(int nSel );		// 만들수 있는 최대 개수
	void Revision_Count(int nSel, int nCount, BOOL bope  );		// 아이템 값을 수정 
	void Apply_Cooking();		// 요리 제작하기 
	void OnSelClear();
	

public:
	typedef struct {
		int nSelCount[10];			// 각 셀의 데이타	나중에 안쓰면 지우기	
		int nList_CatalogMsg[10];	//리스트 목록의 메세지 
		int nMadeItemIndex[10];			// 만들어질 아이템의 번호 
		int nListMax;				// 리스트의 최대 개수
		int nProduction_Cost[10];	// 제작 비용 
	} t_CatalogTabel;

	typedef struct {
        int nIndex[10];
		int nCount[10];
		int nListMax;
	} t_BasicTable;


public:

	// 테이블 컨트롤
	int GetCountForIndex( t_BasicTable tTable, int nIndex);	

public:

	// 리스트 컨트롤 
	HyperElement::CList* pCookList;
	HyperElement::CList* pCookCountList;
	HyperElement::CList* pItemList;
	HyperElement::CList* pItemCountList;
	HyperElement::CList* pMsgList;

	BYTE m_byType;	// 요리인지 비약인지 선택 
	
	int  m_nCookMax;		// 리스트의 열수 
	int  m_nItemMax;		// 아이템리스트의 열수

	int m_nMoney;
	int m_nNeedMoney;

	int m_nSelCount;
	
	t_CatalogTabel t_CookList;			// 요리 목록 리스트 
	t_BasicTable t_CookCount;		// 요리 목록 카운트 리스트 
	t_BasicTable t_ItemList;		// 아이템 리스트		

	enum Control_Msg
	{
		PVPERROR_MSG	=	535,
		DISPLAY_MSG		=	1242,
		PRODUCTION_MSG	=	1249,
		COUNTERROR_MSG	=	1250,
		
	};
	enum List_count
	{
		ITEMLIST_COOK	=	3,
		ITEMLIST_POTIONS=	4,
		CATALOG_POTIONS	=	6,
		CATALOG_COOK	=	7,
        
	};

	enum 
	{
		SETTYPE		=	3,
		DEMON_BLOOD =	4,
		MONEY_INDEX	=	31,
	};

	enum Item_Total
	{
		COST_COOK1	= 10,
		COST_COOK2	= 100,
		COST_COOK3	= 200,

		MACKEREL	= 239,
		SALMON		 = 240,
		EEL		= 241,
		COOK_MADEINDEX	 = 266, 
		COOK_CATALOGMSG = 322, 

		DEMONS_BLOOD	= 443,
		BLOODFISH	= 446,
		SPEEDMEDICINE	= 447,

		COST_POTIONS	= 500,
		COST_COOK4	=1000,
		POTIONS_MSG	= 1243,
	};

};

//***********************************************************************************************//
// - 2006-04-11 ----------------------------------------------------------------------------
// sea MixingForItem
// 세부 사항 : 아이템 목록 
// 주의점 : 아이템 목록을 만들어서 비교한다. 
//***********************************************************************************************//
class MixingForItem
{
public:
	MixingForItem() : nMainWeapon(0), nSuvWeapon(0), nSuvItem(0), bDef(FALSE){}
	std::string	m_strLine;
	int			nMainWeapon;
	int			nSuvWeapon;
	int			nSuvItem;
	BOOL		bDef;
};
typedef std::vector< MixingForItem> t_MixingForItem;

//***********************************************************************************************//
// - 2006-04-11 ----------------------------------------------------------------------------
// sea  View_ItemMixing
// 세부 사항 : 아이템 조합 시스템
// 주의점 :
//***********************************************************************************************//
class View_ItemMixing : public KHyperView
{				
public:
	View_ItemMixing() { OnCreate();}
	virtual ~View_ItemMixing() { OnDelete();}
	static KHyperView* CreateObject() { return new View_ItemMixing();}

	void OnInit();
	void OnCancel() { Close();}
	void OnMessage( int nType, CControl* pFrom); // 메세지 부분에 선택 색깔이 안나오도록 하기 위해서 
	void OnDelete();	
	void UpdateData();	
	void OnPaint();
	void OnLink( LPCSTR szName, lisp::var param);
	void OnSetType( BYTE byType);								// 무기 생성과 무기 강화 구분

	void Made_ItemMixing();										// 아이템 조합 비교 데이타 리스트 만들기 
	int Chk_ItemClass( KMacro::CItem *pItem);					// 아이템 속성 체크 
	BOOL Chk_ItemOverlap( KMacro::CItem *pItem, int nNum);		// 중복 아이템 체크 
	BOOL Is_Stone(int nIndex);									// 속성의 돌 체크 		

	void Create_ShapeOfSlot( int nSlot, float x, float y);		// 슬롯의 모양 만들기 (속성 지정)
	void ClearSlot();											// 슬로의 데이타 지우기 
	void Clear_DataOfSlot(int nSlot);
	
	void Send_Data();
	void IS_SendData();	
	void SettingSlot();
	void SettingTable( int nSlot,KMacro::CItem *pItemDB, CItemInfo* pItemInfo, int ntype);
	

public:		
	HyperElement::CList* m_listPos;
	HyperElement::CList* m_listMade;

	t_MixingForItem m_vItemMixingList;	
	BOOL			m_bStone[2];			// 돌 2개가 다 찼는지 확인하기 위해서 
	int				m_nType;				// 무기 강화, 무기 생성
	int				m_nGradeType;			// 무기 강화 단계 

	typedef struct {		
		bool bUse;
		int nIID;
		int nLevel;
		int nClass;
		int nKind;
		int nIndex;
	} t_ItemTable;

	typedef struct {	
		int nIID;
		KMacro::CItem* pItemDB;
	} t_SendTable;


	t_ItemTable m_tItemData[5];
	t_SendTable m_tSendData[5];

	enum type{
		ITEM_UP = 0, 
		ITEM_NEW = 1,
	};

	enum layout {
		OFFSETX = 60,
		OFFSETY = 130,
		BORDER = 41,
		SLOTX = 6
	};

	enum WearSlotID {
		MAIN_WEAPON = 0,
		SUV_WEAPON	 = 1,
		SUV_DEFENSE = 2,
		MAIN_MATERIAL = 3, 
		SUV_MATERIAL = 4,
		SLOTMAX = 5,

		MAIN_ITEM	= 10, 
		SUV_ITEM	= 20,
	};


	enum Etc{
		WEAPON_NEEDCOUNT	=5,

		LIST_MAXCOUNT		=9,
		MONEY_INDEX			=31,

		MSG_ERRORMONEY		=157,

		ITEM_STONE0			=895,
		ITEM_STONE1			=904,			
		ITEM_STONE2			=905,
		ITEM_WEAPON			=906,

// 유료아이템추가 
		ITEM_STONE3			=1166,				// 신비석 혈마석 추가 
		ITEM_STONE4			=1167,
		ITEM_WEAPON2		= 1168,			// 유로아이템 추가로 인덱스 추가 		

		MSG_CONTENT0		=1256,
		MSG_CONTENT1		=1259,

		MSG_YESORNO			=1270,
		MSG_BEEFUP			=1272,
		MSG_MADENEW			=1273,
		MSG_FAILE			=1274,
		MSG_ERRORITEM		=1275,
		MSG_MAINITEM		=1276,
		MSG_ERRORCONDITION	=1277,

		MONEY_BEEFUP		=30000,
		MONEY_MADENEW		=70000,
	};

	CControlEx::CSlot m_vItemSlot[ SLOTMAX];
	CControlEx::CSlot m_vMainSlot;
};

class View_ItemMixing_Table : public KHyperView
{				
public:
	View_ItemMixing_Table() { OnCreate();}
	virtual ~View_ItemMixing_Table() { OnDelete();}
	static KHyperView* CreateObject() { return new View_ItemMixing_Table();}

	void OnInit();
	void OnCancel() { Close();}
	void OnMessage( int nType, CControl* pFrom);		// 메세지 부분에 선택 색깔이 안나오도록 하기 위해서 	
	void UpdateData();	

public:		

	HyperElement::CList* m_listmsg[12];


	enum Script{
		LIST_COUNT = 10,
	};

};












#endif //__KINTERFACE02_H__INCLUDED_
