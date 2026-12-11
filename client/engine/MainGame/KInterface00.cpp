#include "StdAfx.h"
#include "kInterface00.h"
#include "kgamesysex.h"
#include "Ksocket.h"

#include "GameData/GameUser.h"
#include "GameData/GameMonster.h"
#include "GameData/GameItem.h"
#include "GameData/GameNPC.h"
#include "GameData/GameEffect.h"

#include "GameState/CGameState.h"

#include "roam.h"
#include "mmap.h"
#include "../common/common.h"
#include "D3DFramework/d3dres.h"
#include "SunLight.h"
#include "GameData/GameEnv.h"
#include "D3DFramework/d3dfont.h"
#include "XSound.h"
#include "MapEditor.h"
#include "EffectEditor.h"

#ifdef _DEBUG
#include "xobjectdb.h"
#endif

#include "main.h"
#include "Misc.h"

using namespace Control;
using namespace CControlEx;
using namespace KGameSys;
using HyperElement::CElement;
using HyperElement::CPosition;
using HyperElement::CList;
using HyperElement::CPage;
using HyperElement::CWord;
using HyperElement::CLabel;
using HyperElement::CBackground;

///////////////////////////////////////////////////////////////////////////////
// PROCESSORS ->
///////////////////////////////////////////////////////////////////////////////

//--------------------------------------------------------------------------------------------------------------//
// View_Pcroom_Event
//--------------------------------------------------------------------------------------------------------------//
void View_Pcroom_Event::OnInit() {
	SetTexti( "count", 0);
	InvalidateRect();		
}

void View_Pcroom_Event::OnOK(){
	char buf[ MAX_PATH];
	GetText( "count", buf, MAX_PATH);
	if( strlen( buf) >= 7)
	{
//		KSocket::WritePacket( C2S_EVENT , "bs", EVENT_PCROOM, buf);
		Close();
	}
}

void View_Pcroom_Event::OnLink( LPCSTR szName, lisp::var varParameter) {
	char buf[ MAX_PATH];
	BOOL bFlag = TRUE;
	int nNum=0;
	if( strcmp( szName , "0") == 0)			nNum=0;	
	else if( strcmp( szName , "1") == 0)	nNum=1;
	else if( strcmp( szName , "2") == 0)	nNum=2;
	else if( strcmp( szName , "3") == 0)	nNum=3;
	else if( strcmp( szName , "4") == 0)	nNum=4;
	else if( strcmp( szName , "5") == 0)	nNum=5;
	else if( strcmp( szName , "6") == 0)	nNum=6;
	else if( strcmp( szName , "7") == 0)	nNum=7;
	else if( strcmp( szName , "8") == 0)	nNum=8;
	else if( strcmp( szName , "9") == 0)	nNum=9;
	else if( strcmp( szName , "delete") == 0)	nNum=-1;
	else
	{
		KHyperView::OnLink( szName, varParameter);
		bFlag = FALSE;
	}
	
	if( bFlag)
	{
		GetText( "count", buf, MAX_PATH);
		int count = _tstoi( buf);
		if( nNum != -1)	
		{
			count = count *10 +nNum;
			SetTexti( "count", count);
		}
		else	
		{
			int index = strlen(buf);
			if( index >= 1)
			{
				strncpy( &buf[ index-1], "", 1);			
				SetText( "count", buf);
			}
		}
		InvalidateRect();
	}
}


//--------------------------------------------------------------------------------------------------------------//
// View_Event_Kawibawibo
//--------------------------------------------------------------------------------------------------------------//
void View_Event_Kawibawibo::OnInit()
{
	m_byWincount = 0;
	KGameSys::MoveLock();
	UpdateData();
}

void View_Event_Kawibawibo::OnDelete()
{
	KGameSys::ReleaseMoveLock();		
}

void View_Event_Kawibawibo::UpdateData()
{
	if( m_byWin == 2)
	{
		SetText( "title", KMsg::Get( 355));
	}
	else
	{
		switch( m_byWincount)
		{
			case 0:		SetText( "title", KMsg::Get( 339));		break;
			case 1:		SetText( "title", KMsg::Get( 340));		break;
			case 2:		SetText( "title", KMsg::Get( 341));		break;
			case 3:		SetText( "title", KMsg::Get( 342));		break;
			case 4:		SetText( "title", KMsg::Get( 343));		break;
		}
	}
	InvalidateRect();
}

void View_Event_Kawibawibo::OnLink( LPCSTR szName, lisp::var param)
{
	if( stricmp( szName,"kawi") == 0)
	{
        KSocket::WritePacketAutoCrc(C2S_MORA, "bb", MORA_MORA, MORA_KAWI);
		Close();
	}
	else if( stricmp( szName, "bawi") == 0) 
	{
        KSocket::WritePacketAutoCrc(C2S_MORA, "bb", MORA_MORA, MORA_BAWI);
		Close();
	}
	else if( stricmp( szName, "bo") == 0)
	{
        KSocket::WritePacketAutoCrc(C2S_MORA, "bb", MORA_MORA, MORA_BO);
		Close();
	}
}		

char* View_Event_Kawibawibo::ProcessPacket( char* p)
{
	BYTE byType;
	p =	ReadPacket( p, "b", &byType);
	if( byType == MORA_TIME)
	{
		m_byWincount = 0;
		m_byWin = 0;
	}
	UpdateData();

	return p;
}


//--------------------------------------------------------------------------------------------------------------//
// View_Event_Kawibawibo_Start
//--------------------------------------------------------------------------------------------------------------//
void View_Event_Kawibawibo_Start::OnInit()
{
	KGameSys::MoveLock();
	SetText( "title", KMsg::Get( 353));
	UpdateData();
}

void View_Event_Kawibawibo_Start::OnDelete()
{
	KGameSys::ReleaseMoveLock();		
}

void View_Event_Kawibawibo_Start::OnLink( LPCTSTR szName, lisp::var var) {
	if( stricmp( szName, "ok") == 0)
	{
		if( KMainCharInfo::m_byLevel < 10)
		{
			View_Event_Kawibawibo_End* pView = (View_Event_Kawibawibo_End*) KWindowCollector::Find( "kawibawiboend_event");
			if( !pView)		
				pView = (View_Event_Kawibawibo_End*) KWindowCollector::Load( "kawibawiboend_event");

			if( pView)
			{
				pView->m_byWin = 4;
				pView->UpdateData();
			}
			Close();
		}
		else
		{
            KSocket::WritePacketAutoCrc(C2S_MORA, "b", MORA_IS);
			Close();
		}
	}
	else if( stricmp( szName, "no") == 0)
	{
		Close();
	}
}


//--------------------------------------------------------------------------------------------------------------//
// View_Event_Kawibawibo_End
//--------------------------------------------------------------------------------------------------------------//
BYTE m_byWin;
BYTE m_byWincount;

void View_Event_Kawibawibo_End::OnInit()
{
	KGameSys::MoveLock();
	m_byWin = 3;
	UpdateData();
}

void View_Event_Kawibawibo_End::OnDelete()
{
	KGameSys::ReleaseMoveLock();		
}

void View_Event_Kawibawibo_End::OnLink( LPCTSTR szName, lisp::var var) {
	if( stricmp( szName, "ok") == 0)
	{
		Close();
	}
}

void View_Event_Kawibawibo_End::UpdateData()
{
	if( m_byWin == 1)			// 5연승
	{
		SetText( "title", KMsg::Get( 347));		
		KGameSys::AddInfoMessage( KMsg::Make( 344, m_byWincount).c_str());
	}
	else if( m_byWin == 0)		// 패배
	{
		SetText( "title", KMsg::Get( 348));
		if( m_byWincount >= 1 && m_byWincount < 4)
			KGameSys::AddInfoMessage( KMsg::Make( 344, m_byWincount).c_str());
	}
	else if( m_byWin == 3)		// 아직 시간이...
	{
		SetText( "title", KMsg::Get( 354));
	}
	else if( m_byWin == 4)		// 레벨이...
	{
		SetText( "title", KMsg::Get( 360));
	}

	InvalidateRect();
}

char* View_Event_Kawibawibo_End::ProcessPacket( char* p)
{
	BYTE byType;
	p =	ReadPacket( p, "b", &byType);
	if( byType == MORA_NO_TIME)		
		m_byWin = 3;		
	else if( byType == MORA_LEVEL_LIMIT)		
		m_byWin = 4;		

	UpdateData();

	return p;
}


//--------------------------------------------------------------------------------------------------------------//
// View_Event_Kawibawibo_Result
//--------------------------------------------------------------------------------------------------------------//
void View_Event_Kawibawibo_Result::OnInit()
{
	KGameSys::MoveLock();
	SetText( "name", KMainCharInfo::m_szName.c_str());
	SetText( "pcname", KMsg::Get( 349));

	HyperElement::CButton* pButton = NULL;
	pButton = ( HyperElement::CButton*) FindElement( "kawi0");
	if( pButton) pButton->m_bShow = FALSE;
	pButton = ( HyperElement::CButton*) FindElement( "bawi0");
	if( pButton) pButton->m_bShow = FALSE;
	pButton = ( HyperElement::CButton*) FindElement( "bo0");
	if( pButton) pButton->m_bShow = FALSE;
	pButton = ( HyperElement::CButton*) FindElement( "kawi1");
	if( pButton) pButton->m_bShow = FALSE;
	pButton = ( HyperElement::CButton*) FindElement( "bawi1");
	if( pButton) pButton->m_bShow = FALSE;
	pButton = ( HyperElement::CButton*) FindElement( "bo1");
	if( pButton) pButton->m_bShow = FALSE;
	
	UpdateData();
}

void View_Event_Kawibawibo_Result::OnDelete()
{
	KGameSys::ReleaseMoveLock();	
}

void View_Event_Kawibawibo_Result::OnLink( LPCTSTR szName, lisp::var var) {
	if( stricmp( szName, "ok") == 0)
	{	
		if( m_byWincount < 5 && m_byWin != 0)
		{
			View_Event_Kawibawibo* pView = (View_Event_Kawibawibo*) KWindowCollector::Find( "kawibawibo_event");
			if( !pView)
			{
				pView = (View_Event_Kawibawibo*) KWindowCollector::Load( "kawibawibo_event");
				if( pView)
				{
					pView->m_byWincount = m_byWincount;
					pView->m_byWin = m_byWin;
					pView->UpdateData();
				}
			}				
		}
		else if( m_byWin == 0 || (m_byWin == 1 && m_byWincount >= 5))
		{
			View_Event_Kawibawibo_End* pView = (View_Event_Kawibawibo_End*) KWindowCollector::Find( "kawibawiboend_event");
			if( !pView)
			{
				pView = (View_Event_Kawibawibo_End*) KWindowCollector::Load( "kawibawiboend_event");
				if( pView)
				{						
					pView->m_byWincount = m_byWincount;
					pView->m_byWin = m_byWin;
					pView->UpdateData();
				}
			}
		}
		Close();
	}
}

char* View_Event_Kawibawibo_Result::ProcessPacket( char* p)
{	
	BYTE byType, byPlayerMora, byComMora;
	p =	ReadPacket( p, "bbbb", &byType, &byPlayerMora, &byComMora, &m_byWincount);

	HyperElement::CButton* pButton = NULL;
	switch( byPlayerMora)
	{
		case 0:
			{	
				pButton = ( HyperElement::CButton*) FindElement( "kawi0");			
				SetText( "result0", KMsg::Get( 350));
			} break;
		case 1:
			{
				pButton = ( HyperElement::CButton*) FindElement( "bawi0");		
				SetText( "result0", KMsg::Get( 351));
			} break;
		case 2:
			{
				pButton = ( HyperElement::CButton*) FindElement( "bo0");			
				SetText( "result0", KMsg::Get( 352));
			} break;
	}
	if( pButton) pButton->m_bShow = TRUE;

	switch( byComMora)
	{
		case 0:
			{
				pButton = ( HyperElement::CButton*) FindElement( "kawi1");
				SetText( "result1", KMsg::Get( 350));
			} break;
		case 1:
			{
				pButton = ( HyperElement::CButton*) FindElement( "bawi1");
				SetText( "result1", KMsg::Get( 351));
			} break;
		case 2:
			{
				pButton = ( HyperElement::CButton*) FindElement( "bo1");
				SetText( "result1", KMsg::Get( 352));
			} break;
	}
	if( pButton) pButton->m_bShow = TRUE;


	if( (byPlayerMora == 0 && byComMora == 2) ||
		(byPlayerMora == 1 && byComMora == 0) ||
		(byPlayerMora == 2 && byComMora == 1))
	{
		m_byWin = 1;
		SetText( "resulttext", KMsg::Get( 356));
	}
	else if( byPlayerMora == byComMora)
	{
		KGameSys::AddInfoMessage( KMsg::Get( 345));		
		m_byWin = 2;
		SetText( "resulttext", KMsg::Get( 357));
	}
	else
	{
		m_byWin = 0;
		SetText( "resulttext", KMsg::Get( 358));
	}

	UpdateData();
	InvalidateRect();
	return p;
}



//--------------------------------------------------------------------------------------------------------------//
// View_Gamblingcard
// sea 20051030
// 투전=> 일종의 섯다 게임과 비슷하게 두장의 카드를 가지고 게임을 한다. 
//--------------------------------------------------------------------------------------------------------------//
void View_Gamblingcard::OnInit()
{	
	KGameSys::MoveLock();

	//	SetCapture();
	//	Control::CContext::LockCapture();


	m_nSequence = -1 ;	
	m_before_Seq= 0;
	m_nJob = KMainCharInfo::m_byJob;		
	SetText( "name", KMainCharInfo::m_szName.c_str());
	SetText( "npcname", KMsg::Get( 1166));		// NPC_name 
	OnImageLoad();

	hOldFont = this->m_hFont;
	//	 hOldFont = Control::CreateFont(Control::CodePageToLanguage(KGameSys::m_nACP), FONT_HEIGHT );
	hFont = Control::CreateFont(Control::CodePageToLanguage(KGameSys::m_nACP), FONT_HEIGHT , FW_BOLD);

	if( OnGetItemCount(ITEM_NUM) == 0)
	{	// 금전이 없을때 
		KWindowCollector::MBox( KMsg::Make(1164, MIN_CASH_COUNT ).c_str(), MB_OK);		
		Close();
		return;
	}

	SetText( "cash_count", KCommaSeting::Set(OnGetItemCount(ITEM_NUM)));

	if( KMainCharInfo::m_byLevel >= 30  )		//  레벨제한 30
	{
		if( OnGetItemCount(ITEM_NUM) >= MIN_CASH_COUNT  )		// 최소 금전 20개를 가지고 있어야한다. (662-> 금전 아이템 번호)
		{			
			if( m_nSequence == -1 )
			{				
				//				XSoundSystem::PlaySound( "egb001",CGame_Character::m_Master->m_vPosi,TRUE);

				std::string s = KMsg::Make(159, 10);
				KGameSys::AddInfoMessage( s.c_str(), TEXTCOLOR_ORANGE);

                KSocket::WritePacketAutoCrc(C2S_TOOJUN, "b", 0);
				UpdateData();
			}		
			else
			{
				UpdateData();
			}
		}
		else
		{			
			KWindowCollector::MBox( KMsg::Make(1164, MIN_CASH_COUNT ).c_str(), MB_OK);			//금전이 최소 30개가 있어야 한다. . 	
			Close();
		}
	}
	else
	{
		Close();

		KWindowCollector::MBox(1158, MB_OK);

	}	

	UpdateData();
}

void View_Gamblingcard::OnDelete()
{
	int i;

	for(i =0; i < 3 ; i++)	// 사람카드 
	{
		SAFE_RELEASE(Character_Image[i]);
		SAFE_RELEASE(NPC_Image[i]);
	}

	for(i =0; i < CARD_COUNTLIMIT ; i++)		// 카드 개수 1~10 모두 10장
	{
		SAFE_RELEASE(Card_Image[i]);
	}

	KHyperView* pView = (KHyperView* )KWindowCollector::Find("selcountnormal2") ;
	if( pView)		// 창이 닫히면 배팅창도 닫는다. 
	{			// 배팅
		KWindowCollector::CloseReservation("selcountnormal2");
	}

	KGameSys::ReleaseMoveLock();			
}

void View_Gamblingcard::UpdateData()
{	
	HyperElement::CButton* pButton = NULL;	

	SetText( "cash_count", KCommaSeting::Set(OnGetItemCount(ITEM_NUM)));

	if( m_nSequence == 0)
	{
		pButton = ( HyperElement::CButton*) FindElement( "batting");
		if(pButton)			pButton->m_bShow = TRUE;
		pButton = ( HyperElement::CButton*) FindElement( "giving_up");
		if(pButton)			pButton->m_bShow = TRUE;	

		SetText("batting", KMsg::Get(1170));
		SetText("giving_up", KMsg::Get(1171));
	}
	else if( m_nSequence >= 2 &&m_before_Seq == 4)
	{
		pButton = ( HyperElement::CButton*) FindElement( "batting");
		if(pButton)			pButton->m_bShow = TRUE;
		pButton = ( HyperElement::CButton*) FindElement( "giving_up");
		if(pButton)			pButton->m_bShow = TRUE;	

		SetText("batting", KMsg::Get(1172));
		SetText("giving_up", KMsg::Get(1173));
	}
	else if( m_nSequence == 5 )
	{
		pButton = ( HyperElement::CButton*) FindElement( "batting");
		if(pButton)			pButton->m_bShow = TRUE;
		pButton = ( HyperElement::CButton*) FindElement( "giving_up");
		if(pButton)			pButton->m_bShow = TRUE;	

		SetText("batting", KMsg::Get(1172));
		SetText("giving_up", KMsg::Get(1173));
	}
	else		//if( m_nSequence == -1)
	{
		pButton = ( HyperElement::CButton*) FindElement( "batting");
		if(pButton)			pButton->m_bShow = FALSE;
		pButton = ( HyperElement::CButton*) FindElement( "giving_up");
		if(pButton)			pButton->m_bShow = FALSE;		
	}


	InvalidateRect();
}

void View_Gamblingcard::OnLink( LPCSTR szName, lisp::var param)
{		

	if( stricmp( szName,"batting") == 0)
	{
		if( m_nSequence == 0)
		{
			KHyperView* pView = (KHyperView* )KWindowCollector::Find("selcountnormal2") ;
			if( !pView)
			{			// 배팅
				pView =(KHyperView*) KWindowCollector::Load("selcountnormal2");				
				pView->OnSetType(1);
			}
		}
		else
		{		
			if( OnGetItemCount(ITEM_NUM) == 0 )
			{
				KWindowCollector::MBox( KMsg::Make(1164, MIN_CASH_COUNT ).c_str(), MB_OK);		
				Close();
				return;
			}

			if( OnGetItemCount(ITEM_NUM) >= MIN_CASH_COUNT  )		// 최소 금전 20개를 가지고 있어야한다. (662-> 금전 아이템 번호)
			{			
				m_nSequence = -1 ;
				m_before_Seq= 0;

				std::string s = KMsg::Make(159, ENTRY_FEE);

				KGameSys::AddInfoMessage( s.c_str(), TEXTCOLOR_ORANGE);

                KSocket::WritePacketAutoCrc(C2S_TOOJUN, "b", 0);

			}
			else
			{
				KWindowCollector::MBox( KMsg::Make(1164,  MIN_CASH_COUNT ).c_str(), MB_OK);			//금전이 최소 30개가 있어야 한다. . 	
				Close();
			}
		}
	}
	else if( stricmp( szName, "giving_up") == 0 )
	{
		if( m_nSequence < 2)
		{
            KSocket::WritePacketAutoCrc(C2S_TOOJUN, "bb", 1, 1);
			m_nSequence = 5;
			KHyperView* pView = (KHyperView* )KWindowCollector::Find("selcountnormal2") ;
			if( pView)		// 창이 닫히면 배팅창도 닫는다. 
			{			// 배팅
				KWindowCollector::CloseReservation("selcountnormal2");
			}
			UpdateData();
			UpdateData();
		}
		else
		{		// 그만 두기
			Close();
		}
	}
	else KHyperView::OnLink( szName, param);		
}		

char* View_Gamblingcard::ProcessPacket( char* p)
{
	BYTE byType;
	BYTE byResult;
	BYTE byNPCCard, byCharCard;
	p =	ReadPacket( p, "b", &byType);

	if( byType == 1)	
	{
		m_nSequence++;		
		p =	ReadPacket( p, "bb", &byCharCard, &byNPCCard);		
		m_nNpc_Card[m_nSequence]= (int)byNPCCard;					
		m_nChar_Card[m_nSequence]= (int)byCharCard;				

		UpdateData();	
	}
	else if( byType == 2)
	{	// 결과 m_nSequence == 2 이면 이긴것 3이면 진것
		p =	ReadPacket( p, "b", &byResult);

		m_nSequence = (int)byType;

		if(byResult == 1)		//User가 졌음
			m_nSequence++;
	}

	return p;
}


void View_Gamblingcard::OnSetCount(int ncount)
{	
	if( m_nSequence != 0)
		return;

	if( OnGetItemCount(ITEM_NUM) >= ncount)
	{	// 배팅한 갯수만큼 금전이 있을때
		m_nbatting_money = ncount;		
		XSoundSystem::PlaySound( "egb003",CGame_Character::m_Master->m_vPosi,TRUE);		
		std::string s = KMsg::Make(159, ncount);

		KGameSys::AddInfoMessage( s.c_str(), TEXTCOLOR_ORANGE);
        KSocket::WritePacketAutoCrc(C2S_TOOJUN, "bbd", 1, 0, m_nbatting_money);
	}
	else
	{	// 배팅한 갯수보다 적을때 

		KWindowCollector::MBox( KMsg::Make(1164,  ncount).c_str(), MB_OK);			//금전의 배팅숫자보다 부족하다는 메세지 	
	}	
}

int View_Gamblingcard::OnGetItemCount(int nItemNumber)
{
	for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
	{						
		CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];		 
		if( r.wIndex == ITEM_NUM)
		{
			return r.nNum;
		}
	}
	return 0;
}
void View_Gamblingcard::OnImageLoad()
{
	char szfileName[256];
	char szName[256];
	int i = 0;
	HyperElement::CButton* pButton = NULL;

	XSystem::SetPath( 0, "Data\\HyperText\\");		// 파일읽어올 위치 

	pButton = ( HyperElement::CButton*) FindElement( "npc_face");
	m_ptNPC.x = pButton->m_pt.x;
	m_ptNPC.y = pButton->m_pt.y;	

	pButton = ( HyperElement::CButton*) FindElement( "character_face");
	m_ptUser.x = pButton->m_pt.x;
	m_ptUser.y = pButton->m_pt.y;	

	for( i =0; i <3 ; i++ )
	{
		sprintf(szName, "character%02d%02d.GTX",m_nJob, i );
		Character_Image[i] = CTexture::Load(szName, CTexture::NO_MIPMAP);
		sprintf(szName, "npc%02d.GTX",i );
		NPC_Image[i] = CTexture::Load(szName, CTexture::NO_MIPMAP);
	}

	//	Character_Image[0] = CTexture::Load("musa.GTX", CTexture::NO_MIPMAP);
	//	Character_Image[1] = CTexture::Load("jusulsa.GTX", CTexture::NO_MIPMAP);
	//	Character_Image[2] = CTexture::Load("gungsu.GTX", CTexture::NO_MIPMAP);

	for( int i =0; i < CARD_COUNTLIMIT ; i++ )
	{
		sprintf(szfileName, "%02d.GTX", i+1 );
		Card_Image[i] = CTexture::Load(szfileName, CTexture::NO_MIPMAP );
	}

}

void View_Gamblingcard::OnPaint()
{
	PaintWithDC();
	int size_x ;
	int size_y;	

	//	int npc_x, npc_y;
	//	int user_x, user_y;

	HyperElement::CButton* pButton = NULL;

	HyperElement::CEdit* pEdit = (HyperElement::CEdit*) FindElement("result_text");


	// card image draw 
	if( m_nSequence >= 0)
	{
		pButton = ( HyperElement::CButton*) FindElement( "npc_card01");
		size_x = pButton->m_pt.x;
		size_y = pButton->m_pt.y + CARD_BUTTONIMAGE;	

		if( m_before_Seq > 0)
		{
			OnDrawTexture(size_x, size_y,Card_Image[m_nNpc_Card[0]-1], true,0);
		}
		else
		{
			OnDrawCard(size_x, size_y, Card_Image[m_nNpc_Card[0]-1],0 );
		}		

		pButton = ( HyperElement::CButton*) FindElement( "character_card01");
		size_x = pButton->m_pt.x;
		size_y = pButton->m_pt.y+ CARD_BUTTONIMAGE;		// page 의 위치를 얻어와서 50의 오차가 생긴다.
		if( m_before_Seq > 1)
		{
			OnDrawTexture(size_x, size_y,Card_Image[m_nChar_Card[0]-1], true,0);
		}
		else
		{
			OnDrawCard(size_x, size_y, Card_Image[m_nChar_Card[0]-1],1 );
		}		
	}

	if( m_nSequence > 0  && m_nSequence != 5)
	{
		pButton = ( HyperElement::CButton*) FindElement( "character_card02");
		size_x = pButton->m_pt.x;
		size_y = pButton->m_pt.y+ CARD_BUTTONIMAGE;	
		if( m_before_Seq > 2)
		{
			OnDrawTexture(size_x, size_y,Card_Image[m_nChar_Card[1]-1], true,0);
		}
		else
		{
			OnDrawCard(size_x, size_y, Card_Image[m_nChar_Card[1]-1],2 );
		}

		pButton = ( HyperElement::CButton*) FindElement( "npc_card02");
		size_x = pButton->m_pt.x;
		size_y = pButton->m_pt.y + CARD_BUTTONIMAGE;	
		if( m_before_Seq > 3)
		{
			OnDrawTexture(size_x, size_y,Card_Image[m_nNpc_Card[1]-1], true,0);
			UpdateData();
		}
		else
		{
			OnDrawCard(size_x, size_y, Card_Image[m_nNpc_Card[1]-1],3 );
		}	

	}


	OnDrawTexture(m_ptNPC.x, m_ptNPC.y, NPC_Image[0], false,0);
	OnDrawTexture(m_ptUser.x, m_ptUser.y, Character_Image[0], false,0);


	switch(m_nSequence)
	{
	case 0:
		pEdit->m_editor.PresetColor(TEXTCOLOR_GENERAL);
		pEdit->m_editor.PresetFont(hOldFont,15);
		SetText( "result_text", KMsg::Get(1163));
		break;
	case 1:
		pEdit->m_editor.PresetColor(TEXTCOLOR_GENERAL);
		pEdit->m_editor.PresetFont(hOldFont,15);
		SetText("result_text", KMsg::Get(1168));
		break;
	case 2:		
		if( m_before_Seq == 4)
		{
			pEdit->m_editor.PresetColor(TEXTCOLOR_BLUE);
			pEdit->m_editor.PresetFont(hFont,15);
			SetText( "result_text", KMsg::Get( 356));
			OnDrawTexture(m_ptNPC.x, m_ptNPC.y, NPC_Image[2], false,0);
			OnDrawTexture(m_ptUser.x, m_ptUser.y, Character_Image[1], false,0);
		}
		break;
	case 3:
		if( m_before_Seq == 4)
		{
			pEdit->m_editor.PresetColor(TEXTCOLOR_RED);
			pEdit->m_editor.PresetFont(hFont,15);
			SetText( "result_text", KMsg::Get( 358));
			OnDrawTexture(m_ptNPC.x, m_ptNPC.y, NPC_Image[1], false,0);
			OnDrawTexture(m_ptUser.x, m_ptUser.y, Character_Image[2], false,0);
		}
		break;
	case 5:
		pEdit->m_editor.PresetColor(TEXTCOLOR_RED);
		pEdit->m_editor.PresetFont(hFont,15);
		SetText( "result_text", KMsg::Get( 358));
		OnDrawTexture(m_ptNPC.x, m_ptNPC.y, NPC_Image[1], false,0);
		OnDrawTexture(m_ptUser.x, m_ptUser.y, Character_Image[2], false,0);
		break;


	}
	InvalidateRect();

}
void View_Gamblingcard::OnDrawCard(int x, int y, CTexture* pTexture, int nimage)
{
	static int nCard_num =1;

	if( m_nSequence < 0)
		return ;	

	if( nCard_num == 255 )
		nCard_num = 1;

	if( m_before_Seq == nimage )
	{
		if( m_nSequence == 0)
		{
			if(nCard_num == 1 )
				XSoundSystem::PlaySound( "egb002",CGame_Character::m_Master->m_vPosi,TRUE);	

			nCard_num+= nCard_num;		// 밝아지는 속도를 빠르게 하려고 
			if( nCard_num >= 255)
			{				
				nCard_num = 255;
				m_before_Seq++;				
			}
			OnDrawTexture(x, y,pTexture, true,  nCard_num);
		}
		else if ( m_nSequence >= 1)
		{
			if(nCard_num == 1 )
				XSoundSystem::PlaySound( "egb002",CGame_Character::m_Master->m_vPosi,TRUE);	

			nCard_num+= nCard_num;
			if( nCard_num >= 255)
			{
				nCard_num = 255;
				m_before_Seq++;			

				if(m_before_Seq == 4)
				{
                    KSocket::WritePacketAutoCrc(C2S_TOOJUN, "b", 2);
				}
			}
			OnDrawTexture(x, y,pTexture, true, nCard_num);
		}
	}
}

void View_Gamblingcard::OnDrawTexture(int x, int y, CTexture* pTexture, BOOL bButton, int nDis)
{	// 그려질 위치, 그릴 텍스쳐, 카드와 얼굴 구분, 투명도 ( 점점 밝아지게 그리기) 0 이면 효과 없이 그냥 그린다. 
	RECT clip;

	clip.left = m_ptWindow.x+ x;
	clip.top = m_ptWindow.y +y;

	if(bButton)	// bButton == TRUE 이면 카드이다. 
	{		
		clip.right = m_ptWindow.x+ x+CARD_WIDTH;
		clip.bottom = m_ptWindow.y + y+ CARD_HEIGHT;	
	}
	else
	{
		clip.right = m_ptWindow.x+ x+FACE_WIDTH;
		clip.bottom = m_ptWindow.y + y+ FACE_HEIGHT;
	}

	if( nDis == 0)		// 투명도 없이 그냥 선명하게 그리기
	{
		FillRectWithD3D( 
			(float) clip.left, 
			(float) clip.top, 
			(float) clip.right, 
			(float) clip.bottom, 
			D3DCOLOR_ARGB( 255, 255, 255, 255), 
			pTexture->m_pTexture, 
			0);
	}
	else
	{		// 넘어오는 숫자로 그리기 
		FillRectWithD3D( 
			(float) clip.left, 
			(float) clip.top, 
			(float) clip.right, 
			(float) clip.bottom, 
			D3DCOLOR_ARGB( nDis, 255, 255, 255), 
			pTexture->m_pTexture, 
			0);	
	}

	InvalidateRect();
}





//--------------------------------------------------------------------------------------------------------------//
// View_ChangeMoneyintoCash	: sea add 20051018 도박시스템에서 자모전 ->금전 
//--------------------------------------------------------------------------------------------------------------//

void View_ExchangeofMoney::OnInit()
{
	KGameSys::MoveLock();

//	SetCapture();
//	Control::CContext::LockCapture();

	m_nchoice_button =0;
	m_nCash = 100;
	if( KMainCharInfo::m_byLevel >= 30 )
	{		
		UpdateData();	
	}
	else
	{
		KWindowCollector::MBox( 1158, MB_OK);	// 1085 -> 레벨이 되지 않는다는 메세지-> 내용 바꾸기 
		Close();
	}	
}


void View_ExchangeofMoney::UpdateData()
{	// 버튼의 내용과 그밖에 내용에 대해서 설정 

	int nButton_MtoC[] = { 1000, 3000, 5000, 10000, 50000, 100000};		// 자모전->금전
	int nButton_CtoM[] = {100, 300, 500, 1000, 5000, 10000};					// 금전 -> 자모전

	if( m_byType == 0)		// MtoC
	{
		SetText( "title", KMsg::Get( 1159));		// 511 -> change message 

		SetText( "choice_money", KCommaSeting::Set( nButton_MtoC[m_nchoice_button]) );							
		SetText( "charge_money", KCommaSeting::Set( nButton_CtoM[m_nchoice_button]) );		
		m_nCash = ( nButton_MtoC[m_nchoice_button] + nButton_CtoM[m_nchoice_button]);
		SetText( "total_money", KCommaSeting::Set(m_nCash) );			
	}
	else
	{
		SetText( "title", KMsg::Get(1160));		// 511 -> change message 

		SetText( "choice_money", KCommaSeting::Set( nButton_CtoM[m_nchoice_button]) );	
		SetText( "charge_money", KCommaSeting::Set( nButton_CtoM[m_nchoice_button]) );		
		m_nCash = (nButton_MtoC[m_nchoice_button] - nButton_CtoM[m_nchoice_button]);
		SetText( "total_money", KCommaSeting::Set(m_nCash) );			
	}	
	InvalidateRect();
}

void View_ExchangeofMoney::OnLink( LPCSTR szName, lisp::var varParameter)
{
	char str[256];
	int nButton_MtoC[] = { 1000, 3000, 5000, 10000, 50000, 100000};		// 자모전->금전
	int nButton_CtoM[] = {100, 300, 500, 1000, 5000, 10000};					// 금전 -> 자모전

	if( strncmp( szName, "button", 6) == 0) 
	{
		char chTemp[ 6]={NULL,};
		strncpy( &chTemp[0], &szName[ 6], 1);

		if( strncmp( &szName[ 7], "", 1))
			strncpy( &chTemp[1], &szName[ 7], 1);

		int nIndex = _tstoi( chTemp);
		if( nIndex >= 0 && nIndex < 6) 
		{
			m_nchoice_button = nIndex;			
			UpdateData();
		}
	}

	if( stricmp( szName, "ok") == 0) 
	{		
		GetText("choice_money",str, sizeof(str));
		
		if( m_byType == 0) 
		{
			if(KGameSys::ChkItem_Index(31,nButton_MtoC[m_nchoice_button] +nButton_CtoM[m_nchoice_button] ))
			{
				Close();
				KWindowCollector::MBox( KMsg::Make(1161, nButton_MtoC[m_nchoice_button],  nButton_CtoM[m_nchoice_button]).c_str(), MB_YESNO, KWindowCollector::ACTION_EXCHANGEOFMONEY, m_byType, m_nchoice_button);
			}
			else
			{
				KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, 31);

				if( pItemDB)
					KWindowCollector::MBox( KMsg::Make(1081,  pItemDB->GetItemName(), nButton_MtoC[m_nchoice_button] +nButton_CtoM[m_nchoice_button]).c_str(), MB_OK);	
			}
		}
		else
		{
			if(KGameSys::ChkItem_Index(662,nButton_CtoM[m_nchoice_button]))
			{
				if(KGameSys::ChkItem_Index(31,nButton_CtoM[m_nchoice_button]))
				{
					Close();
					KWindowCollector::MBox( KMsg::Make(1162, nButton_CtoM[m_nchoice_button],  (nButton_MtoC[m_nchoice_button]- nButton_CtoM[m_nchoice_button])).c_str(), MB_YESNO, KWindowCollector::ACTION_EXCHANGEOFMONEY, m_byType, m_nchoice_button);
				}
				else
				{
					KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, 31);

					if( pItemDB)
						KWindowCollector::MBox( KMsg::Make(1081,  pItemDB->GetItemName(), nButton_CtoM[m_nchoice_button]).c_str(), MB_OK);	
				}
			}
			else
			{
				KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, 662);

				if( pItemDB)
					KWindowCollector::MBox( KMsg::Make(1081,  pItemDB->GetItemName(), nButton_CtoM[m_nchoice_button]).c_str(), MB_OK);	
			}
		}
	} 
	else if( stricmp( szName, "cancal") == 0) 
	{		
		Close();
	}
	else
		KHyperView::OnLink( szName, varParameter);
}


void View_ExchangeofMoney::OnDelete()
{
	KGameSys::ReleaseMoveLock();
}

/*
void View_ExchangeofMoney::OnCancel()
{ 
	KGameSys::ReleaseMoveLock();

	ReleaseCapture();
	Control::CContext::UnlockCapture();
	Close();
}
*/

void View_ExchangeofMoney::OnSetType( BYTE byType)
{
	m_byType = byType;

	UpdateData();
}




//--------------------------------------------------------------------------------------------------------------//
// View_BlackJack <= 칼 21 (Kal_21) 
// sea 20051101
// 카드의 숫자가 21에가까우면 이기는 
//--------------------------------------------------------------------------------------------------------------//

void View_BlackJack::OnInit()
{	
	KGameSys::MoveLock();


	// 초기화 변수들... 	
	m_before_Seq= m_nSequence = -1 ;	

	m_nNpc_Sum = m_nUser_Sum = m_nNPC_CardNum = m_nUser_CardNum = 0;
	m_nJob = KMainCharInfo::m_byJob;		
	SetText( "name", KMainCharInfo::m_szName.c_str());
	SetText( "npcname", KMsg::Get( 1167));		// NPC_name 칼 21 도사 

	OnImageLoad();

	hOldFont = this->m_hFont;	
	hFont = Control::CreateFont(Control::CodePageToLanguage(KGameSys::m_nACP), FONT_HEIGHT , FW_BOLD);

	if( OnGetItemCount(ITEM_NUM) == 0 )
	{		// 금전이 없을때 
		KWindowCollector::MBox( KMsg::Make(1164, MIN_CASH_COUNT ).c_str(), MB_OK);		
		Close();
		return;
	}

	SetText( "cash_count", KCommaSeting::Set( OnGetItemCount(ITEM_NUM)));

	if( KMainCharInfo::m_byLevel >= 30  )		//  레벨제한 30
	{
		if(  OnGetItemCount(ITEM_NUM) >= MIN_CASH_COUNT  )		// 최소 금전 110개를 가지고 있어야한다. (662-> 금전 아이템 번호)
		{			
			if( m_nSequence == -1 )
			{
                KSocket::WritePacketAutoCrc(C2S_KAL21, "b", 0);
				m_nSequence = 0;

				UpdateData();
			}		
			else
			{
				UpdateData();
			}
		}
		else
		{			
			KWindowCollector::MBox( KMsg::Make(1164, MIN_CASH_COUNT ).c_str(), MB_OK);			//금전이 최소 30개가 있어야 한다. . 	
			Close();
		}
	}
	else
	{
		Close();

		KWindowCollector::MBox(1158, MB_OK);

	}	

	UpdateData();
}

void View_BlackJack::OnDelete()
{
	int i;

	for(i =0; i < 3 ; i++)	// 사람카드 NPC 
	{
		SAFE_RELEASE(Character_Image[i]);
		SAFE_RELEASE(NPC_Image[i]);
	}

	for(i =0; i < CARD_COUNTLIMIT ; i++)		// 카드 개수 1~10 모두 10장
	{
		SAFE_RELEASE(Card_Image[i]);
	}

	KHyperView* pView = (KHyperView* )KWindowCollector::Find("selcountnormal2") ;
	if( pView)
	{			// 배팅
		KWindowCollector::CloseReservation("selcountnormal2");
	}

	KGameSys::ReleaseMoveLock();			
}

void View_BlackJack::UpdateData()
{	
	HyperElement::CButton* pButton = NULL;	

	SetText( "cash_count", KCommaSeting::Set( OnGetItemCount(ITEM_NUM)));	// USER 의 금전의 개수 

#ifdef _DEBUG
	SetText( "sum_NPC", KCommaSeting::Set(m_nNpc_Sum));		// NPC 카드 수의 합
	SetText( "sum_User", KCommaSeting::Set(m_nUser_Sum));	// USER 카드 수의 합
#endif

	switch(m_nSequence) {
	case 0:		
		{
			pButton = ( HyperElement::CButton*) FindElement( "batting");
			if(pButton)			pButton->m_bShow = TRUE;
			pButton = ( HyperElement::CButton*) FindElement( "giving_up");
			if(pButton)			pButton->m_bShow = TRUE;	

			SetText("batting", KMsg::Get(1170));		// 배팅
			SetText("giving_up", KMsg::Get(1173));
			return;
		}
		break;
	case 1:
	case 2:
		//		if( m_before_Seq == m_nUser_CardNum)
		{
			pButton = ( HyperElement::CButton*) FindElement( "batting");
			if(pButton)			pButton->m_bShow = TRUE;
			pButton = ( HyperElement::CButton*) FindElement( "giving_up");
			if(pButton)			pButton->m_bShow = TRUE;	

			SetText("batting", KMsg::Get(1174));		// user 카드 더 받기
			SetText("giving_up", KMsg::Get(1175));		// user 카드 그만 받기
		}
		return;
	case 3:		
		{		// NPC카드 받는 동안은 버튼이 안보인다. 
			pButton = ( HyperElement::CButton*) FindElement( "batting");
			if(pButton)			pButton->m_bShow = FALSE;
			pButton = ( HyperElement::CButton*) FindElement( "giving_up");
			if(pButton)			pButton->m_bShow = FALSE;	
		}
		return;
	case 4:
		{
			pButton = ( HyperElement::CButton*) FindElement( "batting");
			if(pButton)			pButton->m_bShow = TRUE;
			pButton = ( HyperElement::CButton*) FindElement( "giving_up");
			if(pButton)			pButton->m_bShow = TRUE;	

			SetText("batting", KMsg::Get(1172));
			SetText("giving_up", KMsg::Get(1173));
		}
		return;
	}

	// 나머지 상황에서는 버튼이 안보인다.
	pButton = ( HyperElement::CButton*) FindElement( "batting");
	if(pButton)			pButton->m_bShow = FALSE;
	pButton = ( HyperElement::CButton*) FindElement( "giving_up");
	if(pButton)			pButton->m_bShow = FALSE;	

	InvalidateRect();
}

void View_BlackJack::OnLink( LPCSTR szName, lisp::var param)
{		

	if( stricmp( szName,"batting") == 0)
	{
		if( m_nSequence == 0)
		{
			KHyperView* pView = (KHyperView* )KWindowCollector::Find("selcountnormal2") ;
			if( !pView)
			{			// 배팅
				pView =(KHyperView*) KWindowCollector::Load("selcountnormal2");				
				pView->OnSetType(2);
			}
		}
		else if( (m_nSequence == 1 || m_nSequence == 2) &&  m_before_Seq == m_nUser_CardNum)
		{
            KSocket::WritePacketAutoCrc(C2S_KAL21, "bb", 2, 0);
		}
		else if( m_nSequence == 4)
		{
			if( OnGetItemCount(ITEM_NUM) >= MIN_CASH_COUNT  && KGameSys::ChkItem_Index(662, MIN_CASH_COUNT))		// 최소 금전 20개를 가지고 있어야한다. (662-> 금전 아이템 번호)
			{			
				// 초기화 변수들... 	
				m_before_Seq= m_nSequence = -1 ;	
				m_nNpc_Sum = 	m_nUser_Sum = m_nNPC_CardNum = m_nUser_CardNum = 0;

                KSocket::WritePacketAutoCrc(C2S_KAL21, "b", 0);
				m_nSequence =0;

				UpdateData();

			}
			else
			{
				KWindowCollector::MBox( KMsg::Make(1164,  MIN_CASH_COUNT ).c_str(), MB_OK);			//금전이 최소 30개가 있어야 한다. . 	
				Close();
			}
		}
	}
	else if( stricmp( szName, "giving_up") == 0 )
	{	// 포기
		KHyperView* pView = (KHyperView* )KWindowCollector::Find("selcountnormal2") ;
		if( pView)
		{			// 배팅
			KWindowCollector::CloseReservation("selcountnormal2");
		}

		if( m_nSequence == 0)
		{
            KSocket::WritePacketAutoCrc(C2S_KAL21, "bb", 1, 1);
			Close();			
		}
		else if( m_nSequence == 1 || m_nSequence == 2 &&  m_before_Seq == m_nUser_CardNum)
		{
            KSocket::WritePacketAutoCrc(C2S_KAL21, "b", 3);
		}
		else if(m_nSequence == 4)
		{
			Close();
		}


	}
	else KHyperView::OnLink( szName, param);		
}		

char* View_BlackJack::ProcessPacket( char* p)
{
	BYTE byType;
	BYTE byNPCCard, byCharCard;
	p =	ReadPacket( p, "b", &byType);

	m_nSequence = byType;

	switch(byType) {
	case 0:		// 클라이언트와 서버의 user 정보가 틀림 
		ASSERT(FALSE);
		break;
	case 1:	// NPC, USER 카드 받기 처음 배팅전
		p =	ReadPacket( p, "bb", &byCharCard, &byNPCCard);	
		m_nNpc_Card[m_nNPC_CardNum++] = byNPCCard-1;
		m_nChar_Card[m_nUser_CardNum++] = byCharCard-1;		
		m_nNpc_Sum = byNPCCard;
		m_nUser_Sum = byCharCard;
		break;
	case 2:	// 배팅후 USER 카드만 받기 
		p =	ReadPacket( p, "b", &byCharCard);			
		m_nChar_Card[m_nUser_CardNum++] = byCharCard-1;				
		break;
	case 3:		// NPC카드 받기 
		p =	ReadPacket( p, "b", &byNPCCard);			
		m_nNpc_Card[m_nNPC_CardNum++] = byNPCCard-1;		
		break;
	case 4:		// result 
		p =	ReadPacket( p, "b", &byResult );	
		break;
	default:
		break;
	}

	UpdateData();

	return p;
}


void View_BlackJack::OnSetCount(int ncount)
{		
	if( m_nSequence != 0)
		return;
	if(  OnGetItemCount(ITEM_NUM) >= ncount)
	{	// 배팅한 갯수만큼 금전이 있을때
		m_nbatting_money = ncount;		
		std::string s = KMsg::Make(159, ncount);
		KGameSys::AddInfoMessage( s.c_str(), TEXTCOLOR_ORANGE);
		XSoundSystem::PlaySound( "egb003",CGame_Character::m_Master->m_vPosi,TRUE);
        KSocket::WritePacketAutoCrc(C2S_KAL21, "bbd", 1, 0, m_nbatting_money);
	}
	else
	{	// 배팅한 갯수보다 적을때 

		KWindowCollector::MBox( KMsg::Make(1164,  ncount).c_str(), MB_OK);			//금전의 배팅숫자보다 부족하다는 메세지 	
	}	
}


int View_BlackJack::OnGetItemCount(int nItemNumber)
{
	for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
	{						
		CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];		 
		if( r.wIndex == ITEM_NUM)
		{
			return r.nNum;
		}
	}
	return 0;
}
void View_BlackJack::OnPaint()
{
	PaintWithDC();
	int point_x ;	// card button x, y
	int point_y;	
	static int size_x;		// face x,y
	static int size_y;
	int i, j;
	int user_start, npc_start;
	char ch_NpcCard[256];
	char ch_UserCard[256];


	HyperElement::CButton* pButton = NULL;

	HyperElement::CEdit* pEdit = (HyperElement::CEdit*) FindElement("result_text");


	// card image draw 
	if( m_nSequence >= 1)
	{
		pButton = ( HyperElement::CButton*) FindElement("npc_card01");
		point_x = pButton->m_pt.x;
		point_y = pButton->m_pt.y + CARD_BUTTONIMAGE;

		if( m_before_Seq > -1)
		{
			OnDrawTexture(point_x, point_y,Card_Image[m_nNpc_Card[0]], true, 0);
		}
		else
		{
			OnDrawCard(point_x, point_y, Card_Image[m_nNpc_Card[0]], -1 );
		}		

		pButton = ( HyperElement::CButton*) FindElement( "character_card01");
		point_x = pButton->m_pt.x;
		point_y = pButton->m_pt.y+ CARD_BUTTONIMAGE;		// page 의 위치를 얻어와서 50의 오차가 생긴다.

		if( m_before_Seq > 0)
		{
			OnDrawTexture(point_x, point_y,Card_Image[m_nChar_Card[0]], true, 0);
		}
		else
		{
			OnDrawCard(point_x, point_y, Card_Image[m_nChar_Card[0]], 0 );
		}		
	}


	if( m_nSequence >= 2 )
	{
		if( m_nUser_CardNum > 4)
		{
			user_start = m_nUser_CardNum - 4;
		}
		else
		{
			user_start = 0;
		}

		for( i =0; i < user_start; i++  )
		{
			sprintf(ch_UserCard, "character_card%02d",i+5);
			pButton = ( HyperElement::CButton*) FindElement(ch_UserCard);
			point_x = pButton->m_pt.x;
			point_y = pButton->m_pt.y+ CARD_BUTTONIMAGE;		// page 의 위치를 얻어와서 50의 오차가 생긴다.
			OnDrawTexture(point_x, point_y,Card_Image[m_nChar_Card[i]], true, 0);
		}

		for( j =user_start; j < m_nUser_CardNum-1; j++  )
		{
			sprintf(ch_UserCard, "character_card%02d",(j+1-user_start) );
			pButton = ( HyperElement::CButton*) FindElement(ch_UserCard);
			point_x = pButton->m_pt.x;
			point_y = pButton->m_pt.y+ CARD_BUTTONIMAGE;		// page 의 위치를 얻어와서 50의 오차가 생긴다.
			OnDrawTexture(point_x, point_y,Card_Image[m_nChar_Card[j]], true, 0);
		}

		sprintf(ch_UserCard, "character_card%02d",m_nUser_CardNum-user_start);

		pButton = ( HyperElement::CButton*) FindElement(ch_UserCard);
		point_x = pButton->m_pt.x;
		point_y = pButton->m_pt.y+ CARD_BUTTONIMAGE;		// page 의 위치를 얻어와서 50의 오차가 생긴다.

		if( m_before_Seq < m_nUser_CardNum)
		{				
			OnDrawCard(point_x, point_y, Card_Image[m_nChar_Card[m_nUser_CardNum-1]],m_nUser_CardNum-1 );
		}
		else
		{
			OnDrawTexture(point_x, point_y,Card_Image[m_nChar_Card[m_nUser_CardNum-1]], true,0);
		}
	}

	if( m_nSequence >= 3)
	{
		if( m_nNPC_CardNum > 4)
		{
			npc_start = m_nNPC_CardNum - 4;
		}
		else
		{
			npc_start = 0;
		}

		for( i =0; i < npc_start; i++  )
		{
			sprintf(ch_NpcCard, "npc_card%02d",i+5);
			pButton = ( HyperElement::CButton*) FindElement(ch_NpcCard);
			point_x = pButton->m_pt.x;
			point_y = pButton->m_pt.y+ CARD_BUTTONIMAGE;		// page 의 위치를 얻어와서 50의 오차가 생긴다.
			OnDrawTexture(point_x, point_y,Card_Image[m_nNpc_Card[i]], true, 0);
		}

		for( j =npc_start; j < m_nNPC_CardNum-1; j++  )
		{
			sprintf(ch_NpcCard, "npc_card%02d",(j+1-npc_start) );
			pButton = ( HyperElement::CButton*) FindElement(ch_NpcCard);
			point_x = pButton->m_pt.x;
			point_y = pButton->m_pt.y+ CARD_BUTTONIMAGE;		// page 의 위치를 얻어와서 50의 오차가 생긴다.
			OnDrawTexture(point_x, point_y,Card_Image[m_nNpc_Card[j]], true, 0);
		}

		sprintf(ch_NpcCard, "npc_card%02d",m_nNPC_CardNum-npc_start);
		pButton = ( HyperElement::CButton*) FindElement(ch_NpcCard);
		point_x = pButton->m_pt.x;
		point_y = pButton->m_pt.y+ CARD_BUTTONIMAGE;		// page 의 위치를 얻어와서 50의 오차가 생긴다.

		if( m_before_Seq < m_nUser_CardNum+m_nNPC_CardNum-1)
		{				
			OnDrawCard(point_x, point_y, Card_Image[m_nNpc_Card[m_nNPC_CardNum-1]], m_nUser_CardNum+m_nNPC_CardNum-2 );
		}
		else
		{
			OnDrawTexture(point_x, point_y,Card_Image[m_nNpc_Card[m_nNPC_CardNum-1]], true,0);
		}
	}


	// user character face	
	OnDrawTexture(m_ptNPC.x, m_ptNPC.y, NPC_Image[0], false,0);
	OnDrawTexture(m_ptUser.x, m_ptUser.y, Character_Image[0], false,0);

	switch(m_nSequence)
	{
	case 0:
		pEdit->m_editor.PresetColor(TEXTCOLOR_GENERAL);
		pEdit->m_editor.PresetFont(hOldFont,15);
		SetText( "result_text", KMsg::Get(1163));
		break;
	case 1:
	case 2:
	case 3:
		pEdit->m_editor.PresetColor(TEXTCOLOR_GENERAL);
		pEdit->m_editor.PresetFont(hOldFont,15);
		SetText("result_text", KMsg::Get(1168));
		break;
	case 4:		
		if( m_before_Seq == m_nUser_CardNum+m_nNPC_CardNum-1)
		{
			if(byResult == 0)
			{
				pEdit->m_editor.PresetColor(TEXTCOLOR_BLUE);
				pEdit->m_editor.PresetFont(hFont,15);
				SetText( "result_text", KMsg::Get( 356));
				OnDrawTexture(m_ptNPC.x, m_ptNPC.y, NPC_Image[2], false,0);
				OnDrawTexture(m_ptUser.x, m_ptUser.y, Character_Image[1], false,0);
			}
			else
			{
				pEdit->m_editor.PresetColor(TEXTCOLOR_RED);
				pEdit->m_editor.PresetFont(hFont,15);
				SetText( "result_text", KMsg::Get( 358));
				OnDrawTexture(m_ptNPC.x, m_ptNPC.y, NPC_Image[1], false,0);
				OnDrawTexture(m_ptUser.x, m_ptUser.y, Character_Image[2], false,0);
			}
		}
		break;

	}

	InvalidateRect();

}
void View_BlackJack::OnImageLoad()
{
	char szfileName[256];
	char szName[256];
	int i = 0;
	HyperElement::CButton* pButton = NULL;

	XSystem::SetPath( 0, "Data\\HyperText\\");		// 파일읽어올 위치 

	pButton = ( HyperElement::CButton*) FindElement( "npc_face");
	m_ptNPC.x = pButton->m_pt.x;
	m_ptNPC.y = pButton->m_pt.y;	

	pButton = ( HyperElement::CButton*) FindElement( "character_face");
	m_ptUser.x = pButton->m_pt.x;
	m_ptUser.y = pButton->m_pt.y;	

	for( i =0; i <3 ; i++ )
	{
		sprintf(szName, "character%02d%02d.GTX",m_nJob, i );
		Character_Image[i] = CTexture::Load(szName, CTexture::NO_MIPMAP);
		sprintf(szName, "npc%02d.GTX",i );
		NPC_Image[i] = CTexture::Load(szName, CTexture::NO_MIPMAP);
	}

	for( int i =0; i < CARD_COUNTLIMIT ; i++ )
	{
		sprintf(szfileName, "%02d.GTX", i+1 );
		Card_Image[i] = CTexture::Load(szfileName, CTexture::NO_MIPMAP );
	}

}

void View_BlackJack::OnDrawCard(int x, int y, CTexture* pTexture, int nimage)
{
	static int nCard_num =1;

	if( m_nSequence < 1)
		return ;	

	if( nCard_num == 255 )
		nCard_num = 1;

	if( m_before_Seq == nimage )
	{
		if(nCard_num == 1 )
			XSoundSystem::PlaySound( "egb002",CGame_Character::m_Master->m_vPosi,TRUE);	
		nCard_num+= nCard_num;		// 밝아지는 속도를 빠르게 하려고 
		if( nCard_num >= 255)
		{				
			nCard_num = 255;
			m_before_Seq++;		
			if( m_nSequence >= 2 )
			{
                KSocket::WritePacketAutoCrc(C2S_KAL21, "bb", 2, 1);
				if(m_nUser_CardNum != 1)
					m_nNpc_Sum = m_nNpc_Sum+m_nNpc_Card[m_nNPC_CardNum-1]+1;
			}
			else
			{
				if(m_nUser_CardNum != 1)
					m_nUser_Sum = m_nUser_Sum +m_nChar_Card[m_nUser_CardNum-1]+1;
			}
		}
		OnDrawTexture(x, y,pTexture, true,  nCard_num);	
	}
}

void View_BlackJack::OnDrawTexture(int x, int y, CTexture* pTexture, BOOL bButton, int nDis)
{	// 그려질 위치, 그릴 텍스쳐, 카드와 얼굴 구분, 투명도 ( 점점 밝아지게 그리기) 0 이면 효과 없이 그냥 그린다. 
	RECT clip;

	clip.left = m_ptWindow.x+ x;
	clip.top = m_ptWindow.y +y;

	if(bButton)	// bButton == TRUE 이면 카드이다. 
	{		
		clip.right = m_ptWindow.x+ x+CARD_WIDTH;
		clip.bottom = m_ptWindow.y + y+ CARD_HEIGHT;	
	}
	else
	{
		clip.right = m_ptWindow.x+ x+FACE_WIDTH;
		clip.bottom = m_ptWindow.y + y+ FACE_HEIGHT;
	}

	if( nDis == 0)		// 투명도 없이 그냥 선명하게 그리기
	{
		FillRectWithD3D( 
			(float) clip.left, 
			(float) clip.top, 
			(float) clip.right, 
			(float) clip.bottom, 
			D3DCOLOR_ARGB( 255, 255, 255, 255), 
			pTexture->m_pTexture, 
			0);
	}
	else
	{		// 넘어오는 숫자로 그리기 
		FillRectWithD3D( 
			(float) clip.left, 
			(float) clip.top, 
			(float) clip.right, 
			(float) clip.bottom, 
			D3DCOLOR_ARGB( nDis, 255, 255, 255), 
			pTexture->m_pTexture, 
			0);	
	}

	UpdateData();
}


//--------------------------------------------------------------------------------------------------------------//
// View_Recommended_Event
//--------------------------------------------------------------------------------------------------------------//
void View_Recommended_Event::OnInit() {
	KGameSys::MoveLock();

	SetText( "count", "");
	UpdateData();		
}

void View_Recommended_Event::OnDelete()
{
	KGameSys::ReleaseMoveLock();	
}

void View_Recommended_Event::OnOK(){
	char buf[ MAX_PATH];

	GetText( "count", buf, MAX_PATH);
	if( strlen( buf) <= LEN_PLAYERNAME && strlen( buf) > 0)
	{


			if( KMainCharInfo::m_byLevel < 5)
				KGameSys::AddInfoMessage( KMsg::Make( 403, 5).c_str(), TEXTCOLOR_INFOMSG );
			else
			{
                KSocket::WritePacketAutoCrc(C2S_EVENT , "bs", EVENT_SPONSOR, buf);
			}
	
		Close();
	}
}

void View_Recommended_Event::UpdateData()
{
	InvalidateRect();
}


//--------------------------------------------------------------------------------------------------------------//
// View_ChangeName_MSG
//--------------------------------------------------------------------------------------------------------------//
void View_ChangeName_MSG::OnInit()
{
	m_strNewName = "";
	m_byType = 0;

	KGameSys::MoveLock();
	SetCapture();
	Control::CContext::LockCapture();

	POINT pos;
	pos.x = KWindowCollector::GetViewWidth()/2 - m_sizeWindow.cx/2;
	pos.y = KWindowCollector::GetViewHeight()/2 - m_sizeWindow.cy/2;
	OnMove( pos);
}

void View_ChangeName_MSG::UpdateData()
{
	InvalidateRect();
}

void View_ChangeName_MSG::OnDelete()
{
	KGameSys::ReleaseMoveLock();

	ReleaseCapture();
	Control::CContext::UnlockCapture();
}

void View_ChangeName_MSG::OnLink( LPCSTR szName, lisp::var param)
{
	if( stricmp( szName, "ok") == 0) {
		if( m_byType == 0)
		{
            KSocket::WritePacketAutoCrc( C2S_CHANGEPLAYERNAME, "s", m_strNewName.c_str() );
		}
		else
		{
            KSocket::WritePacketAutoCrc( C2S_CHANGEGUILDNAME, "s", m_strNewName.c_str() );
		}

		HyperElement::CButton* pButton = NULL;
		pButton = ( HyperElement::CButton*) FindElement( "ok");
		if( pButton) pButton->m_bShow = FALSE;
		pButton = ( HyperElement::CButton*) FindElement( "close");
		if( pButton) pButton->m_bShow = FALSE;

		HyperElement::CEdit* pEdit = ( HyperElement::CEdit*) FindElement( "msg");
		if (pEdit)
			pEdit->SetText( KMsg::Get( 1049));

		UpdateData();
	} else if( stricmp( szName, "close") == 0) {
		Close();
	}
}

void View_ChangeName_MSG::OnSetType( BYTE byType)
{
	m_byType = byType;
	if( byType == 0)
	{
		// 캐릭터 이름 변경
		HyperElement::CEdit* pEdit = ( HyperElement::CEdit*) FindElement( "msg");
		if (pEdit)
			pEdit->SetText( KMsg::Make( 1039, KMainCharInfo::m_szName.c_str(), m_strNewName.c_str()).c_str());
	}
	else
	{
		// 부 이름 변경
		HyperElement::CEdit* pEdit = ( HyperElement::CEdit*) FindElement( "msg");
		if (pEdit)
			pEdit->SetText( KMsg::Make( 1040, KMainCharInfo::m_szGuildName.c_str(), m_strNewName.c_str()).c_str());
	}
	UpdateData();
}

void View_ChangeName_MSG::SetMsg( const char* p, BOOL bSuccess)
{
	HyperElement::CEdit* pEdit = ( HyperElement::CEdit*) FindElement( "msg");
	if (pEdit)
		pEdit->SetText( p);		

	HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "close");
	if( pButton)
	{
		pButton->m_bShow = TRUE;
		pButton->SetText( KMsg::Get( 101));
	}
	UpdateData();
}


//--------------------------------------------------------------------------------------------------------------//
// View_ChangeName
//--------------------------------------------------------------------------------------------------------------//
void View_ChangeName::OnInit()
{
	POINT pos;
	pos.x = KWindowCollector::GetViewWidth()/2 - m_sizeWindow.cx/2;
	pos.y = KWindowCollector::GetViewHeight()/2 - m_sizeWindow.cy/2;
	OnMove( pos);
}

void View_ChangeName::UpdateData()
{
	InvalidateRect();
}

void View_ChangeName::OnLink( LPCSTR szName, lisp::var param) {
	if( stricmp( szName, "ok") == 0) {
		std::string str="";
		HyperElement::CEdit* pEdit = ( HyperElement::CEdit*) FindElement( "newname");
		if (pEdit)
			pEdit->GetText( &str);

		if( str.size() <= 0)
			return;

		View_ChangeName_MSG* Msg = ( View_ChangeName_MSG*) KWindowCollector::Load( "changename_msg");
		if( Msg)
		{
			Msg->m_strNewName = str;
			Msg->OnSetType( m_byType);
			Close();
		}
	} else if( stricmp( szName, "close") == 0) {
		Close();
	}
}

void View_ChangeName::OnSetType( BYTE byType)
{
	m_byType = byType;
	if( byType == 0)
	{
		// 캐릭터 이름 변경
		SetText( "title1", KMsg::Get( 1035));
		SetText( "title2", KMsg::Get( 1036));

		HyperElement::CEdit* pEdit = ( HyperElement::CEdit*) FindElement( "name");
		if (pEdit)
			pEdit->SetText( KMainCharInfo::m_szName.c_str());			
	}
	else
	{
		if( KMainCharInfo::GetGuildID() == 0)
			Close();

		// 부 이름 변경
		SetText( "title1", KMsg::Get( 1037));
		SetText( "title2", KMsg::Get( 1038));

		HyperElement::CEdit* pEdit = ( HyperElement::CEdit*) FindElement( "name");
		if (pEdit)
			pEdit->SetText( KMainCharInfo::m_szGuildName.c_str());
	}
	UpdateData();
}


//--------------------------------------------------------------------------------------------------------------//
// View_DiceEvent_Select
//--------------------------------------------------------------------------------------------------------------//
void View_DiceEvent_Select::OnInit()
{
	m_byCoin = 0;
	SetTexti( "coin", m_byCoin);

	KGameSys::MoveLock();
	SetCapture();
	Control::CContext::LockCapture();
}

void View_DiceEvent_Select::OnDelete()
{
	KGameSys::ReleaseMoveLock();

	ReleaseCapture();
	Control::CContext::UnlockCapture();
}

void View_DiceEvent_Select::OnLink( LPCSTR szName, lisp::var param)
{
	int nSelect=-1;
	if( stricmp( szName, "minus") == 0) {
		m_byCoin--;
		if( m_byCoin > 200)	m_byCoin = 0;
	} else if( stricmp( szName, "plus") == 0) {
		m_byCoin++;
		if( m_byCoin > 10)	m_byCoin = 10;
	} else if( stricmp( szName, "case1") == 0) {
		// 작은 수
		nSelect=0;
	} else if( stricmp( szName, "case2") == 0) {
		// 큰 수
		nSelect=1;
	} else if( stricmp( szName, "case3") == 0) {
		// 행운의 수
		nSelect=2;
	} else if( stricmp( szName, "case4") == 0) {
		// 최소/최대
		nSelect=3;
	} else if( stricmp( szName, "close") == 0) {
		Close();
		return;
	}

	if( nSelect > -1 && nSelect < 4)
	{
		if( m_byCoin <= 0)
		{
			KGameSys::AddInfoMessage( KMsg::Get( 1062), TEXTCOLOR_FAILED);
			return;
		}

		if( !KGameSys::ChkItem_Index( 649, m_byCoin))
		{
			KGameSys::AddInfoMessage( KMsg::Get( 1058), TEXTCOLOR_FAILED);
			return;
		}
        KSocket::WritePacketAutoCrc(C2S_EVENT, "bbb", EVENT_DICE, (BYTE)nSelect, m_byCoin);
		Close();
	}

	SetTexti( "coin", m_byCoin);
	InvalidateRect();
}


//--------------------------------------------------------------------------------------------------------------//
// View_DiceEvent_Result
//--------------------------------------------------------------------------------------------------------------//
void View_DiceEvent_Result::OnInit()
{
	m_pTexture_One = NULL;
	m_pTexture_Two = NULL;
}

void View_DiceEvent_Result::OnDelete()
{
	SAFE_RELEASE( m_pTexture_One);
	SAFE_RELEASE( m_pTexture_Two);
}

void View_DiceEvent_Result::OnLink( LPCSTR szName, lisp::var param)
{
	if( stricmp( szName, "close") == 0) {
		Close();
	}
}

void View_DiceEvent_Result::OnPaint()
{	
	PaintWithDC();

	RECT rcDraw;
	rcDraw.left   = m_ptWindow.x+30;
	rcDraw.top    = m_ptWindow.y+20;
	rcDraw.right  = m_ptWindow.x+100;
	rcDraw.bottom = m_ptWindow.y+100;

	if( m_pTexture_One)
	{
		FillRectWithD3D(
			(float)rcDraw.left,
			(float)rcDraw.top,
			(float)rcDraw.right,
			(float)rcDraw.bottom,
			D3DCOLOR_ARGB( 255, 255, 255, 255),
			m_pTexture_One->m_pTexture);
	}
	if( m_pTexture_Two)
	{
		FillRectWithD3D(
			(float)rcDraw.left + 120,
			(float)rcDraw.top,
			(float)rcDraw.right + 120,
			(float)rcDraw.bottom,
			D3DCOLOR_ARGB( 255, 255, 255, 255),
			m_pTexture_Two->m_pTexture);
	}
	InvalidateRect();
}

char* View_DiceEvent_Result::ProcessPacket( char* p)
{
	BYTE byDice_One;
	BYTE byDice_Two;

	p = ReadPacket( p, "bb", &byDice_One, &byDice_Two);

	XSystem::SetPath( 0, "");
	char szFileName[MAX_PATH+1];
	sprintf( szFileName, "Data\\HyperText\\dice_0%d.GTX", byDice_One);
	m_pTexture_One = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	sprintf( szFileName, "Data\\HyperText\\dice_0%d.GTX", byDice_Two);
	m_pTexture_Two = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	SetTexti( "dice_one", byDice_One);
	SetTexti( "dice_two", byDice_Two);

	InvalidateRect();

	return p;
}

void View_DiceEvent_Result::OnSetType( BYTE byType)
{
	if( byType)
		SetText( "dice_result", KMsg::Get( 1060));
	else
		SetText( "dice_result", KMsg::Get( 1061));
}


//--------------------------------------------------------------------------------------------------------------//
// View_Redistribution
//--------------------------------------------------------------------------------------------------------------//
void View_Redistribution::OnInit() {		
	KGameSys::MoveLock();
	SetText( "title", KMsg::Get( 484));
	InvalidateRect();		
}

void View_Redistribution::OnDelete()
{
	KGameSys::ReleaseMoveLock();
}

void View_Redistribution::OnLink( LPCSTR szName, lisp::var varParameter)
{		
	if( stricmp( szName, "ok") == 0) {
		OnCancel();
		BOOL bItemFlag = FALSE;			
		for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
		{						
			CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
			// 아이템 인덱스로 구별, 탄생의 돌 == 361 탄생의 돌(PC방) == 501	
			// 유료아이템추가 
			if( r.wIndex == 361 || r.wIndex == 501 || r.wIndex == 1157) 
			{
				if( !KWindowCollector::Find( "redistributionbar"))			
					KWindowCollector::Load( "redistributionbar");			
				bItemFlag = TRUE;
				break;
			}
		}
		if( !bItemFlag)			
			KWindowCollector::MBox( 486, MB_OK);				
	} else if( stricmp( szName, "cancel") == 0) {
		OnCancel();
	} else KHyperView::OnLink( szName, varParameter);		
}


//--------------------------------------------------------------------------------------------------------------//
// View_RedistributionBar
//--------------------------------------------------------------------------------------------------------------//
void View_RedistributionBar::OnInit()
{
	KGameSys::MoveLock();
	SetCapture();
	Control::CContext::LockCapture();

	m_pProgressBar = (HyperElement::CProgressBar *)m_pRoot->FindElement("bar");
	m_pProgressBar->m_bar.SetProgress(0.f);
	m_pProgressBar->m_bar.m_nBrush = CProgress::ENCHANTIMG;	// 임시

	m_nTime = GetTickCount();	
	m_fMaxProgress = 2000.0f;
	m_bClose = FALSE;

	UpdateData();
}

void View_RedistributionBar::OnDelete()
{		
	KGameSys::ReleaseMoveLock();	
	ReleaseCapture();
	Control::CContext::UnlockCapture();
}

void View_RedistributionBar::UpdateData()
{	
	m_nTime = GetTickCount();
	InvalidateRect();
}

void View_RedistributionBar::OnPaint()
{
	if( !m_bClose)
	{
		float fProgress = (float)((GetTickCount() - m_nTime)/10);
		if( fProgress > m_fMaxProgress)
		{
			fProgress = m_fMaxProgress;
			m_bClose = TRUE;
            KSocket::WritePacketAutoCrc(C2S_INITSTAT, "");
			OnCancel();
		}
		else if( fProgress < 0.0f)
		{
			fProgress = 0.0f;
			m_nTime = GetTickCount();
		}

		m_pProgressBar->m_bar.SetProgress( fProgress / m_fMaxProgress);		

		char buf[128]={0,};
		_snprintf( buf, 128, "%d%%", (int)( fProgress * ( 100.0f/m_fMaxProgress)));
		SetText( "Per", buf);

		PaintWithDC();

		InvalidateRect();
	}
}


//--------------------------------------------------------------------------------------------------------------//
// View_ReSetSkill
//--------------------------------------------------------------------------------------------------------------//
void View_ReSetSkill::OnInit() 
{		
	KGameSys::MoveLock();

	SetCapture();
	Control::CContext::LockCapture();

	SetText( "title", KMsg::Get( 511));

	KHyperView* pView = (KHyperView*) KWindowCollector::Find( "resetskill_select");
	if( pView)			
		pView->OnCancel();

	InvalidateRect();		
}

void View_ReSetSkill::OnCancel()
{
	KGameSys::ReleaseMoveLock();

	ReleaseCapture();
	Control::CContext::UnlockCapture();
	Close();
}

void View_ReSetSkill::OnLink( LPCSTR szName, lisp::var varParameter)
{		
	if( stricmp( szName, "ok") == 0) {
		OnCancel();
		BOOL bItemFlag = FALSE;			
		for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
		{						
			CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
			// 아이템 인덱스로 구별, 기회의 돌
			// 유료아이템추가 
			if( r.wIndex == 362 || r.wIndex == 502 || r.wIndex == 1158) 
			{					
				if( !KWindowCollector::Find( "resetskill_select"))			
					KWindowCollector::Load( "resetskill_select");			
				bItemFlag = TRUE;
				break;
			}
		}
		if( !bItemFlag)			
			KWindowCollector::MBox( 512, MB_OK);				
	} else if( stricmp( szName, "cancel") == 0) {
		OnCancel();
	} else KHyperView::OnLink( szName, varParameter);		
}


//--------------------------------------------------------------------------------------------------------------//
// View_ReSetSkill_Select
//--------------------------------------------------------------------------------------------------------------//

void View_ReSetSkill_Select::OnInit()
{
	KGameSys::MoveLock();

	m_nGrade = 1;
	m_nGrade1 = 3;

	UpdateData();
}

void View_ReSetSkill_Select::OnDelete()
{
	KGameSys::ReleaseMoveLock();
}

void View_ReSetSkill_Select::UpdateData()
{
	char buf[ MAX_PATH];
	CElement* pElement = NULL;
	int i, nCur=0;

	for( i = 0; i < MAX_LIST; ++i)
	{
		sprintf( buf, "button%01d", i);
		pElement = FindElement( buf);
		if( pElement) pElement->m_bShow = FALSE;
		sprintf( buf, "skillname%01d", i);
		pElement = FindElement( buf);
		if( pElement) pElement->m_bShow = FALSE;
		sprintf( buf, "grade%01d", i);
		pElement = FindElement( buf);
		if( pElement) pElement->m_bShow = FALSE;
		sprintf( buf, "aftergrade%01d", i);
		pElement = FindElement( buf);
		if( pElement) pElement->m_bShow = FALSE;
	}

	KMacro::CJobSystem* pJobSys = KMacro::CJobSystem::Find( KMainCharInfo::m_byJob);
	if( pJobSys)
	{
		for(KMainCharInfo::t_skillinfo::iterator it = KMainCharInfo::m_vSkillInfo.begin(); it != KMainCharInfo::m_vSkillInfo.end(); ++it)
		{
			DWORD dwIndex = pJobSys->GetSkillIndex( (*it).byIndex);
			KMacro::CSkill* pSkill = KMacro::FindSkill( dwIndex);
			if( pSkill)
			{
				int level = KMainCharInfo::LearnSkillLevel( pSkill->m_nSkillAction);				

				if ( pSkill && !(pSkill->m_nSkillAction == 0 || pSkill->m_nSkillAction == 1 || pSkill->m_nSkillAction == 11) )
				{
					// 등급에 따른 처리
					if ( pSkill->m_byGradeLimit == m_nGrade )
					{
						// 업데이트전 .... 우선 이렇게;;;; 스크립트에 넣거나 서버에서 받아..
						bool bCheck = false;
						if ( pJobSys->m_dwKey == PC_MAGE )
						{
							// 리셋 리스트에 나오지 말아야 할 스킬 목록
							BYTE byTable[] =
							{
								0, 1, 5, 11, 17, 18, 19, 20, 21, 30, 62, 63, 61, 64, 68,
							};

							int nLoopCont = sizeof( byTable );
							for ( int i = 0; i < nLoopCont; ++i )
							{
								if ( pSkill->m_nSkillAction == byTable[ i ] )
								{
									bCheck = true;
									break;
								}
							}
						}
						else if ( pJobSys->m_dwKey == PC_KNIGHT )
						{
							// 리셋 리스트에 나오지 말아야 할 스킬 목록
							BYTE byTable[] =
							{
								0, 1, 11, 14, 15, 18, 30, 35, 62,
							};

							int nLoopCont = sizeof( byTable );
							for ( int i = 0; i < nLoopCont; ++i )
							{
								if ( pSkill->m_nSkillAction == byTable[ i ] )
								{
									bCheck = true;
									break;
								}
							}
						}
						else if ( pJobSys->m_dwKey == PC_ARCHER )
						{
							// 리셋 리스트에 나오지 말아야 할 스킬 목록
							BYTE byTable[] =
							{
								0, 1, 7, 11, 15, 30, 46, 48, 62,
							};

							int nLoopCont = sizeof( byTable );
							for ( int i = 0; i < nLoopCont; ++i )
							{
								if ( pSkill->m_nSkillAction == byTable[ i ] )
								{
									bCheck = true;
									break;
								}
							}
						}
						else if ( pJobSys->m_dwKey == PC_THIEF )
						{
							// 리셋 리스트에 나오지 말아야 할 스킬 목록
							BYTE byTable[] =
							{
								0, 1,
									32, 36, // 무영참, 선풍검(도적 전직3차스킬 2차분이 업데이트되면 여기서 제거되야한다. 그래야 스킬 초기화 목록에 추가된다.)
							};

							int nLoopCont = sizeof( byTable );
							for ( int i = 0; i < nLoopCont; ++i )
							{
								if ( pSkill->m_nSkillAction == byTable[ i ] )
								{
									bCheck = true;
									break;
								}
							}
						}

						if ( bCheck )
						{
							continue;
						}

						if( pSkill->m_byBasicSkill && ( pSkill->m_byLastLevel[0] == 1 || level == 1) )
						{
							;
						}
						else
						{
							// skill name
							sprintf( buf, "skillname%01d", nCur);
							SetText( buf, pSkill->GetName());
							pElement = FindElement( buf);
							if( pElement) pElement->m_bShow = TRUE;

							// skill level
							sprintf( buf, "grade%01d", nCur);
							SetTexti( buf, level);
							pElement = FindElement( buf);
							if( pElement) pElement->m_bShow = TRUE;

							// skill afterlevel						
							sprintf( buf, "aftergrade%01d", nCur);
							if( pSkill->m_byBasicSkill)		SetTexti( buf, 1);
							else							SetTexti( buf, 0);
							pElement = FindElement( buf);
							if( pElement) pElement->m_bShow = TRUE;

							// skill resetbutton
							sprintf( buf, "button%01d", nCur);					
							pElement = FindElement( buf);
							if( pElement) pElement->m_bShow = TRUE;
							
							m_bySkill[ nCur] = (BYTE)pSkill->m_nSkillAction;
							nCur++;
						}
					}
				}
			}
		}
	}	

	InvalidateRect();
}

void View_ReSetSkill_Select::OnLink( LPCSTR szName, lisp::var varParameter)
{
	if( strncmp( szName, "button", 6) == 0)
	{
		char chTemp[ 6]={NULL,};
		strncpy( &chTemp[0], &szName[ 6], 1);
		if( strncmp( &szName[ 7], "", 1))
			strncpy( &chTemp[1], &szName[ 7], 1);

		int nIndex = _tstoi( chTemp);
		if( nIndex >= 0 && nIndex < MAX_LIST)
		{			
			BYTE byDestSkill = m_bySkill[ nIndex];				

			OnCancel();
			if( !KWindowCollector::Find( "resetskillbar"))
			{
				KHyperView* pView = (KHyperView*) KWindowCollector::Load( "resetskillbar");
				if( pView)					
					pView->OnSetType( byDestSkill);
			}	
		}
	}
	else if( stricmp( szName, "gradechk1") == 0)
	{
		m_nGrade = 1;
		UpdateData();
	}
	else if( stricmp( szName, "gradechk2") == 0)
	{
		m_nGrade = 2;
		UpdateData();
	}
	else if( stricmp( szName, "gradechk3") == 0)
	{
		m_nGrade = KMainCharInfo::m_byGrade;
		UpdateData();
	}
	else
		KHyperView::OnLink( szName, varParameter);
}

void View_ReSetSkill_Select::OnCancel()
{ 
	KGameSys::ReleaseMoveLock();

	Close();
}


//--------------------------------------------------------------------------------------------------------------//
// View_ReSetSkillBar
//--------------------------------------------------------------------------------------------------------------//
void View_ReSetSkillBar::OnInit()
{		
	KGameSys::MoveLock();
	
	SetCapture();
	Control::CContext::LockCapture();

	m_pProgressBar = (HyperElement::CProgressBar *)m_pRoot->FindElement("bar");
	m_pProgressBar->m_bar.SetProgress(0.f);
	m_pProgressBar->m_bar.m_nBrush = CProgress::ENCHANTIMG;	// 임시

	m_nTime = GetTickCount();	
	m_fMaxProgress = 2000.0f;
	m_bClose = FALSE;

	UpdateData();
}

void View_ReSetSkillBar::OnDelete()
{
	KGameSys::ReleaseMoveLock();

	ReleaseCapture();
	Control::CContext::UnlockCapture();
}

void View_ReSetSkillBar::UpdateData()
{	
	m_nTime = GetTickCount();
	InvalidateRect();
}

void View_ReSetSkillBar::OnSetType( BYTE byType)
{
	m_bySkill = byType;
}

void View_ReSetSkillBar::OnPaint()
{
	if( !m_bClose)
	{
		float fProgress = (float)((GetTickCount() - m_nTime)/10);
		if( fProgress > m_fMaxProgress)
		{
			fProgress = m_fMaxProgress;
			m_bClose = TRUE;
            KSocket::WritePacketAutoCrc( C2S_SKILLREDISTRIBUTE, "b", m_bySkill);
			OnCancel();
		}
		else if( fProgress < 0.0f)
		{
			fProgress = 0.0f;
			m_nTime = GetTickCount();
		}

		m_pProgressBar->m_bar.SetProgress( fProgress / m_fMaxProgress);		

		char buf[128]={0,};
		_snprintf( buf, 128, "%d%%", (int)( fProgress * ( 100.0f/m_fMaxProgress)));
		SetText( "Per", buf);

		PaintWithDC();

		InvalidateRect();
	}
}


//--------------------------------------------------------------------------------------------------------------//
// View_ChangeGrade			// 2차 전직 -> 전직의 돌 사용시 (take up another job.) -> 설명 
//--------------------------------------------------------------------------------------------------------------//
void View_ChangeGrade::OnInit() 
{		
	KGameSys::MoveLock();

	SetCapture();
	Control::CContext::LockCapture();

	Close();		// 혹시 창이 뜰지 모르는 여부때문에 여기에 바로 닫기를 한다. 

	SetText( "title", KMsg::Get( 1109));		// 전직의 돌로 바꾸기 
	
	KHyperView* pView = (KHyperView*) KWindowCollector::Find( "changegrade_select_ver2");
	if( pView)			
		pView->OnCancel();

	InvalidateRect();	
}

void View_ChangeGrade::OnCancel()
{
	KGameSys::ReleaseMoveLock();

	ReleaseCapture();
	Control::CContext::UnlockCapture();
	Close();
}

void View_ChangeGrade::OnLink( LPCSTR szName, lisp::var varParameter)
{	// onok , oncancel
	KHyperView* pView = NULL;

	if( stricmp( szName, "ok") == 0) {
		OnCancel();		// 현재의 창은 전직의 대한 설명이므로 ok를 눌러도 없어져야한다. 		
		if( !KWindowCollector::Find( "changegrade_select_ver2"))			
			KWindowCollector::Load( "changegrade_select_ver2");		


	} 
	else if( stricmp( szName, "cancel") == 0) 
	{
		OnCancel();
	}
	else KHyperView::OnLink( szName, varParameter);	
}



//--------------------------------------------------------------------------------------------------------------//
// View_ChangeGrade_Select		// 2차 전직 -> 전직의 돌 사용시 (take up another job.)
//--------------------------------------------------------------------------------------------------------------//



void View_ChangeGrade_Select::OnInit()
{
	KGameSys::MoveLock();		// 동작멈 춤 

	SetCapture();
	Control::CContext::LockCapture();	
	
	m_pJobSys = KMacro::CJobSystem::Find(KMainCharInfo::m_byJob);			// 현재 캐릭의 잡 

		
	if(KGameSys::ChkItem_Index(657, 1) )		// 전직의 돌 대신 기회의 돌 체크!
	{
		if( KMainCharInfo::m_byLevel >= 50)
		{
			if( KMainCharInfo::m_byGrade >= GRADE_1 )
			{	
				UpdateData();						// 창 띄우기 
			}
			else
			{											// 이후의 메세지는 조건이 맞지 않았을경우 메세지이다
				KWindowCollector::MBox( 1085, MB_OK);			// 현재 2차 전직의 상태가 아닙니다.
				Close();
			}
		}
		else
		{
			KWindowCollector::MBox( 1084, MB_OK);			//레벨이 50 이상이어야만 사용하실수 있습니다. 
			Close();
		}
	}
	else
	{
	
		KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, 657);

		if( pItemDB)
			KWindowCollector::MBox( KMsg::Make(1081,  pItemDB->GetItemName(), 1).c_str(), MB_OK);			//전직의 돌이 있어야만 전직할수 있습니다. 	
		Close();
	}
	
}

void View_ChangeGrade_Select::OnDelete()
{
	KGameSys::ReleaseMoveLock();			// 움직임 풀기 

	ReleaseCapture();
	Control::CContext::UnlockCapture();
	Close();
}

void View_ChangeGrade_Select::UpdateData()
{

	SetText("context", KMsg::Make(1087, m_pJobSys->m_szName.c_str()).c_str() );		// 현재의 직업 메세지

	HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement("button0");		// 선택할 2차 전직
	if(pButton)
		pButton->SetText(m_pJobSys->GetGrade(GRADE_1));		// 버튼의 내용
	
	pButton = (HyperElement::CButton*) FindElement("button1");
	if(pButton)
		pButton->SetText(m_pJobSys->GetGrade(GRADE_2));

	InvalidateRect();
}

void View_ChangeGrade_Select::OnLink( LPCSTR szName, lisp::var varParameter)
{	
	int nChoiceGrade =0;

	if(strcmp(szName, "button0") == 0)			// 버튼 선택시 message box 가 나감 그리고 서버로 데이타를 보냄 
	{	
		nChoiceGrade = OnChoiceGrade(GRADE_1);
		KWindowCollector::MBox( KMsg::Make(1086, m_pJobSys->GetGrade(KMainCharInfo::m_byGrade), m_pJobSys->GetGrade(GRADE_1)).c_str(), MB_YESNO, KWindowCollector::ACTION_CHANGEGRADE, nChoiceGrade);
		Close();
	}
	else if(strcmp(szName, "button1") == 0)
	{	
		nChoiceGrade = OnChoiceGrade(GRADE_2);
		KWindowCollector::MBox( KMsg::Make(1086, m_pJobSys->GetGrade(KMainCharInfo::m_byGrade), m_pJobSys->GetGrade(GRADE_2)).c_str(), MB_YESNO, KWindowCollector::ACTION_CHANGEGRADE, nChoiceGrade);
		Close();
	}
	else if( stricmp( szName, "cancel") == 0) 
	{
		OnCancel();
	}
	else	
		KHyperView::OnLink( szName, varParameter);
}

int View_ChangeGrade_Select::OnChoiceGrade(int nGrade)
{	// 서버로 보내기 위해서 데이타를 얻는 부분 선택한 직업의 순서를 받아서 보낸다. 
	int m_nGradeArray[6] = {223, 222, 235, 234, 228, 229};		// 0 : 유랑검객, 1 : 장군 2 : 달궁, 3 : 견룡군 장군 4 : 도인, 5 : 중방의장
    
	for( int i =0; i < 6; i++)
	{
		if( strcmp(m_pJobSys->GetGrade(nGrade), KMsg::Make(m_nGradeArray[i]).c_str()) == 0)
		{
			return i;
		}
	}

	KWindowCollector::MBox( 133 , MB_OK);			// 캐릭터의 직업을 못찾았을 경우 
	return 0;
}

void View_ChangeGrade_Select::OnCancel()
{ 
	Close();
}



//--------------------------------------------------------------------------------------------------------------//
// View_ResetSkillofHighergrade			// 상급 기회의 돌로 스킬을 전체 리셋하고 기본 스킬만 남긴다. 
//--------------------------------------------------------------------------------------------------------------//
void View_ResetSkillofHighergrade::OnInit() 
{		
	KGameSys::MoveLock();

	SetCapture();
	Control::CContext::LockCapture();

	
	SetText( "title", KMsg::Get(1113));		//  상급 기회의 돌로 바꾸기 
	SetText( "question", KMsg::Get( 1114));		//  상급 기회의 돌로 바꾸기 
	
	if(KGameSys::ChkItem_Index(661, 1) )		// 상급 기회의 돌 체크!
	{
		UpdateData();						// 창 띄우기 
	}
	else
	{

		KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, 661);

		if( pItemDB)
			KWindowCollector::MBox( KMsg::Make(1081,  pItemDB->GetItemName(), 1).c_str(), MB_OK);			
		Close();
	}

	InvalidateRect();	
}

void View_ResetSkillofHighergrade::OnCancel()
{	
	Close();
}

void View_ResetSkillofHighergrade::OnDelete()
{
	KGameSys::ReleaseMoveLock();			// 움직임 풀기 

	ReleaseCapture();
	Control::CContext::UnlockCapture();
	Close();
}


void View_ResetSkillofHighergrade::OnLink( LPCSTR szName, lisp::var varParameter)
{	
    // onok , oncancel
	KHyperView* pView = NULL;

	if( stricmp( szName, "ok") == 0) 
	{
		Close();
        KSocket::WritePacketAutoCrc(C2S_UPPER_CHANCE_STONE, "");
	} 
	else if( stricmp( szName, "cancel") == 0) 
	{
		Close();
	}
	else KHyperView::OnLink( szName, varParameter);	
}


//--------------------------------------------------------------------------------------------------------------//
// View_Char_Move
//--------------------------------------------------------------------------------------------------------------//
void View_Char_Move::OnInit()
{
	SetText( "id", "");
	SetText( "newid", "");

	HyperElement::CList* pList = (HyperElement::CList*) FindElement( "server");
	if( pList) {
		for( KMacro::t_ServerVec::iterator it = KMacro::m_ServerVec.begin(); it != KMacro::m_ServerVec.end(); ++it)
		{
			if( (*it).byNB != 0)
			{
				KMacro::ServerListItem& rItem = (*it);
				pList->AddString( rItem.name.c_str(), TEXTCOLOR_GENERAL );
			}
		}
		pList->SetCurSel(0);
	}
	InvalidateRect();		
}

void View_Char_Move::OnLink( LPCSTR szName, lisp::var varParameter)
{	
	if( stricmp( szName, "ok") == 0) {
		HyperElement::CList* pList = (HyperElement::CList*) FindElement( "server");
		int nCur = pList->GetCurSel();

		char buf_ID[ MAX_PATH];
		char buf_NEWID[ MAX_PATH];		

		GetText( "id", buf_ID, MAX_PATH);
		GetText( "newid", buf_NEWID, MAX_PATH);
		if( ( strlen( buf_ID) <= LEN_NEWPLAYERNAME && strlen( buf_ID) > 0) && ( strlen( buf_NEWID) <= LEN_NEWPLAYERNAME && strlen( buf_NEWID) > 0) && nCur >= 0)
		{	
			if( g_cFilter.bad( buf_NEWID)) {
				KWindowCollector::MBox( 332, MB_OK);					
			}
			else {
				nCur += 1;
				for( KMacro::t_ServerVec::iterator it = KMacro::m_ServerVec.begin(); it != KMacro::m_ServerVec.end(); ++it)
				{		
					if( (*it).byNB	 != 0)
						nCur-=1;

					if( nCur == 0)
					{								
						BYTE byIP = (*it).byNB;
                        KSocket::WritePacketAutoCrc(C2S_COPYPLAYER, "bss", byIP, buf_ID, buf_NEWID);
						break;
					}					
				}				
				Close();
			}
		}
	} else if( stricmp( szName, "exit") == 0) {			
		Close();
	} else KHyperView::OnLink( szName, varParameter);		
}


//--------------------------------------------------------------------------------------------------------------//
// View_Testserver_Warning
//--------------------------------------------------------------------------------------------------------------//


void View_Testserver_Warning::OnInit()
{
	KGameSys::LoginEffect( TRUE);
	KCamera::SetCameraState( KCamera::CAMERA_LOGIN);

	if( KGameSys::GetClientCountryCode() == 3)
	{
		m_bSleep = FALSE;
		XSystem::SetPath( 0, "");
		m_pTexture = CTexture::Load( "Data\\HyperText\\China_Warning.GTX", CTexture::NO_MIPMAP);
	}

	InvalidateRect();
}

void View_Testserver_Warning::OnDelete()
{
	SAFE_RELEASE( m_pTexture);
}

void View_Testserver_Warning::OnCancel()
{
	KWindowCollector::GameExit();
}

void View_Testserver_Warning::OnLink( LPCSTR szName, lisp::var param)
{
	if( stricmp( szName,"ok") == 0) {
		KNoticeSystem::OpenNoticeWindow();			
		Close();
	}else if( stricmp( szName, "exit") == 0) {
		OnCancel();
	}
}

void View_Testserver_Warning::OnPaint()
{
	if( KGameSys::GetClientCountryCode() == 3)
	{
		if( m_bSleep)
		{				
			Sleep( 3000);

			PaintWithDC();
			InvalidateRect();

			KNoticeSystem::OpenNoticeWindow();
			Close();

			return;
		}

		CTexture* pTexture = m_pTexture;
		if( pTexture)
		{
			FillRectWithD3D_AnisotropicFiltering(
				0.0f,
				0.0f,
				float( KWindowCollector::GetViewWidth()),
				float( KWindowCollector::GetViewHeight()),
				D3DCOLOR_ARGB( 255, 255, 255, 255),
				pTexture->m_pTexture);
		}

		if( !m_bSleep)
			m_bSleep = TRUE;
	}
	else
	{
		PaintWithDC();
		InvalidateRect();
	}
}

//--------------------------------------------------------------------------------------------------------------//
// View_Notice_Window
//--------------------------------------------------------------------------------------------------------------//

void View_Notice_Window::OnInit() 
{
	KGameSys::LoginEffect( TRUE);
	KCamera::SetCameraState( KCamera::CAMERA_LOGIN);
	m_bStart = FALSE;

	if( NoticeRead())
	{
		CElement* pElement = FindElement( "ver");
		if( pElement)	pElement->m_bShow = FALSE;
	}
	else
	{
		m_bStart = TRUE;
		Close();
		return;
	}

	InvalidateRect();
}

void View_Notice_Window::OnCancel() 
{
	KWindowCollector::GameExit();
	m_bStart = FALSE;
}

void View_Notice_Window::OnLink( LPCSTR szName, lisp::var param)
{
	if( stricmp( szName,"ok") == 0)
	{
		CElement* pElement = NULL;

		pElement = FindElement( "c_check");
		if( ((HyperElement::CCheckButton*)pElement)->m_bCheck)			
			WritePrivateProfileInt( "ETC", "NOTICE_SHOW", 0, "./setting.ini");
		else
			WritePrivateProfileInt( "ETC", "NOTICE_SHOW", 1, "./setting.ini");

		m_bStart = TRUE;
		Close();
	}
}

void View_Notice_Window::OnDelete()	
{
	NextWindow();
}

void View_Notice_Window::NextWindow()
{
	if( !m_bStart)
		return;

	if( !KGameSys::m_bDebugClient)
	{
		if( !( KGameSys::m_byTestClient & KGameSys::KOR_TEST))				
			KWindowCollector::Load( "selserver");
		else
			KWindowCollector::Load( "login");
	}
	else
		KWindowCollector::Load( "selserver");
}

BOOL View_Notice_Window::NoticeRead()
{
	XSystem::SetPath( 0, "");
	FILE* fp=NULL;

	switch( KGameSys::GetClientCountryCode())
	{
	case 1:
		{
			if( KGameSys::m_byTestClient & KGameSys::KOR_TEST)
				fp = fopen( "NoticeB.dat", "r");
			else
				fp = fopen( "NoticeA.dat", "r");
		} break;
	case 2:
		fp = fopen( "NoticeE.dat", "r");
		break;
	case 3:
		fp = fopen( "NoticeC.dat", "r");
		break;
	}

	if( !fp)		
		return FALSE;		

	DWORD dwColor=RGB(255,255,255);
	HyperElement::CList* pList = ( HyperElement::CList*) FindElement( "msg");	
	while(1)
	{
		char szLine[256] = {0,};
		char szTemp[256] = {0,};
		int nRed, nGreen, nBlue;
		int nVer;
		if(!fgets(szLine, 256, fp)) 
			break;

		if( !strncmp( szLine, "*COLOR", 6))
		{
			sscanf( szLine, "%s %d %d %d", szTemp, &nRed, &nGreen, &nBlue);
			dwColor=RGB(nRed, nGreen, nBlue);
		}	
		else if( !strncmp( szLine, "*VER", 4))
		{
			sscanf( szLine, "%s %d", szTemp, &nVer);			
		}
		else if( !strncmp( szLine, "<cl>", 4))
		{
			if( pList)
				pList->AddString( " ", dwColor);
		}
		else if( !strncmp( szLine, ";", 1))
		{
			;
		}
		else
		{
			strncpy( szTemp, szLine, strlen(szLine)-1);
			if( pList && strlen(szTemp) > 0)
				pList->AddString( szTemp, dwColor);	
		}
	}

	fclose( fp);

	if( pList)
		pList->SetCurSel(-1);

	return TRUE;
}

//--------------------------------------------------------------------------------------------------------------//
// View_PKBulletin
//--------------------------------------------------------------------------------------------------------------//

void View_PKBulletin::OnInit()
{
	KGameSys::MoveLock();
    KSocket::WritePacketAutoCrc(C2S_PKBULLETININFO, "");
}

void View_PKBulletin::OnDelete()
{
	KGameSys::ReleaseMoveLock();
}

void View_PKBulletin::UpdateData()
{
	InvalidateRect();
}

void View_PKBulletin::OnLink( LPCSTR szName, lisp::var varParameter)
{
	if ( stricmp( szName, "close") == 0 )
	{
		OnCancel();
	}
	else
		KHyperView::OnLink( szName, varParameter );
}

char* View_PKBulletin::ProcessPacket( char* p)
{
	HyperElement::CList* pList00 = (HyperElement::CList*) FindElement( "list00");
	HyperElement::CList* pList01 = (HyperElement::CList*) FindElement( "list01");
	HyperElement::CList* pList02 = (HyperElement::CList*) FindElement( "list02");
	if( pList00 && pList01 && pList02)
	{				
		pList00->SetCurSel(-1);
		pList01->SetCurSel(-1);
		pList02->SetCurSel(-1);

		pList00->AllClear();
		pList01->AllClear();
		pList02->AllClear();

		BYTE byCount;
		p=ReadPacket( p, "b", &byCount);
		for( int i=0; i<byCount; i++)
		{
			CNameList namelist;
			p=ReadPacket( p, "m", &namelist, sizeof(CNameList));

			// 죽인자
			if( strlen( namelist.szName_A) > 0)
				pList00->AddString( namelist.szName_A, RGB( 0,0,0));
			else
				pList00->AddString( " ", RGB( 0,0,0));

			// 죽인자 길드명
			if( strlen( namelist.szGuildName) > 0)
				pList01->AddString( namelist.szGuildName, RGB( 0,0,0));
			else
				pList01->AddString( " ", RGB( 0,0,0));

			// 죽은자(자객)
			if( strlen( namelist.szName_B) > 0)
				pList02->AddString( namelist.szName_B, RGB( 0,0,0));
			else
				pList02->AddString( " ", RGB( 0,0,0));
		}

		UpdateData();
	}

	return p;
}

//--------------------------------------------------------------------------------------------------------------//
// View_CastleWarBar
//--------------------------------------------------------------------------------------------------------------//
void View_CastleWarBar::OnInit()
{		
	KGameSys::MoveLock();
	
	SetCapture();
	Control::CContext::LockCapture();

	m_pProgressBar = (HyperElement::CProgressBar *)m_pRoot->FindElement("bar");
	m_pProgressBar->m_bar.SetProgress(0.f);
	m_pProgressBar->m_bar.m_nBrush = CProgress::ENCHANTIMG;

	m_nTime = GetTickCount();	
	m_fMaxProgress = 2000.0f;
	m_bClose = FALSE;

	UpdateData();
}

void View_CastleWarBar::OnDelete()
{
	KGameSys::ReleaseMoveLock();

	ReleaseCapture();
	Control::CContext::UnlockCapture();
}

void View_CastleWarBar::UpdateData()
{	
	m_nTime = GetTickCount();
	InvalidateRect();
}

void View_CastleWarBar::OnSetType( BYTE byType) {
	m_bySkill = byType;
}

void View_CastleWarBar::OnLink( LPCSTR szName, lisp::var varParameter) {
	if( stricmp( szName, "End") == 0) {
        KSocket::WritePacketAutoCrc(C2S_GUILD, "b", G_WAR_UNFURL_CANCEL);
		OnCancel();
	} else KHyperView::OnLink( szName, varParameter);
}

void View_CastleWarBar::OnPaint()
{
	if( CGame_Character::m_Master)
	{
		if( CGame_Character::m_Master->m_iDie != 0)
		{
            KSocket::WritePacketAutoCrc(C2S_GUILD, "b", G_WAR_UNFURL_CANCEL);
			OnCancel();
		}
	}
	if( !m_bClose)
	{
		float fProgress = (float)((GetTickCount() - m_nTime)/30);
		if( fProgress > m_fMaxProgress)
		{
			fProgress = m_fMaxProgress;
			m_bClose = TRUE;
		}

		m_pProgressBar->m_bar.SetProgress( fProgress / m_fMaxProgress);		

		char buf[128]={0,};
		_snprintf( buf, 128, "%d%%", (int)( fProgress * ( 100.0f/m_fMaxProgress)));
		SetText( "Per", buf);
		InvalidateRect();
	}
	PaintWithDC();		
}


//--------------------------------------------------------------------------------------------------------------//
// View_ScreenInfo
// sea  2006-02-07 
// 최대 글자수는 ( sys 1064 "성의 군주가 결정 되지 않아 점령전 시간이 10분 연장 되었습니다.") 이것이면 
// 이 글자수를 넘어가면 글이 짤린다. 
//--------------------------------------------------------------------------------------------------------------//
void View_ScreenInfo::OnInit() //diob= 비무공지: 영문 62-7=55, 한글 31-3.5=27.5 -> 영문 93-7=86, 한글 46.5-3.5=43
{	
	m_nTime[0] = 0;
	m_nTime[1] = 0;
	m_nTime[2] = 0;
	m_nCompareTime = 10000;
	m_bShowLine[0] = FALSE;
	m_bShowLine[1] = FALSE;
	m_bShowLine[2] = FALSE;
	m_byType = BLUE;
	m_dwColor = RGB( 0, 150, 255);
	UpdateData();
	InvalidateRect();
}

void View_ScreenInfo::OnCancel() {
	if( KWindowCollector::CloseTop())
		return;

	if( NULL == KWindowCollector::Find( "optionmain"))
		KWindowCollector::Load( "optionmain");		
}

void View_ScreenInfo::UpdateData()
{
	POINT pos;
	if( m_byType == TIME_RED || m_byType == TIME_BLUE)
	{
		pos.x = KWindowCollector::GetViewWidth()/2 -(m_sizeWindow.cx/3*2);		
		pos.y = 150;
	}
	else
	{
		pos.x = KWindowCollector::GetViewWidth()/2 -(m_sizeWindow.cx/2);
		pos.y = 80; //diob= 비무공지: 높이 좌표( 높을수록 아래로)
	}
	
	OnMove( pos);
}

void View_ScreenInfo::OnSetType( BYTE byType)
{
	m_byType = byType;
	m_nCompareTime = 10000;

	if( m_byType == BLUE)			m_dwColor = RGB( 0, 150, 255);
	else if( m_byType == RED)		m_dwColor = RGB( 255, 80, 80);
	else if( m_byType == ETC)		m_dwColor = RGB( 255, 120, 60);
	else if( m_byType == TIME_RED)		
	{
		m_dwColor = RGB( 255, 80, 80);
		m_nCompareTime = 3000;		
	}
	else if( m_byType == WHITE )	m_dwColor = RGB( 254, 254, 254);
	else if( m_byType == NOTICE)		
	{
		m_dwColor = RGB( 255, 60, 60);
		m_nCompareTime = 15000;
	}
	else if( m_byType == TIME_BLUE)		
	{
		m_dwColor = RGB( 0, 130, 255);
		m_nCompareTime = 3000;
	}
	


	CLabel* pLabel = (CLabel*)FindElement( "title");//CElement
	if( pLabel)
		pLabel->m_nColor = m_dwColor;

	pLabel = (CLabel*)FindElement( "title2");//CElement	두개 이상의 글이 뜰때에 위해서 색깔 설정 
	if( pLabel)
		pLabel->m_nColor = m_dwColor;

	pLabel = (CLabel*)FindElement( "title3");//CElement	두개 이상의 글이 뜰때에 위해서 색깔 설정 
	if( pLabel)
		pLabel->m_nColor = m_dwColor;

	UpdateData();

}

void View_ScreenInfo::SetLine( LPCTSTR lpStr)
{		
	char szLine[MAX_PATH]={0,};
	int nSkip = (69 - (int)strlen(lpStr)) / 2 - 3;

	if (nSkip < 0)
		nSkip = 0;

	for( ;nSkip--;)
	{
		strcat( szLine, " ");
	}
	strcat( szLine, lpStr);

	if( m_byType == TIME_RED || m_byType == TIME_BLUE)
	{
		if( !m_bShowLine[2])
		{
			SetText( "title3", szLine);
			m_bShowLine[2] = TRUE;
			m_nTime[2] = GetTickCount();
		}
	}
	else 
	{
		if( !m_bShowLine[0])
		{
			SetText( "title", szLine);
			m_bShowLine[0] = TRUE;
			m_nTime[0] = GetTickCount();
		}
		else if( m_bShowLine[0] && !m_bShowLine[1])
		{
			SetText( "title2", szLine);
			m_bShowLine[1] = TRUE;
			m_nTime[1] = GetTickCount();
		}
		else if( m_bShowLine[0] && m_bShowLine[1])
		{
			char buf_ID[ MAX_PATH];
			GetText( "title2", buf_ID, MAX_PATH);
			SetText( "title", buf_ID);
			SetText( "title2", szLine);
			m_bShowLine[0] = TRUE;
			m_bShowLine[1] = TRUE;
			m_nTime[0] = m_nTime[1];
			m_nTime[1] = GetTickCount();
		}
	}

	InvalidateRect();	
}

void View_ScreenInfo::OnPaint()
{
	BOOL bFlag=FALSE;
	
	if( m_byType == TIME_RED || m_byType == TIME_BLUE)
	{
		if( m_bShowLine[2])
		{
			DWORD dwTick = GetTickCount();
			if( dwTick - m_nTime[2] > m_nCompareTime) 
			{
				SetText( "title3", "");
				m_bShowLine[2] = FALSE;
				bFlag=TRUE;				
			}
		}
	}
	else
	{
		if( m_bShowLine[0])
		{
			DWORD dwTick = GetTickCount();
			if( dwTick - m_nTime[0] > m_nCompareTime) 
			{
				SetText( "title", "");
				m_bShowLine[0] = FALSE;
				bFlag=TRUE;

				if( m_bShowLine[1])
				{
					char buf_ID[ MAX_PATH];
					GetText( "title2", buf_ID, MAX_PATH);
					SetText( "title", buf_ID);
					SetText( "title2", "");
					m_bShowLine[0] = TRUE;
					m_bShowLine[1] = FALSE;
					m_nTime[0] = m_nTime[1];
				}
			}
		}
		if( m_bShowLine[1])
		{
			DWORD dwTick = GetTickCount();
			if( dwTick - m_nTime[1] > m_nCompareTime) 
			{
				SetText( "title2", "");
				m_bShowLine[1] = FALSE;
				bFlag=TRUE;			
			}
		}
	}
	if( bFlag)
		InvalidateRect();

	PaintWithDC();
}


//--------------------------------------------------------------------------------------------------------------//
// View_Blessing
//--------------------------------------------------------------------------------------------------------------//
void View_Blessing::OnInit() {
	KGameSys::MoveLock();

	HyperElement::CList* pList = (HyperElement::CList*) FindElement( "blesslist");
	pList->SetCurSel( 0);	
	m_nTime = 1;		
}

void View_Blessing::OnDelete()
{
	KGameSys::ReleaseMoveLock();
}

void View_Blessing::OnSetType( BYTE byType)
{
	//레벨 제한
	if( KMainCharInfo::m_byLevel < 6)
	{
		KWindowCollector::MBox( KMsg::Make( 630, 6).c_str(), MB_OK);
		OnCancel();
		return;
	}

	// 0=축복, 1=가호
	m_byType = byType;		
	if( byType == 0 && KBStateSystem::Chk_BState( CBS_CUTEXPHALF))
	{
		KGameSys::AddInfoMessage( KMsg::Get(647), TEXTCOLOR_INFOMSG);
		OnCancel();
		return;
	}
	if( byType == 1 && KBStateSystem::Chk_BState( CBS_KILLEDNOCOUNT))
	{
		KGameSys::AddInfoMessage( KMsg::Get(647), TEXTCOLOR_INFOMSG);
		OnCancel();
		return;
	}

	HyperElement::CList* pList = (HyperElement::CList*) FindElement( "blesslist");		
	int nMsg = 628;
	if( m_byType == 1)
		nMsg = 629;
	
	pList->AddString( KMsg::Make( 627, 1, KMsg::Get(nMsg)).c_str(), TEXTCOLOR_GENERAL );
	pList->AddString( KMsg::Make( 627, 3, KMsg::Get(nMsg)).c_str(), TEXTCOLOR_GENERAL );
	pList->AddString( KMsg::Make( 627, 5, KMsg::Get(nMsg)).c_str(), TEXTCOLOR_GENERAL );

	UpdateData();
}

void View_Blessing::UpdateData()
{
	if( m_byType == 0)	
	{
		// 축복
		int nMoney = KMainCharInfo::m_byLevel * KMainCharInfo::m_byLevel * 11;
		if( m_nTime == 1)			nMoney = nMoney/2;
		else if( m_nTime == 3)		nMoney = (int)((nMoney*3)/2 * 0.9);
		else if( m_nTime == 5)		nMoney = (int)((nMoney*5)/2 * 0.8);
		
		SetText( "title", KMsg::Make( 624, KMainCharInfo::m_byLevel, m_nTime, KCommaSeting::Set( nMoney)).c_str());
	}
	else
	{
		// 가호
		int nMoney = KMainCharInfo::m_byLevel * KMainCharInfo::m_byLevel * 6;
		if( m_nTime == 1)			nMoney = nMoney/2;
		else if( m_nTime == 3)		nMoney = (int)((nMoney*3)/2 * 0.9);
		else if( m_nTime == 5)		nMoney = (int)((nMoney*5)/2 * 0.8);

		SetText( "title", KMsg::Make( 626, KMainCharInfo::m_byLevel, m_nTime, KCommaSeting::Set( nMoney)).c_str());
	}

	InvalidateRect();
}

void View_Blessing::OnMessage( int nType, CControl* pFrom)
{	
	switch( nType)
	{
		case CM_LIST_SELCHANGE:
			{				
				HyperElement::CList* pList = (HyperElement::CList*) FindElement( "blesslist");
				int nCurSel = pList->GetCurSel();	
				if( nCurSel == 0)		m_nTime = 1;
				else if( nCurSel == 1)	m_nTime = 3;
				else if( nCurSel == 2)	m_nTime = 5;
				else					m_nTime = -1;

				UpdateData();
			} break;
	}
}

void View_Blessing::OnLink( LPCSTR szName, lisp::var varParameter) {
	if( stricmp( szName, "ok") == 0) {
		if( m_nTime != -1)
		{
			int nMoney;
			if( m_byType == 0)
			{
				nMoney = KMainCharInfo::m_byLevel * KMainCharInfo::m_byLevel * 11;
				if( m_nTime == 1)			nMoney = nMoney/2;
				else if( m_nTime == 3)		nMoney = (int)((nMoney*3)/2 * 0.9);
				else if( m_nTime == 5)		nMoney = (int)((nMoney*5)/2 * 0.8);
			}
			else 
			{
				nMoney = KMainCharInfo::m_byLevel * KMainCharInfo::m_byLevel * 6;
				if( m_nTime == 1)			nMoney = nMoney/2;
				else if( m_nTime == 3)		nMoney = (int)((nMoney*3)/2 * 0.9);
				else if( m_nTime == 5)		nMoney = (int)((nMoney*5)/2 * 0.8);
			}

			if( KMainCharInfo::m_nMoney < nMoney)
				KWindowCollector::MBox( KMsg::Get( 157), MB_OK);
			else
			{
                KSocket::WritePacketAutoCrc(C2S_BLESS, "bb", m_byType, m_nTime);
				OnCancel();
			}
		}
		else
			KWindowCollector::MBox( KMsg::Get( 625), MB_OK);
			
	} else if( stricmp( szName, "cencal") == 0) {			
		OnCancel();
	} else KHyperView::OnLink( szName, varParameter);
}


void View_Event_FallSnow::OnInit()
{
	m_nMore = m_nNow = 0; // 초기화 

	KGameSys::MoveLock();		// 움직이지 못하게 

	InvalidateRect();
}

char* View_Event_FallSnow::ProcessPacket( char* p)
{
	ReadPacket(p, "dd", &m_nNow, &m_nMore);
	UpdateData();

	return p;

}

void View_Event_FallSnow::UpdateData()
{
	SetText( "now_value", KMsg::Make(1380, m_nNow).c_str());
	SetText( "more_value", KMsg::Make(1381, m_nMore).c_str());
}

void View_Event_FallSnow::OnDelete()
{
	KGameSys::ReleaseMoveLock();		
}
