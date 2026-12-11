
#pragma once

#include "../KGameSys.h"

//////////////////////////////////////////////////////////////////////////
// Brief: 데바 평판 시스템
// Desc: 소진된 데바의 영혼 조각
//////////////////////////////////////////////////////////////////////////
class View_DV_Reputation : public KHyperView
{
public:
	enum eDV_Reputation
	{
		DV_GIVE = 0,
		DV_VIEW = 1,
	};

	// 타입
	BYTE m_byType;

	// 소진된 데바의 영혼 조각 인덱스 - 현재 반납 인덱스는 하나지만 어떻게 될지 모르기 때문에......
	int m_nIndex;

	// 소진된 데바의 영혼 조각 갯수
	int m_nNum;

public:
	View_DV_Reputation() { OnCreate();}
	~View_DV_Reputation() { OnDelete();}

	static KHyperView* CreateObject() { return new View_DV_Reputation();}

	void OnInit();
	void OnSetType( BYTE byType );
	char* ProcessPacket( char* p );
};