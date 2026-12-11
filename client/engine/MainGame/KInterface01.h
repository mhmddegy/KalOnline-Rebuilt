#ifndef __KINTERFACE01_H__INCLUDED_
#define __KINTERFACE01_H__INCLUDED_

#pragma once

#include "Utility.h"
#include "HyperView.h"
#include "kgamesys.h"
#include "kgamesysEX.h"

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
//View_Event_MasterName
class View_Event_MasterName : public KHyperView
{			
public:
	View_Event_MasterName() { OnCreate();}
	virtual ~View_Event_MasterName() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Event_MasterName();}

	void OnInit();
	void OnCancel() { Close();}
	void OnDelete();
	void OnOK();
	void UpdateData();
};


//View_MasterPeople

class View_MasterPeople : public KHyperView
{			
public:
	View_MasterPeople() { OnCreate();}
	virtual ~View_MasterPeople() { OnDelete();}
	static KHyperView* CreateObject() { return new View_MasterPeople();}

	void OnInit();
	void OnCancel() { Close();}	
	void UpdateData();
	char* ProcessPacket( char* p);
	void OnMessage( int nType, CControl* pFrom);
	void OnLink( LPCSTR szName, lisp::var param);
	void OnSetType( BYTE byType);	
	void SetList();

public:
	BYTE m_byType;
};



//View_MasterNotice

class View_MasterNotice : public KHyperView
{			
public:
	View_MasterNotice() { OnCreate();}
	virtual ~View_MasterNotice() { OnDelete();}
	static KHyperView* CreateObject() { return new View_MasterNotice();}

	void OnInit();
	void OnCancel() { Close();}	
	void UpdateData();
	char* ProcessPacket( char* p);	
	void OnLink( LPCSTR szName, lisp::var param);
	void OnSetType( BYTE byType);	
	void ChangeNotice();

public:
	BYTE m_byType;
	BOOL m_bChangeNotice;
};


//View_MasterKick
class View_MasterKick : public KHyperView
{			
public:
	View_MasterKick() { OnCreate();}
	virtual ~View_MasterKick() { OnDelete();}
	static KHyperView* CreateObject() { return new View_MasterKick();}

	void OnInit();
	void OnCancel() { Close();}	
	void UpdateData();	
	void OnLink( LPCSTR szName, lisp::var param);
};

//View_CreateFlag
class View_CreateFlag : public KHyperView
{			
public:
	View_CreateFlag() { OnCreate();}
	virtual ~View_CreateFlag() { OnDelete();}
	static KHyperView* CreateObject() { return new View_CreateFlag();}

	void OnInit();
	void UpdateData();
	void OnMessage( int nType, CControl* pFrom);
	void OnPaint();
	void OnLink( LPCSTR szName, lisp::var param);
	void OnDelete();
	char* ProcessPacket( char* p);		
	void OnSetType( BYTE byType);	
	void SelectState();

public:
	enum
	{
		EDGE_NUM = 10,
		GROUND_NUM = 10,
		CREST_NUM = 20,
		EDGE_SIZE_WIDTH = 128,
		EDGE_SIZE_HEIGHT = 256,

		GROUND_SIZE_WIDTH = 128,
		GROUND_SIZE_HEIGHT = 256,

		CREST_SIZE_WIDTH = 128,
		CREST_SIZE_HEIGHT = 212//220
	};

	CTexture*	m_pTexture_edge;
	CTexture*	m_pTexture_ground;
	CTexture*	m_pTexture_crest[CREST_NUM];
	int			m_nSelect_edge;
	int			m_nSelect_ground;
	int			m_nSelect_crest;
	int			m_nViewState;
	BYTE		m_byCheck_crest[CREST_NUM];
};

//View_WeaponUpGrade

class View_WeaponUpGrade : public KHyperView
{			
public:
	View_WeaponUpGrade() { OnCreate();}
	virtual ~View_WeaponUpGrade() { OnDelete();}
	static KHyperView* CreateObject() { return new View_WeaponUpGrade();}

	void OnInit();
	void OnDelete();
	void UpdateData();
	void OnMessage( int nMessageID, CControl* pCtrl);
	void OnLink( LPCSTR szName, lisp::var param);
	void OnPaint();
	void OnSetType( BYTE byType);
	void OnItemMove( BOOL bInfoUpdate);
	void OnItemMoveCancel();
	void UpdateInfo();	

public:
	enum { 
		BORDER = 1,
		SLOTX = 6,
		SLOTY = 12,
		PAGE = 5,
		SIZE = (SLOTX*SLOTY),
		LEVEL_COUNT = 20,
	};

	BYTE m_byWindowType;

	CControlEx::CScrollFrame m_ctrlMySlotFrame;
	CControlEx::CSlot m_vMySlot[ SIZE];
	CControlEx::CSlot m_vUPGradeSlot;
};

//View_SavePosition
class View_SavePosition : public KHyperView
{			
public:
	View_SavePosition() { OnCreate();}
	virtual ~View_SavePosition() { OnDelete();}
	static KHyperView* CreateObject() { return new View_SavePosition();}

	void OnInit();
	void OnDelete() {}
	void UpdateData();
	void OnMessage( int nType, CControl* pFrom);
	void OnLink( LPCSTR szName, lisp::var param);

public:
	std::string m_strSelCur;
};

//View_SavePosition_Rename
class View_SavePosition_Rename : public KHyperView
{			
public:
	View_SavePosition_Rename() { OnCreate();}
	virtual ~View_SavePosition_Rename() { OnDelete();}
	static KHyperView* CreateObject() { return new View_SavePosition_Rename();}

	void OnInit();
	void OnDelete();
	void UpdateData();
	void OnLink( LPCSTR szName, lisp::var param);
	void OnSetType( BYTE byType);

public:
	BYTE m_byType;
	char m_szName[MAX_PATH];
};

//View_ChattingMacro
class View_ChattingMacro : public KHyperView
{			
public:
	View_ChattingMacro() { OnCreate();}
	virtual ~View_ChattingMacro() { OnDelete();}
	static KHyperView* CreateObject() { return new View_ChattingMacro();}

	void OnInit();
	void UpdateData();
	void OnLink( LPCSTR szName, lisp::var param);	
};

//View_Revive
class View_Revive : public KHyperView
{			
public:
	View_Revive() { OnCreate();}
	virtual ~View_Revive() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Revive();}

	void OnInit();
	void View_Revive::OnOK() {}
	void OnCancel();
	void OnLink( LPCSTR szName, lisp::var param);
	void UpdateData();
	void OnPaint();
	char* ProcessPacket( char* p);
	void OnSetType( BYTE byType);	

public:
	enum
	{
		NONE = 0,
		NORMAL = 1,
		PVP = 2,
		REVIVE_EX = 3,
		REVIVE_KNIGHT = 4,
		REVIVE_SHOWDOWN = 6,
		BATTLEFIELD = 7,        // revival battlefield #0008
	};
	BYTE m_byType;
	int  m_nIID;
	char m_szName[MAX_PATH];
	int  m_nCount;
};

//View_WorldMap
class View_WorldMap : public KHyperView
{			
public:
	View_WorldMap() { OnCreate();}
	virtual ~View_WorldMap() { OnDelete();}
	static KHyperView* CreateObject() { return new View_WorldMap();}

	void OnInit();
	void OnCreate();
	void OnDelete();
	void OnPaint();
	void DrawTexture( int x, int y, DWORD dwColor, CTexture* pTexture, float fHalfsize, float fRotation = 0.0f); 
	void MoveButton();

public:
	enum {
		BORDERX				= 0,
		BORDERY				= 0,
		PATCHBORDER			= 1,
		PATCHSIZE			= 128,
		TEXTUREHALFSIZE		= 4,
	};

	CTexture* m_pHero;
	CTexture* m_pCamera;
};

//View_Map
class View_Map : public KHyperView
{			
public:
	View_Map() { OnCreate();}
	virtual ~View_Map() { OnDelete();}
	static KHyperView* CreateObject() { return new View_Map();}

	void OnCreate();
	void OnDelete();
	void OnPaint();
	void OnPaint( HDC hdc, LPRECT prcClip);
	void OnMouseMove( POINT pt, WPARAM wParam);
	void OnLink( LPCSTR szName, lisp::var param);
	void OnMouseLeave( POINT pt, WPARAM wParam);
	void OnSetType( BYTE byType);
	void DrawTexture( int x, int y, DWORD dwColor, CTexture* pTexture, float fHalfsize, float fRotation = 0.0f);
	POINT ServerPosToScreen( int x, int y);
	POINT TargetPosToScreen( CGameTarget* pTarget);
	float FindCrossPoint(RECT &mapRect,D3DXVECTOR2 &in,D3DXVECTOR2 &out, float& fRot);

public:
	enum {
		BORDERX				= 0,
		BORDERY				= 0,
		PATCHBORDER			= 1,
		PATCHSIZE			= 128,
		TEXTUREHALFSIZE		= 4,
		TEXTUREHALFSIZENPC	= 2,
		TEXTUREHALFSIZEPARTY= 4,
		TEXTUREHALFSIZEQUEST= 4,
		MOVE_LEFT			= 0x00000001,
		MOVE_TOP			= 0x00000010,
		MOVE_RIGHT			= 0x00000100,
		MOVE_BOTTOM			= 0x00001000,
		MAP_NORMAL			= 0x00000001,
		MAP_ZOOM_A			= 0x00000002,
		MAP_ZOOM_B			= 0x00000004,
		MAP_WINDOW_A		= 0x00000008,
		MAP_WINDOW_B		= 0x00000010,
	};

	int m_nLastPaintX;
	int m_nLastPaintY;
	int m_nMovePointX;
	int m_nMovePointY;
	int m_nMap_inMyPointX;
	int m_nMap_inMyPointY;
	int m_nMovePoint;
	RECT m_Oldrc;			
	BYTE m_byZoomType;
	BYTE m_byZoom;
	BYTE m_byWindowType;
	std::string m_strMapName;

	CTexture* m_pHero;
	CTexture* m_pPoint;
	CTexture* m_pCamera;

};


#endif //__KINTERFACE01_H__INCLUDED_