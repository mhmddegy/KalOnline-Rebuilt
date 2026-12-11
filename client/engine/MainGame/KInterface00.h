#ifndef __KINTERFACE00_H__INCLUDED_
#define __KINTERFACE00_H__INCLUDED_

#pragma once

#include "Utility.h"
#include "HyperView.h"
#include "kgamesys.h"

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


//View_Pcroom_Event
class View_Pcroom_Event : public KHyperView
{				
public:
	View_Pcroom_Event() { OnCreate();}
	virtual ~View_Pcroom_Event() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Pcroom_Event();}

	void OnInit();
	void OnCancel() { Close();}
	void OnOK();
	void OnLink( LPCSTR szName, lisp::var param);
};

//View_Event_Kawibawibo
class View_Event_Kawibawibo : public KHyperView
{				
public:
	View_Event_Kawibawibo() { OnCreate();}
	virtual ~View_Event_Kawibawibo() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Event_Kawibawibo();}

	void OnInit();
	void OnCancel() { Close();}
	void OnDelete();
	void UpdateData();
	char* ProcessPacket( char* p);
	void OnLink( LPCSTR szName, lisp::var param);

public:
	BYTE m_byWincount;
	BYTE m_byWin;
};

//View_Event_Kawibawibo_Start
class View_Event_Kawibawibo_Start : public KHyperView
{				
public:
	View_Event_Kawibawibo_Start() { OnCreate();}
	virtual ~View_Event_Kawibawibo_Start() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Event_Kawibawibo_Start();}

	void OnInit();
	void OnDelete();
	void OnLink( LPCSTR szName, lisp::var param);
};

//View_Event_Kawibawibo_End
class View_Event_Kawibawibo_End : public KHyperView
{				
public:
	View_Event_Kawibawibo_End() { OnCreate();}
	virtual ~View_Event_Kawibawibo_End() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Event_Kawibawibo_End();}

	void OnInit();
	void OnDelete();
	char* ProcessPacket( char* p);
	void UpdateData();
	void OnLink( LPCSTR szName, lisp::var param);

public:
	BYTE m_byWin;
	BYTE m_byWincount;
};

//View_Event_Kawibawibo_Result
class View_Event_Kawibawibo_Result : public KHyperView
{				
public:
	View_Event_Kawibawibo_Result() { OnCreate();}
	virtual ~View_Event_Kawibawibo_Result() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Event_Kawibawibo_Result();}

	void OnInit();
	void OnDelete();
	char* ProcessPacket( char* p);
	void OnLink( LPCSTR szName, lisp::var param);

public:
	BYTE m_byWin;
	BYTE m_byWincount;
};


//View_Gamblingcard	sea 20051030
class View_Gamblingcard : public KHyperView
{				
public:
	View_Gamblingcard() { OnCreate();}
	virtual ~View_Gamblingcard() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Gamblingcard();}

	void OnInit();
	void OnCancel() { Close();}
	void OnDelete();
	void OnPaint();
	void OnImageLoad();
	void OnDrawCard(int x, int y, CTexture* pTexture, int nimage);	
	void OnDrawTexture(int x, int y, CTexture* pTexture, BOOL bButton, int nDis);
	void UpdateData();
	void OnSetCount(int ncount);
	char* ProcessPacket( char* p);
	void OnLink( LPCSTR szName, lisp::var param);
	int	 OnGetItemCount(int nItemNumber);

public:
	CTexture *Character_Image[3];
	CTexture *NPC_Image[3];
	CTexture *Card_Image[10];

	//	CItemInfo* m_vCashInfo;
	HFONT hFont, hOldFont;

	int m_nNpc_Card[2];
	int m_nChar_Card[2];
	int m_nJob;
	int m_nSequence;
	int m_before_Seq;	
	int m_nbatting_money;

	CPoint m_ptNPC;
	CPoint m_ptUser;


	enum
	{
		CARD_COUNTLIMIT = 10,
		ENTRY_FEE = 10,					//참가비
		FONT_HEIGHT = 15,
		MIN_CASH_COUNT =30,
		CARD_BUTTONIMAGE = 50,
		CARD_WIDTH = 32,
		CARD_HEIGHT = 100,
		FACE_WIDTH = 200,
		FACE_HEIGHT = 200,
		ITEM_NUM = 662,
	};
};


// sea 20051018
// 도박 시스템에서의 금전 교환
// 도박 시스템에서 처음 참여하여 NPC를 통하여 불러지며 자모전에서 금전으로 (자모전 ->금전)교환된다.
class View_ExchangeofMoney : public KHyperView
{				
public:
	View_ExchangeofMoney() { OnCreate();}
	virtual ~View_ExchangeofMoney() { OnDelete();}
	static KHyperView* CreateObject() { return new View_ExchangeofMoney();}

	void OnInit();
	void OnCancel() { Close();}
	void UpdateData();
	void OnDelete();
	void OnLink( LPCSTR szName, lisp::var varParameter);
	void OnSetType( BYTE byType);

public:
	int m_byType;
	int m_nchoice_button;
	int m_nCash;
};



//View_BlackJack
class View_BlackJack : public KHyperView
{				
public:
	View_BlackJack() { OnCreate();}
	virtual ~View_BlackJack() { OnDelete();}
	static KHyperView* CreateObject() { return new View_BlackJack();}

	void OnInit();
	void OnCancel() { Close();}
	void OnDelete();
	void OnPaint();	
	void OnImageLoad();
	void OnDrawCard(int x, int y, CTexture* pTexture, int nimage);	
	void OnDrawTexture(int x, int y, CTexture* pTexture, BOOL bButton, int nDis);
	void UpdateData();
	void OnSetCount(int ncount);
	int	 OnGetItemCount(int nItemNumber);
	char* ProcessPacket( char* p);
	void OnLink( LPCSTR szName, lisp::var param);

public:
	CTexture *Character_Image[3];
	CTexture *NPC_Image[3];

	CTexture *Card_Image[10];

	//	CItemInfo* m_vCashInfo;
	HFONT hFont, hOldFont;

	int m_nNpc_Card[12];
	int m_nChar_Card[12];
	int m_nJob;
	int m_nSequence;
	int m_before_Seq;
	int m_nbatting_money;	
	int m_nNpc_Sum;
	int m_nUser_Sum;
	int m_nNPC_CardNum;
	int m_nUser_CardNum;

	CPoint m_ptNPC;
	CPoint m_ptUser;

	BYTE byResult;

	enum
	{
		CARD_COUNTLIMIT = 10,
		CARD_RECIVELIMIT = 12,		
		FONT_HEIGHT = 15,		
		CARD_BUTTONIMAGE = 50,
		CARD_WIDTH = 32,
		CARD_HEIGHT = 100,
		ENTRY_FEE = 100,			// 게임참가비
		MIN_CASH_COUNT =100,
		FACE_WIDTH = 200,
		FACE_HEIGHT = 200,
		ITEM_NUM = 662,
	};
};


//View_Recommended_Event
class View_Recommended_Event : public KHyperView
{				
public:
	View_Recommended_Event() { OnCreate();}
	virtual ~View_Recommended_Event() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Recommended_Event();}

	void OnInit();
	void OnCancel() { Close();}
	void OnDelete();
	void OnOK();
	void UpdateData();	
};


//View_Redistribution
class View_Redistribution : public KHyperView
{				
public:
	View_Redistribution() { OnCreate();}
	virtual ~View_Redistribution() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Redistribution();}

	void OnInit();
	void OnCancel() { Close();}
	void OnDelete();
	void OnLink( LPCSTR szName, lisp::var param);
};

//View_RedistributionBar
class View_RedistributionBar : public KHyperView
{				
public:
	View_RedistributionBar() { OnCreate();}
	virtual ~View_RedistributionBar() { OnDelete();}
	static KHyperView* CreateObject() { return new View_RedistributionBar();}

	void OnInit();
	void OnCancel() { Close();}
	void OnDelete();
	void OnPaint();
	void UpdateData();

public:
	HyperElement::CProgressBar	*m_pProgressBar;
	int m_nTime;
	float m_fMaxProgress;
	BYTE m_byType;
	BOOL m_bClose;
};


//View_ReSetSkill
class View_ReSetSkill : public KHyperView
{				
public:
	View_ReSetSkill() { OnCreate();}
	virtual ~View_ReSetSkill() { OnDelete();}
	static KHyperView* CreateObject() { return new View_ReSetSkill();}

	void OnInit();	
	void OnCancel();
	void OnLink( LPCSTR szName, lisp::var varParameter);
};

//View_ReSetSkill_Select
class View_ReSetSkill_Select : public KHyperView
{				
public:
	View_ReSetSkill_Select() { OnCreate();}
	virtual ~View_ReSetSkill_Select() { OnDelete();}
	static KHyperView* CreateObject() { return new View_ReSetSkill_Select();}

	void OnInit();
	void UpdateData();
	void OnDelete();
	void OnLink( LPCSTR szName, lisp::var varParameter);
	void OnCancel();	

public:
	enum { MAX_LIST = 20,};
	BYTE m_bySkill[MAX_LIST];
	int m_nGrade;
	int m_nGrade1;
};

//View_ReSetSkillBar
class View_ReSetSkillBar : public KHyperView
{				
public:
	View_ReSetSkillBar() { OnCreate();}
	virtual ~View_ReSetSkillBar() { OnDelete();}
	static KHyperView* CreateObject() { return new View_ReSetSkillBar();}

	void OnInit();
	void OnCancel() { Close();}
	void OnDelete();
	void OnSetType( BYTE byType);
	void UpdateData();
	void OnPaint();

public:
	HyperElement::CProgressBar	*m_pProgressBar;
	int m_nTime;
	float m_fMaxProgress;
	BYTE m_bySkill;
	BOOL m_bClose;
};


// view_changeGrade Script
// sea 20050913
// 전직의 돌
// 전직의 돌에 대한 설명
// 기획팀에서 보내줄 내용... 현재는 사용안함 
class View_ChangeGrade : public KHyperView
{
public:
	View_ChangeGrade() { OnCreate();}
	virtual ~View_ChangeGrade() { OnDelete(); }
	static KHyperView* CreateObject() { return new View_ChangeGrade();}

	void OnInit();
	void OnCancel();
	void OnLink( LPCSTR szName, lisp::var varParameter);	
};

// view_changeGrade SeValidateQuickslotlect
// sea 20050914
// 전직의 돌
// 2차 전직을 바꿀수 있다. (직업을 바꿀수 있다)
class View_ChangeGrade_Select : public KHyperView
{
public:
	View_ChangeGrade_Select() { OnCreate();}
	virtual ~View_ChangeGrade_Select() { OnDelete(); }
	static KHyperView* CreateObject() { return new View_ChangeGrade_Select();}

	void OnInit();
	void OnCancel();	
	void OnLink( LPCSTR szName, lisp::var varParameter);
	void UpdateData();
	void OnDelete();		
	int OnChoiceGrade(int nGrade);
public:
	enum
	{
		GRADE_1 = 7,
		GRADE_2 = 11,
	};	

	KMacro::CJobSystem *m_pJobSys;
};


// View_ResetSkillofHighergrade
// sea 20051012
// 상급 기회의 돌 
// 상급 기회의 돌은 캐릭터의 기숭르 초기화 시켜 줍니다. 

class View_ResetSkillofHighergrade : public KHyperView
{
public:
	View_ResetSkillofHighergrade() { OnCreate();}
	virtual ~View_ResetSkillofHighergrade() { OnDelete(); }
	static KHyperView* CreateObject() { return new View_ResetSkillofHighergrade();}

	void OnInit();
	void OnCancel();
	void OnDelete();
	void OnLink( LPCSTR szName, lisp::var varParameter);	
};

//View_Char_Move
class View_Char_Move : public KHyperView
{				
public:
	View_Char_Move() { OnCreate();}
	virtual ~View_Char_Move() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Char_Move();}

	void OnInit();
	void OnLink( LPCSTR szName, lisp::var varParameter);
};

//View_Testserver_Warning
class View_Testserver_Warning : public KHyperView
{				
public:

	View_Testserver_Warning() { m_pTexture = NULL; OnCreate();}
	virtual ~View_Testserver_Warning() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Testserver_Warning();}


	void OnInit();
	void OnCancel();
	void OnDelete();	
	void OnLink( LPCSTR szName, lisp::var param);
	void OnPaint();

public:
	BOOL		m_bSleep;
	CTexture*	m_pTexture;
};

//View_Notice_Window
class View_Notice_Window : public KHyperView
{				
public:
	View_Notice_Window() { OnCreate();}
	virtual ~View_Notice_Window() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Notice_Window();}


	void OnInit();
	void OnCancel();
	void OnDelete();
	void OnLink( LPCSTR szName, lisp::var param);
	void NextWindow();
	BOOL NoticeRead();	

public:
	BOOL m_bStart;
};

class CNameList
{
public:
	char szGuildName[LEN_GUILDNAME + 1];
	char szName_A[LEN_PLAYERNAME + 1];
	char szName_B[LEN_PLAYERNAME + 1];
};

//View_PKBulletin
class View_PKBulletin : public KHyperView
{				
public:
	View_PKBulletin() { OnCreate();}
	virtual ~View_PKBulletin() { OnDelete();}
	static KHyperView* CreateObject() { return new View_PKBulletin();}

	void OnInit();
	void OnCancel() { Close();}
	void OnDelete();
	void OnLink( LPCSTR szName, lisp::var varParameter);
	char* ProcessPacket( char* p);
	void UpdateData();

public:
	HyperElement::CProgressBar	*m_pProgressBar;
	int m_nTime;
	float m_fMaxProgress;
	BYTE m_bySkill;
	BOOL m_bClose;
};

//View_CastleWarBar
class View_CastleWarBar : public KHyperView
{				
public:
	View_CastleWarBar() { OnCreate();}
	virtual ~View_CastleWarBar() { OnDelete();}
	static KHyperView* CreateObject() { return new View_CastleWarBar();}

	void OnInit();
	void OnDelete();
	void OnCancel()	{ Close(); }
	void OnLink( LPCSTR szName, lisp::var param);
	void UpdateData();
	void OnSetType( BYTE byType);
	void OnPaint();

public:
	HyperElement::CProgressBar	*m_pProgressBar;
	int m_nTime;
	float m_fMaxProgress;
	BYTE m_bySkill;
	BOOL m_bClose;
};


//View_ScreenInfo
class View_ScreenInfo : public KHyperView
{				
public:
	View_ScreenInfo() { OnCreate();}
	virtual ~View_ScreenInfo() { OnDelete();}
	static KHyperView* CreateObject() { return new View_ScreenInfo();}

	void OnInit();	
	void OnCancel();
	void OnPaint();	
	void UpdateData();
	void OnSetType( BYTE byType);	
	void SetLine( LPCTSTR lpStr);

public:
	enum
	{
		BLUE = 0,
		RED = 1,
		ETC = 2,
		TIME_RED = 3,		// 시나리오3 용 메세지 탑 붕괴시 
		WHITE = 4,		// 천하타설 이벤트용 메세지 sea 20061120
		NOTICE = 5,
		TIME_BLUE = 6,
	};	

	DWORD m_nCompareTime;
	DWORD m_nTime[3];
	BOOL m_bShowLine[3];
	BYTE m_byType;
	DWORD m_dwColor;
};

//View_Blessing
class View_Blessing : public KHyperView
{				
public:
	View_Blessing() { OnCreate();}
	virtual ~View_Blessing() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Blessing();}

	void OnInit();
	void OnDelete();
	void OnCancel()	{ Close(); }	
	void OnLink( LPCSTR szName, lisp::var param);
	void UpdateData();
	void OnSetType( BYTE byType);
	void OnMessage( int nType, CControl* pFrom);

public:
	int m_nTime;
	BYTE m_byType;
};

//View_ChangeName_MSG
class View_ChangeName_MSG : public KHyperView
{				
public:
	View_ChangeName_MSG() { OnCreate();}
	virtual ~View_ChangeName_MSG() { OnDelete();}
	static KHyperView* CreateObject() { return new View_ChangeName_MSG();}

	void OnInit();
	void OnDelete();
	void OnCancel()	{}
	void OnKeyDown(UINT nChar)	{}
	void OnLink( LPCSTR szName, lisp::var param);
	void UpdateData();
	void OnSetType( BYTE byType);
	void SetMsg( const char* p, BOOL bSuccess);

public:
	BYTE m_byType;
	std::string m_strNewName;
};

//View_ChangeName
class View_ChangeName : public KHyperView
{				
public:
	View_ChangeName() { OnCreate();}
	virtual ~View_ChangeName() { OnDelete();}
	static KHyperView* CreateObject() { return new View_ChangeName();}

	void OnInit();
	void OnCancel()	{}
	void OnLink( LPCSTR szName, lisp::var param);
	void UpdateData();
	void OnSetType( BYTE byType);

public:
	BYTE m_byType;
};


// View_DiceEvent_Select
class View_DiceEvent_Select : public KHyperView
{				
public:
	View_DiceEvent_Select() { OnCreate();}
	virtual ~View_DiceEvent_Select() { OnDelete();}
	static KHyperView* CreateObject() { return new View_DiceEvent_Select();}

	void OnInit();
	void OnDelete();
	void OnLink( LPCSTR szName, lisp::var param);

public:
	BYTE m_byCoin;
};

// View_DiceEvent_Result
class View_DiceEvent_Result : public KHyperView
{				
public:
	View_DiceEvent_Result() { OnCreate();}
	virtual ~View_DiceEvent_Result() { OnDelete();}
	static KHyperView* CreateObject() { return new View_DiceEvent_Result();}

	void OnInit();
	void OnDelete();
	void OnLink( LPCSTR szName, lisp::var param);
	void OnPaint();
	char* ProcessPacket( char* p);
	void OnSetType( BYTE byType);

public:
	CTexture* m_pTexture_One;
	CTexture* m_pTexture_Two;
};

/***************************************************************************************************
sea 20061207 천하타설 이벤트 수정 
현재 갯수와 남은 개수 Display 
***************************************************************************************************/


// View_Event_FallSnow
class View_Event_FallSnow : public KHyperView
{				
public:
	View_Event_FallSnow() { OnCreate();}
	virtual ~View_Event_FallSnow() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Event_FallSnow();}

	void OnInit();
	void OnDelete();
	//	void OnLink( LPCSTR szName, lisp::var param);
	void UpdateData();
	char* ProcessPacket( char* p);
	//	void OnSetType( BYTE byType);

public:
	int m_nNow;		// 현재의 개수 
	int m_nMore;	// 남은 개수 
};


#endif //__KINTERFACE00_H__INCLUDED_