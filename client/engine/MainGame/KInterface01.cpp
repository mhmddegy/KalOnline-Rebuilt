#include "StdAfx.h"
#include "kInterface01.h"
#include "kgamesysex.h"
#include "Ksocket.h"

#include "GameData/GameUser.h"
#include "GameData/GameMonster.h"
#include "GameData/GameItem.h"
#include "GameData/GameNPC.h"
#include "GameData/GameEffect.h"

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
// View_Event_MasterName
//--------------------------------------------------------------------------------------------------------------//
void View_Event_MasterName::OnInit()
{
	KGameSys::MoveLock();

	SetText( "count", "");
	UpdateData();		
}

void View_Event_MasterName::OnDelete()
{
	KGameSys::ReleaseMoveLock();	
}

void View_Event_MasterName::OnOK()
{
	char buf[ MAX_PATH ] = { 0, };
	GetText( "count", buf, MAX_PATH );

	if ( strlen( buf ) <= LEN_PLAYERNAME && strlen( buf ) > 0 )
	{
		if ( KMainCharInfo::m_byLevel > 15 )
			KGameSys::AddInfoMessage( KMsg::Make( 673, 15 ).c_str(), TEXTCOLOR_FAILED );
		else
		{
			if ( strlen( buf ) > 0 )
			{
                KSocket::WritePacketAutoCrc(C2S_MLM , "bs", MLM_M_ASKRELATION, buf);
			}
		}

		Close();
	}
}

void View_Event_MasterName::UpdateData()
{
	InvalidateRect();
}

//--------------------------------------------------------------------------------------------------------------//
// View_MasterInfo
//--------------------------------------------------------------------------------------------------------------//

//--------------------------------------------------------------------------------------------------------------//
// View_FollowerInfo
//--------------------------------------------------------------------------------------------------------------//

//--------------------------------------------------------------------------------------------------------------//
// View_MasterPeople
//--------------------------------------------------------------------------------------------------------------//

void View_MasterPeople::OnInit()
{
	HyperElement::CList* pkList00 = (HyperElement::CList*) FindElement( "list00");
	HyperElement::CList* pkList01 = (HyperElement::CList*) FindElement( "list01");
	HyperElement::CList* pkList02 = (HyperElement::CList*) FindElement( "list02");
	if( pkList00 && pkList01 && pkList02)
	{
		pkList00->m_listbox.m_nMaxElement = 100;
		pkList01->m_listbox.m_nMaxElement = 100;
		pkList02->m_listbox.m_nMaxElement = 100;

		pkList00->AllClear();
		pkList01->AllClear();
		pkList02->AllClear();
	}

	SetText( "money", "");					
	SetText( "1", "");
	SetText( "0", "");

	HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement( "master5");
	if( pButton)
		pButton->m_bShow = FALSE;

	m_byType = 3;

	InvalidateRect();		
}

void View_MasterPeople::UpdateData()
{
	if( KMasterSystem::Get_MasterMemberCount() > 0)
	{
		HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement( "master5");
		if( pButton)
			pButton->m_bShow = TRUE;
	}

	SetList();
	InvalidateRect();
}

void View_MasterPeople::OnMessage( int nType, CControl* pFrom)
{	
	switch( nType)
	{
	case CM_LIST_CLICK:
	case CM_LIST_SELCHANGE:
		{				
			CListBox* pListBox = ( CListBox*) pFrom;
			HyperElement::CList* pkList00 = (HyperElement::CList*) FindElement( "list00");
			HyperElement::CList* pkList01 = (HyperElement::CList*) FindElement( "list01");
			HyperElement::CList* pkList02 = (HyperElement::CList*) FindElement( "list02");
			if( pListBox && pkList00 && pkList01 && pkList02)
			{		
				int nCur = pListBox->GetCurSel();
				pkList00->SetCurSel( nCur);
				pkList01->SetCurSel( nCur);
				pkList02->SetCurSel( nCur);				
			}
		} break;
	case CM_SCROLL_MOVE:
		{
			HyperElement::CList* pList = (HyperElement::CList*) FindElement( "list02");
			if( pList)
			{
				int nScrollPos = pList->m_listbox.GetScrollPos();

				pList = (HyperElement::CList*) FindElement( "list00");
				pList->m_listbox.SetScrollPos( nScrollPos);

				pList = (HyperElement::CList*) FindElement( "list01");
				pList->m_listbox.SetScrollPos( nScrollPos);
			}
		}
	}

	InvalidateRect();
}

void View_MasterPeople::OnLink( LPCSTR szName, lisp::var varParameter)
{
	POINT pt = { m_ptWindow.x, m_ptWindow.y};
	if( stricmp( szName, "master1") == 0)
	{
		KMasterSystem::LinkPage( pt, 1);			
	}
	else if( stricmp( szName, "master2") == 0)
	{
		KMasterSystem::LinkPage( pt, 2);			
	}
	else if( stricmp( szName, "master3") == 0)
	{
		KMasterSystem::LinkPage( pt, 3);
		OnCancel();
	}
	else if( stricmp( szName, "master4") == 0)
	{
		KMasterSystem::LinkPage( pt, 4);
		OnCancel();
	}
	else if( stricmp( szName, "master5") == 0)
	{
		KMasterSystem::LinkPage( pt, 5);
		OnCancel();
	}
	else if( stricmp( szName, "close") == 0)
	{
		OnCancel();		
	}
	else if( stricmp( szName, "a") == 0)
	{
		KMasterSystem::Sort_InMasterMember( 0);
		UpdateData();
	}
	else if( stricmp( szName, "b") == 0)
	{
		KMasterSystem::Sort_InMasterMember( 1);
		UpdateData();
	}
	else if( stricmp( szName, "c") == 0)
	{
		KMasterSystem::Sort_InMasterMember( 2);
		UpdateData();
	}
	else KHyperView::OnLink( szName, varParameter);
}

char* View_MasterPeople::ProcessPacket( char* p)
{
	p = KMasterSystem::Insert_MasterList( p);
	UpdateData();

	return p;
}

void View_MasterPeople::SetList()
{
	KMasterSystem::v_MasterList::iterator it;
	for( it = KMasterSystem::m_MasterList.begin(); it != KMasterSystem::m_MasterList.end(); ++it)
	{	
		if( (*it).m_byType == 0)										// 돈
			SetText( "money", KCommaSeting::Set( (*it).m_nPID));					
		else if( (*it).m_byType == 1)									// 대스승
			SetText( "1", (*it).m_strName.c_str());
		else if( (*it).m_byType == 2)									// 스승
			SetText( "0", (*it).m_strName.c_str());		
	}			

	HyperElement::CList* pCookList00 = (HyperElement::CList*) FindElement( "list00");
	HyperElement::CList* pCookList01 = (HyperElement::CList*) FindElement( "list01");
	HyperElement::CList* pCookList02 = (HyperElement::CList*) FindElement( "list02");
	if( pCookList00 && pCookList01 && pCookList02) 
	{
		pCookList00->AllClear();
		pCookList01->AllClear();
		pCookList02->AllClear();
		pCookList00->SetCurSel(0);
		pCookList01->SetCurSel(0);
		pCookList02->SetCurSel(0);

		for( it = KMasterSystem::m_MasterList.begin(); it != KMasterSystem::m_MasterList.end(); ++it)
		{				
			BYTE byType = m_byType;
			// type 0: 자모전 1: 대스승이다, 다음 Type... 동문은 3, 제자는 4
			if( (*it).m_byType != 0 && (*it).m_byType != 1 && (*it).m_byType == byType)
			{
				if( (*it).m_byConnect != 0)
				{
					if( (*it).m_byJob == PC_KNIGHT)
						pCookList00->AddString( KMsg::Get(23), TEXTCOLOR_GENERAL);
					else if( (*it).m_byJob == PC_MAGE)
						pCookList00->AddString( KMsg::Get(24), TEXTCOLOR_GENERAL);
					else if( (*it).m_byJob == PC_ARCHER)
						pCookList00->AddString( KMsg::Get(25), TEXTCOLOR_GENERAL);

					pCookList01->AddString( (*it).m_strName.c_str(), TEXTCOLOR_GENERAL);
					char chTemp[10];
					sprintf( chTemp, "%d", (*it).m_byLevel);
					pCookList02->AddString( chTemp, TEXTCOLOR_GENERAL);
				}
				else
				{
					if( (*it).m_byJob == PC_KNIGHT)
						pCookList00->AddString( KMsg::Get(23), RGB( 150,150,150));
					else if( (*it).m_byJob == PC_MAGE)
						pCookList00->AddString( KMsg::Get(24), RGB( 150,150,150));
					else if( (*it).m_byJob == PC_ARCHER)
						pCookList00->AddString( KMsg::Get(25), RGB( 150,150,150));

					pCookList01->AddString( (*it).m_strName.c_str(), RGB( 150,150,150));
					char chTemp[10];
					sprintf( chTemp, "%d", (*it).m_byLevel);
					pCookList02->AddString( chTemp, RGB( 150,150,150));
				}
			}				
		}				
	}
}

void View_MasterPeople::OnSetType( BYTE byType)
{
	m_byType = byType;

	if( m_byType == 3)
		SetText( "title", KMsg::Get( 719));
	else		
		SetText( "title", KMsg::Get( 718));

	UpdateData();
}

//--------------------------------------------------------------------------------------------------------------//
// View_MasterNotice
//--------------------------------------------------------------------------------------------------------------//

void View_MasterNotice::OnInit()
{
	HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement( "master5");
	if( pButton)
		pButton->m_bShow = FALSE;

	m_bChangeNotice = FALSE;

	InvalidateRect();		
}

void View_MasterNotice::UpdateData()
{
	if( KMasterSystem::Get_MasterMemberCount() > 0)
	{
		HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement( "master5");
		if( pButton)
			pButton->m_bShow = TRUE;
	}

	if( m_byType == 0)
	{
		SetText( "notice", KMasterSystem::m_strMaterNoticeA.c_str());

		// 스승 공지는 읽기만 가능하게 Style을 읽기 모드로.
		HyperElement::CEdit* pEdit = (HyperElement::CEdit*)FindElement( "notice");	
		if( pEdit)
			pEdit->m_editor.SetStyle( CEditor::READONLY | CEditor::MULTILINE | CEditor::WRAP);			

		// 공지 설정 버튼도 숨김
		HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement( "ok");
		if( pButton)
			pButton->m_bShow = FALSE;
	}
	else
	{
		SetText( "notice", KMasterSystem::m_strMaterNoticeB.c_str());

		// 제자 공지는 읽고 쓰기가 가능하게
		HyperElement::CEdit* pEdit = (HyperElement::CEdit*)FindElement( "notice");	
		if( pEdit)
			pEdit->m_editor.SetStyle( CEditor::MULTILINE | CEditor::WRAP);			

		// 공지 설정 버튼은 내 제자가 있을 경우에만...
		HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement( "ok");
		if( pButton && !KMasterSystem::Chk_MasterList_Type( 4))
			pButton->m_bShow = FALSE;
		else if( pButton)
			pButton->m_bShow = TRUE;
	}

	InvalidateRect();
}

void View_MasterNotice::OnLink( LPCSTR szName, lisp::var varParameter) 
{
	POINT pt = { m_ptWindow.x, m_ptWindow.y};
	if( stricmp( szName, "master1") == 0) {
		KMasterSystem::LinkPage( pt, 1);
		OnCancel();
	} else if( stricmp( szName, "master2") == 0) {
		KMasterSystem::LinkPage( pt, 2);
		OnCancel();
	} else if( stricmp( szName, "master3") == 0) {
		KMasterSystem::LinkPage( pt, 3);			
	} else if( stricmp( szName, "master4") == 0) {
		KMasterSystem::LinkPage( pt, 4);			
	} else if( stricmp( szName, "master5") == 0) {
		KMasterSystem::LinkPage( pt, 5);
		OnCancel();
	} else if( stricmp( szName, "close") == 0) {
		OnCancel();
	} else if( stricmp( szName, "ok") == 0) {		
		char buf[MAX_PATH]={0,};
		GetText( "notice", buf, MAX_PATH);
        KSocket::WritePacketAutoCrc(C2S_MLM, "bs", MLM_M_SETMSG, buf);
	} else KHyperView::OnLink( szName, varParameter);
}

void View_MasterNotice::OnSetType( BYTE byType)
{
	m_byType = byType;
	if( m_byType == 0)
		SetText( "title", KMsg::Get( 712));
	else		
		SetText( "title", KMsg::Get( 713));		
}

char* View_MasterNotice::ProcessPacket( char* p)
{
	ChangeNotice();
	UpdateData();

	return p;
}

void View_MasterNotice::ChangeNotice()
{
	char buf[256]={NULL,};
	GetText( "notice", buf, MAX_PATH);
	KMasterSystem::m_strMaterNoticeB = buf;
}

//--------------------------------------------------------------------------------------------------------------//
// View_MasterKick
//--------------------------------------------------------------------------------------------------------------//
void View_MasterKick::OnInit()
{
	InvalidateRect();		
}

void View_MasterKick::UpdateData()
{
	InvalidateRect();
}

void View_MasterKick::OnLink( LPCSTR szName, lisp::var varParameter)
{
	POINT pt = { m_ptWindow.x, m_ptWindow.y};
	if( stricmp( szName, "master1") == 0) {
		KMasterSystem::LinkPage( pt, 1);
		OnCancel();
	} else if( stricmp( szName, "master2") == 0) {
		KMasterSystem::LinkPage( pt, 2);
		OnCancel();
	} else if( stricmp( szName, "master3") == 0) {
		KMasterSystem::LinkPage( pt, 3);
		OnCancel();
	} else if( stricmp( szName, "master4") == 0) {
		KMasterSystem::LinkPage( pt, 4);
		OnCancel();
	} else if( stricmp( szName, "close") == 0) {
		OnCancel();
	} else if( stricmp( szName, "ok") == 0) {		
		char buf[ MAX_PATH];
		GetText( "name", buf, MAX_PATH);
		if( strlen( buf) > 0)
		{
			if( KMainCharInfo::m_byLevel >= 16)
			{
				KMasterSystem::CMasterList* pMember = KMasterSystem::Find_MasterMember( buf);
				if( pMember && pMember->m_byType != 0)
				{
					std::string msg = KMsg::Make( 692, pMember->m_strName.c_str());
					KWindowCollector::MBox( msg.c_str(), MB_YESNO, KWindowCollector::ACTION_MLMOUT, pMember->m_nPID);
					OnCancel();
				}
				else if( pMember && pMember->m_byType == 0) 
					KGameSys::AddInfoMessage( KMsg::Make( 687, buf).c_str(), TEXTCOLOR_FAILED);
				else
					KGameSys::AddInfoMessage( KMsg::Make( 685, buf).c_str(), TEXTCOLOR_FAILED);
			}
			else
				KGameSys::AddInfoMessage( KMsg::Make( 686, buf).c_str(), TEXTCOLOR_FAILED);
		}
		else
			KGameSys::AddInfoMessage( KMsg::Get( 694), TEXTCOLOR_FAILED);
	} else KHyperView::OnLink( szName, varParameter);
}

//--------------------------------------------------------------------------------------------------------------//
// View_CreateFlag
//--------------------------------------------------------------------------------------------------------------//
void View_CreateFlag::OnInit() 
{
	// 깃발 조합에 필요한 그림 
	XSystem::SetPath( 0, "");
	char szFileName[MAX_PATH];
	sprintf( szFileName, "Data\\Item\\flag\\Clothes\\Tex\\$1.GTX");	
	m_pTexture_edge = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	sprintf( szFileName, "Data\\Item\\flag\\Clothes\\Tex\\$0.GTX");
	m_pTexture_ground = CTexture::Load( szFileName, CTexture::NO_MIPMAP);

	for(int i=0; i<CREST_NUM; i++)
	{
		sprintf( szFileName, "Data\\Item\\flag\\Clothes\\Tex\\flag_c_%02d.GTX", i+1);
		m_pTexture_crest[i] = CTexture::Load( szFileName, CTexture::NO_MIPMAP);	
	}

	m_nViewState = 0;
	m_nSelect_edge = 0;
	m_nSelect_ground = 0;
	m_nSelect_crest = 0;

	SelectState();

	UpdateData();
}

void View_CreateFlag::UpdateData()
{		
	InvalidateRect();
}

void View_CreateFlag::OnMessage( int nType, CControl* pFrom)
{	
	switch( nType)
	{
	case CM_LIST_SELCHANGE:
		{					
			CListBox* pList = ( CListBox*) pFrom;
			HyperElement::CList* pListFlag1 = (HyperElement::CList*) FindElement( "list");
			if( pList == &pListFlag1->m_listbox)
			{
				switch( m_nViewState)
				{
				case 0:
					m_nSelect_edge = pList->GetCurSel();
					break;
				case 1:
					m_nSelect_ground = pList->GetCurSel();
					break;
				case 2:
					m_nSelect_crest = pList->GetCurSel();
					break;
				}
			}

			UpdateData();
		} break;
	}
}

void View_CreateFlag::OnPaint()
{
	PaintWithDC();

	CTexture* pTexture=NULL;

	pTexture = m_pTexture_edge;
	float fX, fY;
	if( pTexture)
	{
		fX = m_ptWindow.x+140.0f;
		fY = m_ptWindow.y+20.0f;
		FillRectWithD3D( 
			fX, fY, fX + EDGE_SIZE_WIDTH, fY + EDGE_SIZE_HEIGHT,
			KGameSys::m_flagColorMap[m_nSelect_edge],				
			pTexture->m_pTexture);
	}
	pTexture = m_pTexture_ground;
	if( pTexture)
	{
		fX = m_ptWindow.x+140.0f +(EDGE_SIZE_WIDTH/2 - GROUND_SIZE_WIDTH/2);
		fY = m_ptWindow.y+20.0f +(EDGE_SIZE_HEIGHT/2 - GROUND_SIZE_HEIGHT/2);
		FillRectWithD3D( 
			fX,	fY,	fX + GROUND_SIZE_WIDTH, fY + GROUND_SIZE_HEIGHT,
			KGameSys::m_flagColorMap[m_nSelect_ground],				
			pTexture->m_pTexture);
	}
	pTexture = m_pTexture_crest[m_nSelect_crest];
	if( pTexture)
	{
		fX = m_ptWindow.x+140.0f +(EDGE_SIZE_WIDTH/2 - CREST_SIZE_WIDTH/2);
		fY = m_ptWindow.y+20.0f +(EDGE_SIZE_HEIGHT/2 - CREST_SIZE_HEIGHT/2);
		FillRectWithD3D( 
			fX, fY,	fX + CREST_SIZE_WIDTH, fY + CREST_SIZE_HEIGHT,				
			D3DCOLOR_ARGB( 255, 255, 255, 0),			
			pTexture->m_pTexture);
	}
}

void View_CreateFlag::OnLink( LPCSTR szName, lisp::var varParameter)
{
	if( stricmp( szName, "next") == 0) {
		switch( m_nViewState)
		{
		case 0:
			{
				m_nViewState++;
				SelectState();
			} break;
		case 1:
			{
				// 테두리와 바탕색을 설정한 다음 사용가능한 문장이 있는가 서버에 확인한다.
				DWORD dwGuildFlag=0;						
				dwGuildFlag = ((m_nSelect_ground+1) << 8) | dwGuildFlag;
				dwGuildFlag = ((m_nSelect_edge+1) << 12) | dwGuildFlag;

				// 깃발이 없는 길드의 군주이면 서버에 사용할 수 있는 문장 리스트를 요청한다.
				if( KMainCharInfo::GetGuildID() && KMainCharInfo::m_bGuildMaster &&
					KGuildSystem::m_GuildInfo.m_byPenaltyLevel >= 3 && CGame_Character::m_Master->m_flagMarkIndex == 0)
				{
                    KSocket::WritePacketAutoCrc(C2S_GUILD, "bd", G_CHECK_STANDARD, dwGuildFlag);
					HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "next");
					if( pButton)		pButton->m_bDisabled = TRUE;
				}
				else
				{
					// 문장선택 전부 활성화
					for( int i=0; i<CREST_NUM; i++)		
						m_byCheck_crest[ i]=1;

					m_nViewState++;
					SelectState();
				}
			} break;
		case 2:
			{
				// 선택한 문장이 사용가능한 문장인지 보자.
				if( m_byCheck_crest[ m_nSelect_crest])
				{
					DWORD dwGuildFlag;
					dwGuildFlag = (m_nSelect_crest+1);
					dwGuildFlag = ((m_nSelect_ground+1) << 8) | dwGuildFlag;
					dwGuildFlag = ((m_nSelect_edge+1) << 12) | dwGuildFlag;

					// 깃발이 없는 길드의 군주이면 깃발 생성 완료를 서버에 보내준다.
					if( KMainCharInfo::GetGuildID() && KMainCharInfo::m_bGuildMaster &&
						KGuildSystem::m_GuildInfo.m_byPenaltyLevel >= 3 && CGame_Character::m_Master->m_flagMarkIndex == 0)
					{
						if( KMainCharInfo::m_nMoney >= 500000)
						{
                            KSocket::WritePacketAutoCrc(C2S_GUILD, "bd", G_SET_STANDARD, dwGuildFlag);
						}
						else
							KWindowCollector::MBox( 832, MB_OK);
					}
					m_nViewState++;
					SelectState();
				}
				else
				{
					KWindowCollector::MBox( 797, MB_OK);
				}
			} break;
		case 3:
			Close();
		}
	} else if( stricmp( szName, "back") == 0) {
		if( m_nViewState > 0)
		{
			m_nViewState--;
			SelectState();
		}
		else if( m_nViewState == 0)
			Close();
	} else KHyperView::OnLink( szName, varParameter);

	UpdateData();
}

void View_CreateFlag::OnDelete()
{
	SAFE_RELEASE( m_pTexture_edge);
	SAFE_RELEASE( m_pTexture_ground);
	for( int i=0; i<CREST_NUM; i++)
		SAFE_RELEASE( m_pTexture_crest[i]);
}

void View_CreateFlag::SelectState()
{
	HyperElement::CButton* pButton = NULL;
	int nMsg = 771;
	int nSelectCur = 0;
	switch( m_nViewState)
	{
	case 0:
		{
			nMsg = 771;
			nSelectCur = m_nSelect_edge;
			SetText( "title", KMsg::Get(771));
			SetText( "tip", KMsg::Get(778));

			pButton = ( HyperElement::CButton*) FindElement( "next");
			if( pButton)		pButton->SetText( KMsg::Get( 781));
			pButton = ( HyperElement::CButton*) FindElement( "back");
			if( pButton)		pButton->SetText( KMsg::Get( 101));
		} break;
	case 1:
		{
			nMsg = 772;
			nSelectCur = m_nSelect_ground;
			SetText( "title", KMsg::Get(772));
			SetText( "tip", KMsg::Get(779));

			pButton = ( HyperElement::CButton*) FindElement( "next");
			if( pButton)		pButton->SetText( KMsg::Get( 781));
			pButton = ( HyperElement::CButton*) FindElement( "back");
			if( pButton)		pButton->SetText( KMsg::Get( 782));
		} break;
	case 2:
		{
			nMsg = 773;
			nSelectCur = m_nSelect_crest;
			SetText( "title", KMsg::Get(773));
			SetText( "tip", KMsg::Get(780));

			pButton = ( HyperElement::CButton*) FindElement( "next");
			if( pButton)
			{
				pButton->SetText( KMsg::Get( 99));
				pButton->m_bDisabled = FALSE;
			}
			pButton = ( HyperElement::CButton*) FindElement( "back");
			if( pButton)		pButton->SetText( KMsg::Get( 782));
		} break;
	case 3:
		{
			nSelectCur = m_nSelect_crest;
			SetText( "title", " ");
			// 깃발이 없는 길드의 군주이면 깃발 생성 완료를 서버에 보내준다.
			if( KMainCharInfo::GetGuildID() && KMainCharInfo::m_bGuildMaster &&
				KGuildSystem::m_GuildInfo.m_byPenaltyLevel >= 3 && CGame_Character::m_Master->m_flagMarkIndex == 0)
			{
				if( KMainCharInfo::m_nMoney >= 500000)
					SetText( "tip", KMsg::Get(795));
				else
				{
					KGameSys::AddInfoMessage( KMsg::Get(805), TEXTCOLOR_FAILED);
					KGameSys::AddInfoMessage( KMsg::Get(806), TEXTCOLOR_INFOMSG);
					Close();
				}
			}
			else
			{
				KGameSys::AddInfoMessage( KMsg::Get(805), TEXTCOLOR_FAILED);
				KGameSys::AddInfoMessage( KMsg::Get(806), TEXTCOLOR_INFOMSG);
				Close();
			}

			pButton = ( HyperElement::CButton*) FindElement( "next");
			if( pButton)
			{
				pButton->SetText( KMsg::Get( 796));
				pButton->m_bDisabled = TRUE;
			}
			pButton = ( HyperElement::CButton*) FindElement( "back");
			if( pButton)		pButton->m_bShow = FALSE;
		} break;
	}

	HyperElement::CList* pList = (HyperElement::CList*) FindElement( "list");
	if( pList) {
		pList->AllClear();
		if( m_nViewState == 3)
			return;

		pList->SetCurSel( nSelectCur);
		for(int i=0; i<( m_nViewState==2 ? CREST_NUM : 10) ; i++)
		{
			char szTemp[MAX_PATH]={0,};
			sprintf( szTemp, "%s %d", KMsg::Get(nMsg), i+1);

			// 깃발 문장 선택시...
			if( m_nViewState == 2)
			{
				// 사용할 수 있는 깃발 문장은 흰색 그외는 회색
				if( m_byCheck_crest[ i])
					pList->AddString( szTemp, TEXTCOLOR_GENERAL);
				else
					pList->AddString( szTemp, RGB(100, 100, 100));
			}
			else
				pList->AddString( szTemp, TEXTCOLOR_GENERAL);
		}		
	}
}

char* View_CreateFlag::ProcessPacket( char* p)
{
	int  nCount;
	BYTE byUse;
	int  i;

	for( i=0; i<CREST_NUM; i++)		
		m_byCheck_crest[ i]=1;

	p=ReadPacket( p, "d", &nCount);
	for( i=0; i<nCount; i++)
	{
		p=ReadPacket( p, "b", &byUse);
		m_byCheck_crest[ byUse-1] = 0;
	}

	m_nViewState++;
	SelectState();

	return p;
}

void View_CreateFlag::OnSetType( BYTE byType)
{
	HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "next");
	if( pButton)		pButton->m_bDisabled = FALSE;

	UpdateData();
}

//--------------------------------------------------------------------------------------------------------------//
// View_WeaponDestroy - 도구 파괴 ( 신UI )
//--------------------------------------------------------------------------------------------------------------//
//--------------------------------------------------------------------------------------------------------------//
// View_WeaponUpGrade - 참격부여 ( 구UI )
//--------------------------------------------------------------------------------------------------------------//
void View_WeaponUpGrade::OnInit()
{
	KGameSys::MoveLock();

	CPosition* pctrlMySlot = (CPosition*) FindElement( "posMySlot");
	CPosition* pctrlposUpGrageSlot = (CPosition*) FindElement( "posUpGrageSlot");

	ASSERT( pctrlMySlot && pctrlposUpGrageSlot);
	if( !pctrlMySlot || !pctrlposUpGrageSlot)
		return;

	const int interval = LAYOUT_ICON_SIZE + BORDER;

	RECT rcFrame = { 0, 0, 0, 0};

	rcFrame.left	= m_ptWindow.x + pctrlMySlot->m_ptPosition.x;
	rcFrame.top		= m_ptWindow.y + pctrlMySlot->m_ptPosition.y;
	rcFrame.right	= rcFrame.left + interval * SLOTX + KControlDecorator::GetScrollWidth() + BORDER + 2,
		rcFrame.bottom	= rcFrame.top  + interval * PAGE  + BORDER;

	m_ctrlMySlotFrame.m_nCellHeight		= interval;
	m_ctrlMySlotFrame.m_nPage			= interval * PAGE;
	m_ctrlMySlotFrame.m_nFull			= interval * SLOTY;

	m_ctrlMySlotFrame.Create( this, &rcFrame);

	int i;
	for( i=0; i<SIZE; ++i)
	{
		// 내 인벤토리 슬롯 생성
		m_vMySlot[ i].Create( &m_ctrlMySlotFrame, 
			m_ptWindow.x + pctrlMySlot->m_ptPosition.x + interval * ( i % SLOTX) + BORDER,
			m_ptWindow.y + pctrlMySlot->m_ptPosition.y + interval * ( i / SLOTX) + BORDER,
			CSlot::TRADE_MYSLOT, i);
	}

	// 아이템을 등록할 슬롯 생성
	m_vUPGradeSlot.Create( this,
		m_ptWindow.x + pctrlposUpGrageSlot->m_ptPosition.x,
		m_ptWindow.y + pctrlposUpGrageSlot->m_ptPosition.y,
		CSlot::TRADE_MYSLOT, 0);

	m_byWindowType = 0;

	OnItemMoveCancel();
	UpdateData();
}

void View_WeaponUpGrade::OnDelete()
{
	KGameSys::ReleaseMoveLock();
}

void View_WeaponUpGrade::UpdateData()
{
	unsigned int i;
	for( i=0; i<SLOTX * SLOTY; i++)
	{
		CSlot* pSlot = &m_vMySlot[ i];
		pSlot->ClearMacro();
	}

	// 내 인벤에 있는 아이템 설정
	int nDest = 0;
	for( i=0; i < KMainCharInfo::m_vItemInfo.size() && nDest < SIZE; ++i)
	{
		CSlot& r = m_vMySlot[ nDest];
		CItemInfo& info = KMainCharInfo::m_vItemInfo[ i];
		KMacro::CItem* pItem = KMacro::FindItem( info.wIndex);

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
		// 아이템이 존재하고
		// 아이템이 잠금 상태가 아니며
		// 아이템이 돈이 아니며
		// 아이템이 퀘스트 템이 아니며
		// 아이템이 무기 방어구 장신구 중 하나이며
		// 아이템이 장착 되어 있는 아이템이 아니며(wear 이라고 장착할수있는 템이 아니다. 장착되어 있는 템 유무 이다. 주의)
		// 아이템이 596번(행운의 목걸이) 이 아니며 (아마도 장신구중 특수 장신구 인듯)
		// 아이템이 소유템(귀속)이 아니며
		if( pItem &&
			pItem->m_nBigClass != IC_MONEY &&
			pItem->m_nBigClass != IC_QUEST &&
			(pItem->m_nBigClass == IC_WEAPON ||
			pItem->m_nBigClass == IC_DEFENSE ||
			pItem->m_nBigClass == IC_ORNAMENT) &&
			!info.IsWearItem() &&
			info.wIndex != 596
			// 귀속을 참격이 안되던것을 가능하도록 수정
			&& !(info.wInfo & ITEM_OWN))

#else
		if( pItem &&
			pItem->m_nBigClass != IC_MONEY &&
			pItem->m_nBigClass != IC_QUEST &&
			(pItem->m_nBigClass == IC_WEAPON ||
			pItem->m_nBigClass == IC_DEFENSE ||
			pItem->m_nBigClass == IC_ORNAMENT) &&
			!info.IsWearItem() &&
			info.wIndex != 596 &&
			!(info.byInfo & ITEM_OWN))

#endif 
		{
			if( pItem->m_nLevel >= 40 || pItem->m_nBigClass == IC_ORNAMENT)
			{
				// 아이템 파괴는 40등급짜리 무기 및 방어구 장신구만 가능함
				if( m_byWindowType == 0)
				{
					// 단! 방패는 44등급이상만 가능함
					if( pItem->m_nSmallClass != ISC_SHIELD || (pItem->m_nSmallClass == ISC_SHIELD && pItem->m_nLevel >= 44))
					{
						r.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
						r.SetInfo( info);
						r.m_nSelMax = info.nNum;
						nDest++;
					}
				}
				else
				{
					// 보정은 무기만 가능함
					if( pItem->m_nBigClass == IC_WEAPON)
					{
						r.SetMacro( KMacro::CMacroBase::MT_ITEM, info.wIndex);
						r.SetInfo( info);
						r.m_nSelMax = info.nNum;
						nDest++;	
					}
				}
			}
		}
	}

	HyperElement::CList* pList = (HyperElement::CList*) FindElement( "msg");
	if( pList)
		pList->AllClear();

	// 창 Type에 맞게 버튼 Text변경
	HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "onStart");
	if( pButton)
	{
		switch( m_byWindowType)
		{
		case 0:
			SetText( "title", KMsg::Get( 822));
			pButton->SetText(KMsg::Get( 819));
			break;
		case 1:
			SetText( "title", KMsg::Get( 823));
			pButton->SetText(KMsg::Get( 820));
			break;
		case 2:
			SetText( "title", KMsg::Get( 824));
			pButton->SetText(KMsg::Get( 821));
			break;
		}
	}

	InvalidateRect();
}

void View_WeaponUpGrade::OnMessage( int nMessageID, CControl* pCtrl)
{
	if( CM_SLOT_CLICK == nMessageID && pCtrl)
	{
		CSlot* pSlot = ( CSlot*) pCtrl;
		KMacro::CItem* pItem = ( KMacro::CItem*) pSlot->m_pMacro;

		if( NULL == pItem)
			return;

		// 올려놓은 슬롯은 선택할 수 없음
		if( &m_vUPGradeSlot == pSlot)
			return;

		for( int i=0; i<SLOTX * SLOTY; i++)
		{
			CSlot* pSlotTemp = &m_vMySlot[i];
			pSlotTemp->SetSelectCount( 0);
		}

		if( pSlot->GetSelectCount() == 0)
			pSlot->SetSelectCount( 1);
		else
			pSlot->SetSelectCount( 0);
	}
}

void View_WeaponUpGrade::OnLink( LPCSTR szName, lisp::var varParameter)
{
	if( stricmp( szName, "onItemMoveCancel") == 0)			
		OnItemMoveCancel();								// 취소
	else if( stricmp( szName, "onItemMoveToleft") == 0)			
		OnItemMove( FALSE);								// 아이템 이동
	else if( stricmp( szName, "onStart") == 0)
	{
		// 등록된 아이템이 없으면...
		if( m_vUPGradeSlot.m_pMacro == NULL)
		{
			KWindowCollector::MBox( KMsg::Get( 170), MB_OK);
			return;				
		}

		switch( m_byWindowType)
		{
		case 0:
			{
				// 아이템 파괴(보정석 생성)
				KMacro::CItem* pItem = ( KMacro::CItem*) m_vUPGradeSlot.m_pMacro;
				if( pItem)
					KWindowCollector::MBox( KMsg::Make( 857, KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName)).c_str(),
					MB_YESNO,
					KWindowCollector::ACTION_WEAPONUPGRADE_DESTROY,
					m_vUPGradeSlot.m_nItemID);						
			} break;
		case 1:
			{
				// 아이템 보정(아이템에 보정석 인첸트)
				KMacro::CItem* pItem = ( KMacro::CItem*) m_vUPGradeSlot.m_pMacro;
				CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( m_vUPGradeSlot.m_nItemID);
				if( pItem && pItemInfo)
				{
					// 업그레이드 확률은 100을 초과할 수 없다.
					int nGrade = KWeaponUpgradeSystem::GetGradeAddPer( pItemInfo->byWeaponLevel);
					int n = KWeaponUpgradeSystem::GetSuccessPer( pItemInfo->byWeaponLevel);
					int nTemp = n + (pItemInfo->byCorrectionAddNum * nGrade);										
					if( nTemp >= 100)
					{
						KWindowCollector::MBox( KMsg::Make( 862, KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName)).c_str(), MB_OK);								
						return;
					}

					n = KWeaponUpgradeSystem::GetPerToCorrectionNum( pItemInfo->byWeaponLevel);							

					// 필요할 개수 만큼 보정석 아이템이 있는지 확인
					BOOL bItemFlag = FALSE;
					for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
					{						
						CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
						// 중형물약 == 517
						if( r.wIndex == 517 && r.nNum >= n) 
						{
							bItemFlag = TRUE;
							break;
						}
					}

					if( bItemFlag)
					{
						KWindowCollector::MBox( KMsg::Make( 860, KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName), n).c_str(),
							MB_YESNO,
							KWindowCollector::ACTION_WEAPONUPGRADE_RATEUP,
							m_vUPGradeSlot.m_nItemID);						
					}
					else
					{
						KWindowCollector::MBox( KMsg::Make( 858, KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName), n).c_str(), MB_OK);
					}
				}

			} break;
		case 2:
			{
				// 아이템 업그레이드
				KMacro::CItem* pItem = ( KMacro::CItem*) m_vUPGradeSlot.m_pMacro;
				CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( m_vUPGradeSlot.m_nItemID);
				if( pItem && pItemInfo)
				{
					// 아이템 업그레이드는 아이템에 인첸트된 강화부적을 수 만큼만 할 수 있다.
					if( pItemInfo->byXAttack == 0 && pItemInfo->byXMagic == 0)
					{
						KWindowCollector::MBox( 864, MB_OK);
						return;
					}

					int nVs=0;
					if( pItemInfo->byXAttack < pItemInfo->byXMagic)
						nVs = pItemInfo->byXMagic;
					else
						nVs = pItemInfo->byXAttack;

					if( nVs <= pItemInfo->byWeaponLevel)
					{
						KWindowCollector::MBox( 864, MB_OK);
						return;
					}

					// 무기 업그레이드에 필요한 자모전 확인
					int nMoney = (pItemInfo->byWeaponLevel +1) * 1500;
					if( KMainCharInfo::m_nMoney >= nMoney)
					{
						KWindowCollector::MBox( KMsg::Make( 861, KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName), nMoney).c_str(),
							MB_YESNO,
							KWindowCollector::ACTION_WEAPONUPGRADE_LEVEL,
							m_vUPGradeSlot.m_nItemID);	
					}
					else
					{
						KWindowCollector::MBox( KMsg::Make( 859, KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName), nMoney).c_str(), MB_OK);
					}
				}
			} break;
		}

		//	Close();
	}
	else if( stricmp( szName, "close") == 0)
		Close();
	else
		KHyperView::OnLink( szName, varParameter);		
}

void View_WeaponUpGrade::OnPaint()
{
	PaintWithDC();

	for( int i=0; i<SLOTX * SLOTY; i++)	
	{
		if( m_vMySlot[i].m_pMacro)
			m_vMySlot[i].OnPaint();
	}

	if( m_vUPGradeSlot.m_pMacro)
		m_vUPGradeSlot.OnPaint();	
}

void View_WeaponUpGrade::OnItemMove( BOOL bInfoUpdate)
{
	// 선택한 아이템이 있는지...
	BOOL bFlag = FALSE;
	int i;
	for( i=0; i<SIZE; ++i)
	{
		if( bInfoUpdate)
		{
			bFlag = TRUE;
			break;
		}

		CSlot& r = m_vMySlot[ i];
		if( r.GetSelectCount() > 0)
		{	
			m_vUPGradeSlot.ClearMacro();

			CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( m_vMySlot[ i].m_nItemID);
			if( pItemInfo)
			{
				m_vUPGradeSlot.SetMacro( KMacro::CMacroBase::MT_ITEM, pItemInfo->wIndex);
				m_vUPGradeSlot.SetInfo( *pItemInfo);
				m_vUPGradeSlot.m_nSelMax = pItemInfo->nNum;

				// 20등급 이상은 업그레이드 할 수 없음
				if( pItemInfo->byWeaponLevel >= 20)
				{
					KMacro::CItem* pItem = ( KMacro::CItem*) m_vUPGradeSlot.m_pMacro;
					if( pItem)
						KWindowCollector::MBox( KMsg::Make( 869, KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName)).c_str(), MB_OK);

					OnItemMoveCancel();
					return;
				}

				bFlag = TRUE;
				break;
			}
		}
	}

	if( !bFlag)
	{
		KWindowCollector::MBox( 170, MB_OK);
		return;
	}

	HyperElement::CList* pList = (HyperElement::CList*) FindElement( "msg");
	if( !pList)
		return;
	pList->AllClear();

	switch( m_byWindowType)
	{
	case 0:
		{					
			KMacro::CItem* pItem = ( KMacro::CItem*) m_vUPGradeSlot.m_pMacro;
			CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( m_vUPGradeSlot.m_nItemID);

			if( pItem && pItemInfo)
			{
				int n=KWeaponUpgradeSystem::GetCorrectionNum( pItem, pItemInfo);
				pList->AddString( KMsg::Make( 812, KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName), n).c_str(), TEXTCOLOR_ORANGE);										
			}
			else
				OnItemMoveCancel();
		} break;
	case 1:
		{
			// 무기 업그레이드 확률과 확률을 보정하는데 필요한 보정석 개수 확인
			KMacro::CItem* pItem = ( KMacro::CItem*) m_vUPGradeSlot.m_pMacro;
			CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( m_vUPGradeSlot.m_nItemID);
			if( pItem && pItemInfo)
			{
				int nGrade = KWeaponUpgradeSystem::GetGradeAddPer( pItemInfo->byWeaponLevel);
				int n = KWeaponUpgradeSystem::GetSuccessPer( pItemInfo->byWeaponLevel);
				int nTemp = n + (pItemInfo->byCorrectionAddNum * nGrade);
				if( nTemp > 100)
					nTemp = 100;

				pList->AddString( KMsg::Make( 813, nTemp).c_str(), TEXTCOLOR_ORANGE);	
				if( nTemp >= 100)
					pList->AddString( KMsg::Make( 814, 100).c_str(), TEXTCOLOR_ORANGE);
				else
				{
					nTemp += nGrade;
					if( nTemp > 100)
						nTemp = 100;
					pList->AddString( KMsg::Make( 814, nTemp).c_str(), TEXTCOLOR_ORANGE);
				}

				n = KWeaponUpgradeSystem::GetPerToCorrectionNum( pItemInfo->byWeaponLevel);
				pList->AddString( KMsg::Make( 815, n).c_str(), TEXTCOLOR_ORANGE);
			}
		} break;
	case 2:
		{	
			// 무기 업그레이드에 필요한 자모전과 업그레이드 성공, 실패 확률
			KMacro::CItem* pItem = ( KMacro::CItem*) m_vUPGradeSlot.m_pMacro;
			CItemInfo* pItemInfo = KMainCharInfo::FindItemFromIID( m_vUPGradeSlot.m_nItemID);
			if( pItem && pItemInfo)
			{
				char szTemp[MAX_PATH];
				int nGrade = KWeaponUpgradeSystem::GetGradeAddPer( pItemInfo->byWeaponLevel);
				int nPer = KWeaponUpgradeSystem::GetSuccessPer( pItemInfo->byWeaponLevel);
				nPer = nPer + (pItemInfo->byCorrectionAddNum * nGrade);
				if( nPer > 100)
					nPer = 100;

				pList->AddString( KMsg::Make( 813, nPer).c_str(), TEXTCOLOR_ORANGE);

				float f = (float)((100-nPer)*60)/100;
				sprintf( szTemp, "%0.1f", f);
				pList->AddString( KMsg::Make( 816, szTemp).c_str(), TEXTCOLOR_ORANGE);

				f = (float)((100-nPer)*30)/100;
				sprintf( szTemp, "%0.1f", f);
				pList->AddString( KMsg::Make( 817, szTemp).c_str(), TEXTCOLOR_ORANGE);

				f = (float)((100-nPer)*10)/100;
				sprintf( szTemp, "%0.1f", f);
				pList->AddString( KMsg::Make( 818, szTemp).c_str(), TEXTCOLOR_ORANGE);

				f = (float)( pItemInfo->byWeaponLevel +1) * 1500;
				pList->AddString( KMsg::Make( 863, (int)f).c_str(), TEXTCOLOR_ORANGE);

			}
			else					
				OnItemMoveCancel();					
		}
		break;
	}

	for( i=0; i<SIZE; ++i)
	{
		CSlot& r = m_vMySlot[ i];
		r.SetSelectCount( 0);
	}

	InvalidateRect();
}

void View_WeaponUpGrade::OnItemMoveCancel()
{
	for( int i=0; i<SIZE; ++i)
	{
		CSlot& r = m_vMySlot[ i];
		r.SetSelectCount( 0);
	}

	m_vUPGradeSlot.ClearMacro();

	HyperElement::CList* pList = (HyperElement::CList*) FindElement( "msg");
	if( pList)
		pList->AllClear();

	InvalidateRect();
}

void View_WeaponUpGrade::OnSetType( BYTE byType)
{
	m_byWindowType = byType;
	UpdateData();
}

void View_WeaponUpGrade::UpdateInfo()
{
	//	KGameSys::MoveLock();

	OnItemMove( TRUE);
}

//--------------------------------------------------------------------------------------------------------------//
// View_SavePosition
//--------------------------------------------------------------------------------------------------------------//
void View_SavePosition::OnInit()
{
	KSavePosSystem::m_strTempName ="";
	UpdateData();
}	

void View_SavePosition::UpdateData()
{
	m_strSelCur="";

	HyperElement::CList* pList = (HyperElement::CList*) FindElement( "placelist");
	if( pList)
	{
		pList->AllClear();
		pList->SetCurSel(-1);

		for( KSavePosSystem::t_SavePos::iterator it = KSavePosSystem::m_SavePos.begin(); it != KSavePosSystem::m_SavePos.end(); ++it)			
			pList->AddString( (*it).m_strName.c_str(), TEXTCOLOR_GENERAL);
	}
	InvalidateRect();
}

void View_SavePosition::OnMessage( int nType, CControl* pFrom)
{	
	switch( nType)
	{
	case CM_LIST_CLICK:
	case CM_LIST_SELCHANGE:
		{	
			CListBox* pListBox = ( CListBox*) pFrom;
			HyperElement::CList* pList = (HyperElement::CList*) FindElement( "placelist");
			if( pList && pListBox && (&pList->m_listbox == pListBox) && pList->GetCurSel() >= 0)
			{
				// 선택한 목록을 Text를 가지고 있고 위치저장 인덱스를 가지고 있자!
				m_strSelCur = pList->m_listbox.GetSelText();
				if( m_strSelCur.size() > 0)
					KSavePosSystem::m_strTempName = m_strSelCur.c_str();							
			}
		} break;
	}
}

void View_SavePosition::OnLink( LPCSTR szName, lisp::var varParameter)
{
	if( stricmp( szName, "move") == 0)
	{
		// 자객 상태에서는 이동 불가
		if( CGame_Character::m_Master &&
			(CGame_Character::m_Master->m_dwGState & CGS_ONPK ||
			CGame_Character::m_Master->m_dwGState & CGS_FISH))
		{
			KGameSys::AddInfoMessage( KMsg::Get( 870), KGameSys::TEXTCOLOR_FAILED);
			return;
		}	

		// 이동
		if( strlen( m_strSelCur.c_str()) > 0)
		{
			BOOL bFlag = FALSE;
			for( unsigned int i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
			{			
				CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
				KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
				// 유료아이템추가 
				if (pItemDB && 
					(pItemDB->GetIndex() == 511 ||  // 위치 이동 주문서
					pItemDB->GetIndex() == 512 ||  // 위치 이동 주문서
					//#ifdef DEF_2007_CRISMAS_OEN_071112
					pItemDB->GetIndex() == 1291 || // 위치 이동 주문서(새로 로그를 남기기 위해 추가)
					//#endif
					pItemDB->GetIndex() == 1149))
				{
					KWindowCollector::MBox( KMsg::Make( 835, m_strSelCur.c_str()).c_str(), MB_YESNO, KWindowCollector::ACTION_SAVEPOSITION_MOVE);
					bFlag = TRUE;					
					break;
				}
			}
			if( !bFlag)
				KWindowCollector::MBox( 837, MB_OK);
		}
		else
			KWindowCollector::MBox( 828, MB_OK);
	}
	else if( stricmp( szName, "rename") == 0)
	{
		// 이름 바꾸기
		if( strlen( m_strSelCur.c_str()) > 0)
		{
			KWindowCollector::CloseReservation( "saveposition_rename");
			if( !KWindowCollector::Find( "saveposition_rename"))
			{
				KHyperView* pView = (KHyperView*) KWindowCollector::Load( "saveposition_rename");
				if( pView)
					pView->OnSetType( 1);
			}
		}
		else
			KWindowCollector::MBox( 830, MB_OK);
	}															
	else if( stricmp( szName, "add") == 0)
	{
		// 추가
		BOOL bFlag = FALSE;
		for( unsigned int i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
		{			
			CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
			KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);

			// 유료아이템추가 
			if (pItemDB && 
				(pItemDB->GetIndex() == 509 ||  // 위치 저장 주문서
				pItemDB->GetIndex() == 510 ||  // 위치 저장 주문서
				//#ifdef DEF_2007_CRISMAS_OEN_071112
				pItemDB->GetIndex() == 1290 || // 위치 저장 주문서(새로 로그를 남기기 위해 추가)
				//#endif
				pItemDB->GetIndex() == 1148))
			{
				KWindowCollector::CloseReservation( "saveposition_rename");
				if( !KWindowCollector::Find( "saveposition_rename"))
				{
					if( KSavePosSystem::m_SavePos.size() >= KSavePosSystem::MAX_LIST)
					{
						KWindowCollector::MBox( 846, MB_OK);
						return;
					}

					KHyperView* pView = (KHyperView*) KWindowCollector::Load( "saveposition_rename");
					if( pView)
						pView->OnSetType( 0);
				}

				bFlag = TRUE;					
				break;
			}
		}
		if( !bFlag)
			KWindowCollector::MBox( 831, MB_OK);			
	}
	else if( stricmp( szName, "del") == 0)		
	{
		// 삭제
		if( strlen( m_strSelCur.c_str()) > 0)
			KWindowCollector::MBox( KMsg::Make( 836, m_strSelCur.c_str()).c_str(), MB_YESNO, KWindowCollector::ACTION_SAVEPOSITION_DELETE);
		else
			KWindowCollector::MBox( 829, MB_OK);
	}
	else if( stricmp( szName, "close") == 0)
		Close();
	else
		KHyperView::OnLink( szName, varParameter);		
}


//--------------------------------------------------------------------------------------------------------------//
// View_SavePosition_Rename
//--------------------------------------------------------------------------------------------------------------//
void View_SavePosition_Rename::OnInit()
{
	Control::CContext::LockCapture();		
}	

void View_SavePosition_Rename::OnDelete()
{
	Control::CContext::UnlockCapture();
}

void View_SavePosition_Rename::UpdateData()
{
	if( KSavePosSystem::m_strTempName.size() <= 0)
	{
		KSavePosSystem::m_strTempName = "";
		SetText( "name", "");
	}
	else
	{
		sprintf( m_szName,"%s", KSavePosSystem::m_strTempName.c_str());
		SetText( "name", m_szName);			
	}

	InvalidateRect();
}

void View_SavePosition_Rename::OnLink( LPCSTR szName, lisp::var varParameter)
{
	if( stricmp( szName, "ok") == 0)			
	{
		char buf[ MAX_PATH]={0,};
		GetText( "name", buf, MAX_PATH);
		if( strlen( buf) > 0 && !KSavePosSystem::ChkName_SavePos( buf))
		{
			// 저장할 수 있는 이름 길이는 20자까지만...
			if( strlen( buf) > LEN_MYTELPTNAME)
				KWindowCollector::MBox( 840, MB_OK);
			else
			{
				if( m_byType == 0)
				{
					// 추가
					// 임시로 바꿀 이름 저장
					KSavePosSystem::m_strTempName = buf;						
					KWindowCollector::MBox( KMsg::Get( 834), MB_YESNO, KWindowCollector::ACTION_SAVEPOSITION_ADD);
				}
				else if( m_byType == 1)
				{
					// 이름바꾸기
                    KSocket::WritePacketAutoCrc(C2S_SETMYTELPT, "bss", 2, m_szName, buf);
					KSavePosSystem::ChangeName_SavePos( buf);
					KHyperView* pView = (KHyperView*) KWindowCollector::Find( "saveposition");
					if( pView)
						pView->UpdateData();
				}
			}
		}
		else
			KWindowCollector::MBox( 833, MB_OK);

		Close();
	}
	else if( stricmp( szName, "close") == 0)			
		Close();
	else
		KHyperView::OnLink( szName, varParameter);		
}

void View_SavePosition_Rename::OnSetType( BYTE byType)
{
	m_byType = byType;

	if( m_byType == 0)
		KSavePosSystem::m_strTempName = "";

	UpdateData();
}

//--------------------------------------------------------------------------------------------------------------//
// View_ChattingMacro
//--------------------------------------------------------------------------------------------------------------//
void View_ChattingMacro::OnInit() 
{
	UpdateData();
}

void View_ChattingMacro::UpdateData()
{
	for( int i=0; i<10; i++)
	{
		char szLabel[MAX_PATH]={0,};
		char szEdit[MAX_PATH]={0,};
		char szTemp[MAX_PATH]={0,};
		char szTemp2[MAX_PATH]={0,};

		sprintf( szLabel, "l%d", i);
		sprintf( szTemp, "F%d", 2+i);
		sprintf( szEdit, "e%d", i);

		SetText( szLabel, szTemp);

		GetPrivateProfileString( KMainCharInfo::m_szName.c_str(), szTemp, "", szTemp2, MAX_PATH, "./chttingmacro.ini");
		SetText( szEdit, szTemp2);
	}

	InvalidateRect();
}

void View_ChattingMacro::OnLink( LPCSTR szName, lisp::var varParameter) 
{
	if( stricmp( szName, "save") == 0) {
		for( int i=0; i<10; i++)
		{			
			char szEdit[MAX_PATH]={0,};
			char szTemp[MAX_PATH]={0,};
			char szTemp2[MAX_PATH]={0,};

			sprintf( szTemp, "F%d", 2+i);
			sprintf( szEdit, "e%d", i);
			GetText( szEdit, szTemp2, MAX_PATH);
			WritePrivateProfileString( KMainCharInfo::m_szName.c_str(), szTemp, szTemp2, "./chttingmacro.ini");
		}
		KWindowCollector::MBox( 810, MB_OK);
	} else if( stricmp( szName, "close") == 0) {
		Close();
	} else KHyperView::OnLink( szName, varParameter);
}

//--------------------------------------------------------------------------------------------------------------//
// View_Revive
//--------------------------------------------------------------------------------------------------------------//
void View_Revive::OnInit()
{
	if( KMainCharInfo::m_bPVPSrart)		m_byType = PVP;
	else								m_byType = NONE;


	// 죽었다(스킬 초기화)
	CGame_Character::Reset_ComboSkill( 0);
	CGame_Character::Reset_PileSkill();

	// 점령전시 20초후에 부활 버튼이 나옴
	if( KMainCharInfo::m_bCastle)		m_nCount = GetTickCount() + 20000;
	else								m_nCount = -1;

	//POINT pos;
	//pos.x = KWindowCollector::GetViewWidth()/2 - m_sizeWindow.cx;
	//pos.y = KWindowCollector::GetViewHeight()/2 - m_sizeWindow.cy;
	//OnMove( pos);
	//
	// 2006-03-16 창의 위치 조절 하는 부분 수정 
	POINT pos;
	pos.x = KWindowCollector::GetViewWidth() - (m_sizeWindow.cx)-50;		// quickslot창의 크기 빼기 
	pos.y = KWindowCollector::GetViewHeight()- (m_sizeWindow.cy);
	OnMove( pos);

	UpdateData();
}

void View_Revive::OnCancel()
{
	if( KWindowCollector::CloseTop())
		return;	

	if( NULL == KWindowCollector::Find( "optionmain"))
		KWindowCollector::Load( "optionmain");	
}

void View_Revive::OnLink( LPCSTR szName, lisp::var varParameter)
{
	if( !KMainCharInfo::m_bPVPSrart)
	{
		if( stricmp( szName, "ok") == 0) 
		{
			if( m_byType == REVIVE_EX || m_byType == REVIVE_KNIGHT)
			{
				// 소생술을 사용한 주술사가 너무 멀리 있던지 접속을 끊은 상태
				BOOL bReviveEX = TRUE;
				CGameTarget* pTarget = CGame_Character::FindCharacter(m_nIID);
				if( !pTarget)
				{
					bReviveEX = FALSE;
				}
				else
				{
					float dx, dz, dRange;
					dx = fabs(CGame_Character::m_Master->m_vPosi.x - pTarget->m_vPosi.x);
					dz = fabs(CGame_Character::m_Master->m_vPosi.z - pTarget->m_vPosi.z);
					dRange = sqrtf(dx*dx + dz*dz);

					if( dRange >= 320)
						bReviveEX = FALSE;
				}

				if( !bReviveEX)
				{
					KWindowCollector::MBox( 738, MB_OK);
					m_byType = NONE;	// 기본으로 다시 셋팅
				}
				else
				{
					KMainCharInfo::m_bPVPSrart = FALSE;
                    KSocket::WritePacketAutoCrc(C2S_ANS_REVIVALSKILL, "bd", 1, m_nIID);
					Close();
				}// end else
			}// end if 소생술로 살릴때
			else
			{
				KMainCharInfo::m_bPVPSrart = FALSE;
                KSocket::WritePacketAutoCrc(C2S_ANS_REVIVALSKILL, "bd", 1, 0);
				Close();
			}// end else 소생술로 살렸을때??
		}// end if ok를 눌렀을 때
		else if( stricmp( szName, "cencal") == 0) 
		{
			if( m_byType == REVIVE_EX || m_byType == REVIVE_KNIGHT)
			{
                KSocket::WritePacketAutoCrc(C2S_ANS_REVIVALSKILL, "bd", 0, m_nIID);
			}
			else
			{
                KSocket::WritePacketAutoCrc(C2S_ANS_REVIVALSKILL, "bd", 0, 0);
			}

			m_byType = NONE;	// 기본으로 다시 셋팅
		}
		else if( stricmp( szName, "revival") == 0) {
			KMainCharInfo::m_bPVPSrart = FALSE;
            KSocket::WritePacketAutoCrc(C2S_REVIVAL, "");
			Close();
		}	
	}
	else
	{
		// ***
		// PVP 상태일 때 재시작 처리
		// ***
		if( stricmp( szName, "revival") == 0) {
			KMainCharInfo::m_bPVPSrart = FALSE;
            KSocket::WritePacketAutoCrc(C2S_REVIVAL, "");
			Close();
		}	
	}
	UpdateData();
}

void View_Revive::UpdateData()
{
	HyperElement::CButton* pButton = NULL;
	switch( m_byType)
	{
	case NONE:
		{
			std::strstream s;
			char enter = '\n';

			s << KMsg::Get( 946) << enter << KMsg::Get( 947) << std::ends;
			SetText( "title", s.str());

			pButton = ( HyperElement::CButton*) FindElement( "ok");
			if( pButton)	pButton->m_bShow = FALSE;
			pButton = ( HyperElement::CButton*) FindElement( "cencal");
			if( pButton)	pButton->m_bShow = FALSE;
			pButton = ( HyperElement::CButton*) FindElement( "revival");
			if( pButton)
			{
				pButton->SetText( KMsg::Get( 386));
				if( m_nCount != -1)
					pButton->m_bShow = FALSE;
			}
		} break;
	case NORMAL:
	case REVIVE_KNIGHT:
		{
			SetText( "title", KMsg::Make( 363, m_szName, KMsg::Get(384)).c_str());

			pButton = ( HyperElement::CButton*) FindElement( "ok");
			if( pButton)	pButton->m_bShow = TRUE;
			pButton = ( HyperElement::CButton*) FindElement( "cencal");
			if( pButton)	pButton->m_bShow = TRUE;
			pButton = ( HyperElement::CButton*) FindElement( "revival");
			if( pButton)
			{
				pButton->m_bShow = TRUE;
				pButton->SetText( KMsg::Get( 386));
			}

			m_nCount = -1;
		} break;
	case REVIVE_EX:
		{
			SetText( "title", KMsg::Make( 363, m_szName, KMsg::Get(739)).c_str());

			pButton = ( HyperElement::CButton*) FindElement( "ok");
			if( pButton)	pButton->m_bShow = TRUE;
			pButton = ( HyperElement::CButton*) FindElement( "cencal");
			if( pButton)	pButton->m_bShow = TRUE;
			pButton = ( HyperElement::CButton*) FindElement( "revival");
			if( pButton)
			{
				pButton->m_bShow = TRUE;
				pButton->SetText( KMsg::Get( 386));
			}

			m_nCount = -1;
		} break;
	case PVP:
		{
			SetText( "title", KMsg::Get( 543));

			pButton = ( HyperElement::CButton*) FindElement( "ok");
			if( pButton)	pButton->m_bShow = FALSE;
			pButton = ( HyperElement::CButton*) FindElement( "cencal");
			if( pButton)	pButton->m_bShow = FALSE;
			pButton = ( HyperElement::CButton*) FindElement( "revival");
			if( pButton)
			{
				pButton->m_bShow = TRUE;
				pButton->SetText( KMsg::Get( 542));
			}

			m_nCount = -1;
		} break;


	}

	InvalidateRect();
}

void View_Revive::OnPaint()
{
	PaintWithDC();

	if( m_byType == NONE)
	{
		HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "revival");			
		if( m_nCount == -1)
		{				
			if( pButton && !pButton->m_bShow)
			{
				SetText( "title", KMsg::Get( 362));
				pButton->m_bShow = TRUE;
				InvalidateRect();
			}
		}
		else
		{
			int n = m_nCount - GetTickCount();
			if( n < 0)				
				m_nCount = -1;
			else
			{
				n/=1000;				
				SetText( "title", KMsg::Make( 811, n).c_str());
			}

			if( pButton)
				pButton->m_bShow = FALSE;
		}
	}		
}

char* View_Revive::ProcessPacket( char* p)
{
	BYTE bySkill;
	int nID;
	int targetID;
	BYTE bySkillLevel;
	BYTE b;

	p = ReadPacket( p, "bddbb", &bySkill, &nID, &targetID, &b, &bySkillLevel);
	CGameTarget* pTarget = CGame_Character::FindCharacter(nID);

	if( KMainCharInfo::m_bPVPSrart || !pTarget || pTarget->m_byKind != CK_PLAYER)
		return p;

	m_nIID = nID;
	switch( ((CGameUser*)pTarget)->m_JobNo)
	{
	case PC_MAGE:
		{
			if( bySkill == 16)			m_byType = NORMAL;			// 주술사 소생술
			else if( bySkill == 34)		m_byType = REVIVE_EX;		// 중방의장 소환술
		} break;
	case PC_KNIGHT:
		{
			if( bySkill == 35)			m_byType = REVIVE_KNIGHT;	// 무사 소생술
		} break;
	}

	sprintf( m_szName, "%s", pTarget->m_pCharaterName);

	UpdateData();

	return p;
}

void View_Revive::OnSetType( BYTE byType)
{
	m_byType = byType;
	UpdateData();
}

//--------------------------------------------------------------------------------------------------------------//
// View_WorldMap
//--------------------------------------------------------------------------------------------------------------//
void View_WorldMap::DrawTexture( int x, int y, DWORD dwColor, CTexture* pTexture, float fHalfsize, float fRotation) 
{
	int size = m_sizeWindow.cx;
	POINT pt = { x, y};
	RECT clip = { m_ptWindow.x + BORDERX, m_ptWindow.y + BORDERY, m_ptWindow.x + BORDERX + size, m_ptWindow.y + BORDERY + size};
	InflateRect( &clip, 1, 1);
	if( !PtInRect( &clip, pt))
		return;

	if( NULL == pTexture)
		return;

	FillRectWithD3D( 
		(float) x - fHalfsize, 
		(float) y - fHalfsize, 
		(float) x + fHalfsize, 
		(float) y + fHalfsize, 
		dwColor, 
		pTexture->m_pTexture, 
		fRotation);
}

void View_WorldMap::OnInit()
{
	SetCapture();
	Control::CContext::LockCapture();
	KCommand::m_bShowWorldMap = TRUE;
	InvalidateRect();
}

void View_WorldMap::OnCreate()
{
	XSystem::SetPath( 0, "Data\\HyperText\\");
	m_pHero = CTexture::Load( "mmaphero.GTX", CTexture::NO_MIPMAP);
	m_pCamera = CTexture::Load( "camera.GTX", CTexture::NO_MIPMAP);
}

void View_WorldMap::OnDelete() 
{
	SAFE_RELEASE( m_pHero);
	SAFE_RELEASE( m_pCamera);

	ReleaseCapture();
	Control::CContext::UnlockCapture();

	KGameSys::ShowMapSubMenu( 0);
	KCommand::m_bShowWorldMap = FALSE;
	KWindowCollector::HideAll( TRUE, NULL);
}

void View_WorldMap::OnPaint() 
{
	MoveButton();

	PaintWithDC();
	if( CGame_Character::m_Master) {
		KWorldMapSystem::DrawWorldMap();

		const float rate		= 0.5f;		// 미니맵 한 픽셀 / CELL_SIZE
		const int	map_left	= 30;		// 미니맵 이미지 소스의 왼쪽 에 해당하는 패치 좌표
		const int	map_bottom	= 26;		// 미니맵 이미지 소스의 아래쪽 에 해당하는 패치 좌표

		int nXOnImg = int( float( MAP_SIZE * PATCH_SIZE / 2 + ( (int) CGame_Character::m_Master->m_vPosi.x/ CELL_SIZE) - map_left * MAP_SIZE ) * rate / 4);
		int nYOnImg = int( float( MAP_SIZE * PATCH_SIZE / 2 + ( (int) CGame_Character::m_Master->m_vPosi.z/ CELL_SIZE) - map_bottom * MAP_SIZE ) * rate / 4);

		float fWidth = 800;
		float fHeight = 600;
		float fMiniMapSize = 768;
		float fAddY = float(KWorldMapSystem::nY);

		// 해상도에 따른 좌표 교정
		if ( KSetting::op.m_nResolutionWidth == 1024)
		{
			fWidth = fWidth * 1.28f;
			fMiniMapSize = fMiniMapSize * 1.28f;
			nXOnImg = int( float(nXOnImg) * 1.28f);
		}
		else if ( KSetting::op.m_nResolutionWidth == 1280)
		{
			fWidth = fWidth * 1.6f;
			fMiniMapSize = fMiniMapSize * 1.6f;
			nXOnImg = int( float(nXOnImg) * 1.6f);
		}

		if ( KSetting::op.m_nResolutionHeight == 600)
		{
			fHeight = (fHeight - fAddY);
		}
		else if ( KSetting::op.m_nResolutionHeight == 768)
		{
			fHeight = (fHeight - fAddY) * 1.28f;
			nYOnImg = int( float(nYOnImg) * 1.28f);
		}
		else if ( KSetting::op.m_nResolutionHeight == 960)
		{
			fHeight = (fHeight - fAddY) * 1.6f;	
			nYOnImg = int( float(nYOnImg) * 1.6f);
		}
		else if ( KSetting::op.m_nResolutionHeight == 1024)
		{
			fHeight = (fHeight - fAddY) * 1.7f;
			nYOnImg = int( float(nYOnImg) * 1.7f);
		}

		nXOnImg += int( fWidth / 2 - float( fMiniMapSize / 8));				// X위치 교정
		nYOnImg = (int)fHeight -nYOnImg;									// Y위치 교정

		// 카메라 방향
		DrawTexture( nXOnImg, nYOnImg, D3DCOLOR_ARGB( 255, 255, 255, 255), m_pCamera, 20, XSystem::m_fYaw);
		// 주인공 방향
		DrawTexture( nXOnImg, nYOnImg, D3DCOLOR_ARGB( 255, 255, 255, 255), m_pHero, TEXTUREHALFSIZE*2, CGame_Character::m_Master->m_Rotate + D3DX_PI);			
	}
}

void View_WorldMap::MoveButton()
{
	HyperElement::CButton* pButton = (HyperElement::CButton*) FindElement( "close");
	if( pButton)
	{
		// 해상도에 따른 좌표 교정
		float fX = 13;
		float cx = (float)pButton->m_size.cx;
		float cy = (float)pButton->m_size.cy;
		if ( KSetting::op.m_nResolutionWidth == 1024)
		{
			fX = fX * 1.28f;
			cx = cx * 1.28f; 
		}
		else if ( KSetting::op.m_nResolutionWidth == 1280)
		{
			fX = fX * 1.6f;
			cx = cx * 1.6f;
		}

		if ( KSetting::op.m_nResolutionHeight == 768)
			cy = cy * 1.28f;
		else if ( KSetting::op.m_nResolutionHeight == 960)	
			cy = cy * 1.6f;		
		else if ( KSetting::op.m_nResolutionHeight == 1024)
			cy = cy * 1.7f;

		pButton->m_pt.x =  KWindowCollector::GetViewWidth() - (int)fX - (int)cx;
		pButton->m_pt.y =  KWindowCollector::GetViewHeight() - (int)cy;			
	}
}


//--------------------------------------------------------------------------------------------------------------//
// View_Map
//--------------------------------------------------------------------------------------------------------------//
void View_Map::DrawTexture( int x, int y, DWORD dwColor, CTexture* pTexture, float fHalfsize, float fRotation) 
{
	int size = m_sizeWindow.cx;
	POINT pt = { x, y};
	RECT clip = { m_ptWindow.x + BORDERX, m_ptWindow.y + BORDERY, m_ptWindow.x + BORDERX + size, m_ptWindow.y + BORDERY + size};
	InflateRect( &clip, 1, 1);
	if( !PtInRect( &clip, pt))
		return;

	if( NULL == pTexture)
		return;

	FillRectWithD3D( 
		(float) x - fHalfsize, 
		(float) y - fHalfsize, 
		(float) x + fHalfsize, 
		(float) y + fHalfsize, 
		dwColor, 
		pTexture->m_pTexture, 
		fRotation);
}

void View_Map::OnCreate() 
{
	XSystem::SetPath( 0, "Data\\HyperText\\");
	m_pHero = CTexture::Load( "mmaphero.GTX", CTexture::NO_MIPMAP);
	m_pPoint = CTexture::Load( "mmapgeneral.GTX", CTexture::NO_MIPMAP);
	m_pCamera = CTexture::Load( "camera.GTX", CTexture::NO_MIPMAP);


	if( CGame_Character::m_Master)
	{
		m_nLastPaintX = (int)CGame_Character::m_Master->m_vPosi.x;
		m_nLastPaintY = (int)CGame_Character::m_Master->m_vPosi.z;
	}
	else
	{
		m_nLastPaintX = 0;
		m_nLastPaintY = 0;
	}		
	m_nMovePoint = 0;
	m_byZoom = 1;
	m_byZoomType = 0;
	m_Oldrc.left = m_Oldrc.top = m_Oldrc.right = m_Oldrc.bottom = -1;
}

void View_Map::OnDelete() 
{
	SAFE_RELEASE( m_pHero);
	SAFE_RELEASE( m_pPoint);
	SAFE_RELEASE( m_pCamera);

}

POINT View_Map::ServerPosToScreen( int x, int y)
{
	float targetx = ToClient( x, XSystem::m_originPatchX) - m_nLastPaintX;
	float targety = ToClient( y, XSystem::m_originPatchY) - m_nLastPaintY;

    targetx = targetx * float( PATCHSIZE * 2) * m_byZoom / float( MAP_SIZE * CELL_SIZE);
    targety = - targety * float( PATCHSIZE * 2) * m_byZoom / float( MAP_SIZE * CELL_SIZE);

	POINT pt = { (long)targetx, (long)targety};

	return pt;
}

POINT View_Map::TargetPosToScreen( CGameTarget* pTarget)
{
	int targetx = (int)pTarget->m_vPosi.x - m_nLastPaintX;
	int targety = (int)pTarget->m_vPosi.z - m_nLastPaintY;

	targetx = targetx * PATCHSIZE * m_byZoom /  (MAP_SIZE * CELL_SIZE);
	targety = - targety * PATCHSIZE * m_byZoom / (MAP_SIZE * CELL_SIZE);		

	POINT pt = { (long)targetx, (long)targety};

	return pt;
}

// 입력: 사각영역 = mapRect (left,top 이 화면 왼쪽위), 바깥점 = in
// 출력: 충돌면 = 리턴값(0,1,2,3), 사각영역 위의 점 = out
// y 좌표는 화면 위쪽방향이 +
float View_Map::FindCrossPoint(RECT &mapRect,D3DXVECTOR2 &in,D3DXVECTOR2 &out, float& fRot)
{
	D3DXVECTOR2	center;
	float		mapRectDx, mapRectDy;
	float		dx, dy;
	float		a, b;

	mapRectDx = (float)mapRect.right - mapRect.left;
	mapRectDy = (float)mapRect.top - mapRect.bottom;

	assert(mapRectDx);
	assert(mapRectDy);
	if( !( mapRectDx && mapRectDy))
		return FALSE;

	center.x = mapRect.left + mapRectDx / 2;
	center.y = mapRect.bottom + mapRectDy / 2;

	dx = in.x - center.x;
	dy = in.y - center.y;

	assert(dx || dy);
	if( !( dx || dy))
		return FALSE;

	if (dx == 0)
	{
		if (dy > 0) // 윗변
		{
			out.x = center.x;
			out.y = center.y + mapRect.top;
			fRot = 0.0f;
			return TRUE;
		}
		else // 아랫변
		{
			out.x = center.x;
			out.y = center.y + mapRect.bottom;
			fRot = D3DX_PI;
			return TRUE;
		}
	}
	else if (dy == 0)
	{
		if (dx > 0) // 오른변
		{
			out.x = center.x + mapRect.right;
			out.y = center.y;
			fRot = ( D3DX_PI / 2);
			return TRUE;
		}
		else // 왼변
		{
			out.x = center.x + mapRect.left;
			out.y = center.y;
			fRot = ( D3DX_PI / 2)* 3;
			return TRUE;
		}		
	}
	else
	{
		// 비교용 기울기 (각변에 dx * mapRectDx 를 곱했음)
		a = mapRectDx * abs(dy); // vector 기울기 
		b = mapRectDy * abs(dx); // rect 모서리 기울기

		if (a > b)
		{
			if (dy > 0) // 윗변
			{
				out.x = (float)center.x + (mapRect.top - center.y) * dx / dy;
				out.y = (float)mapRect.top;
				fRot = 0.0f;
				return TRUE;
			}
			else // 아랫변
			{
				out.x = (float)center.x + (mapRect.bottom - center.y) * dx / dy;
				out.y = (float)mapRect.bottom;
				fRot = D3DX_PI;
				return TRUE;
			}
		}
		else
		{
			if (dx > 0) // 오른변
			{
				out.x = (float)mapRect.right;
				out.y = (float)center.y + (mapRect.right - center.x) * dy / dx;
				fRot = (D3DX_PI / 2);
				return TRUE;
			}
			else // 왼변
			{
				out.x = (float)mapRect.left;
				out.y = (float)center.y + (mapRect.left - center.x) * dy / dx;
				fRot = ( D3DX_PI / 2) * 3;
				return TRUE;
			}
		}
	}

	return FALSE;
}

void View_Map::OnPaint() 
{
	PaintWithDC();

	if( CGame_Character::m_Master)
	{

			int size = m_sizeWindow.cx;
			RECT clip = { m_ptWindow.x + BORDERX, m_ptWindow.y + BORDERY, m_ptWindow.x + BORDERX + size, m_ptWindow.y + BORDERY + size};

			int nCenterX = m_ptWindow.x + size / 2;
			int nCenterY = m_ptWindow.y + size / 2;

			int nChangeX=nCenterX;
			int nChangeY=nCenterY;
			int nMyPointX = m_nMap_inMyPointX;
			int nMyPointY = m_nMap_inMyPointY;

			KMiniMapSystem::DrawMiniMap( clip, nMyPointX, nMyPointY, m_byZoom);

			// NPC			
			for( CGame_Character::t_TargetInfoMap::iterator it = CGame_Character::m_TargetInfoMap.begin(); it != CGame_Character::m_TargetInfoMap.end(); ++it) {
				CGameTarget* pTarget = (*it).second.m_pTarget;

				if( pTarget->m_byKind == CK_NPC) 
				{
					POINT pt = TargetPosToScreen( pTarget);
					DrawTexture( pt.x + nChangeX, pt.y + nChangeY, D3DCOLOR_ARGB( 255, 255, 255, 255), m_pPoint, TEXTUREHALFSIZENPC);
				}
			}


			// Party
			for( KPartySystem::t_party::iterator it = KPartySystem::m_vParty.begin(); it != KPartySystem::m_vParty.end(); ++it) {
				POINT pt = ServerPosToScreen( (*it).x, (*it).y);
				DrawTexture( pt.x + nChangeX, pt.y + nChangeY, D3DCOLOR_ARGB( 255, 0, 255, 0), m_pPoint, TEXTUREHALFSIZEPARTY);
			}

			// Quest
			if( KGameSys::ChkShowQuestPosition()){
				POINT pt = ServerPosToScreen( KGameSys::GetQuestPosition_X(), KGameSys::GetQuestPosition_Y());
				pt.x += nChangeX;
				pt.y += nChangeY;

				if( PtInRect( &clip, pt))
					DrawTexture( pt.x, pt.y, D3DCOLOR_ARGB( 255, 255, 0, 0), m_pPoint, TEXTUREHALFSIZEQUEST);
				else{
					D3DXVECTOR2 vInput( float( pt.x), float( KWindowCollector::GetViewHeight() - pt.y));
					D3DXVECTOR2 vOut;
					clip.top = KWindowCollector::GetViewHeight() - clip.top;
					clip.bottom = KWindowCollector::GetViewHeight() - clip.bottom;					
					float fRot;
					if( FindCrossPoint( clip, vInput, vOut, fRot))
						DrawTexture( (int) vOut.x, KWindowCollector::GetViewHeight() - (int) vOut.y, D3DCOLOR_ARGB( 255, 255, 0, 0), m_pHero, TEXTUREHALFSIZE * 2, fRot);
				}
			}

			// 카메라 방향
			DrawTexture( nChangeX, nChangeY, D3DCOLOR_ARGB( 255, 255, 255, 255), m_pCamera, 20, XSystem::m_fYaw);

			// 주인공 방향
			DrawTexture( nChangeX, nChangeY, D3DCOLOR_ARGB( 255, 255, 255, 255), m_pHero, TEXTUREHALFSIZE*2, CGame_Character::m_Master->m_Rotate + D3DX_PI);

	}
}

void View_Map::OnPaint( HDC hdc, LPRECT prcClip)
{
	KHyperView::OnPaint( hdc, prcClip);			

	if( !CGame_Character::m_Master)
		return;

	// 윈도우의 x사이즈를 알아온다.
	int size = m_sizeWindow.cx;
	// 윈도우 전체 사이즈를 알아온다.
	RECT clip = { m_ptWindow.x + BORDERX, m_ptWindow.y + BORDERY, m_ptWindow.x + BORDERX + size, m_ptWindow.y + BORDERY + size};
	// 현재 윈도우와 영역 교차?
	IntersectRect( &clip, &clip, prcClip);

	// 윈도우의 절반 사이즈를 알아온다.
	int nCenterX = m_ptWindow.x + size / 2;
	int nCenterY = m_ptWindow.y + size / 2;

	// 사이즈가 0이면 그리지 않는다.
	if( clip.left == 0 && clip.right == 0 && clip.top == 0 && clip.bottom == 0)
		return;

	// 미니맵의 한 픽샐이 맵단위 0.5
	float rate				= 0.5;		// 미니맵 한 픽셀 / CELL_SIZE

	// 왼쪽 끝의 패치가 28에 26인듯
	const int	map_left	= 28;		// 미니맵 이미지 소스의 왼쪽 에 해당하는 패치 좌표
	const int	map_bottom	= 26;		// 미니맵 이미지 소스의 아래쪽 에 해당하는 패치 좌표

	// 던전일경우 픽쉴당 맵단위가 1
	if( KMiniMapSystem::m_bDungeon)
		rate = 1;

	// 줌 적용해서 영역을 넓힌다.
	RECT rc = { 0, 0, KMiniMapSystem::m_nSizeX * m_byZoom, KMiniMapSystem::m_nSizeY * m_byZoom};
	OffsetRect( &rc, nCenterX, nCenterY);

	// 이미지 x, y 번호?
	int nXOnImg, nYOnImg;

	// x
	int nMapCenterX = ( MAP_SIZE * PATCH_SIZE / 2);											// 맵 중앙 위치
	nXOnImg = nMapCenterX + ((int) CGame_Character::m_Master->m_vPosi.x / CELL_SIZE);	// 중앙에서 캐릭터 위치
	// 0, 0 중앙에서 내 위치 보정
	int nStartMiniMapX = ( MAP_SIZE * PATCH_SIZE / 2) - (KMiniMapSystem::m_nMap_left * MAP_SIZE);	// 미니맵의 시작 위치
	// 미니맵을 찍을 시작 위치, KMiniMapSystem::m_nMap_left
	// KMiniMapSystem::m_nCorrection 오차 수정
	nXOnImg = (int)((float)(nXOnImg - nStartMiniMapX) * rate + KMiniMapSystem::m_nCorrection) * m_byZoom;


	// y
	int nMapCenterY = ( MAP_SIZE * PATCH_SIZE / 2);											// 맵 중앙 위치
	nYOnImg = nMapCenterY + ((int) CGame_Character::m_Master->m_vPosi.z / CELL_SIZE);	// 중앙에서 캐릭터 위치
	int nStartMiniMapY = ( MAP_SIZE * PATCH_SIZE / 2) - (KMiniMapSystem::m_nMap_bottom * MAP_SIZE);	// 미니맵의 시작 위치
	// KMiniMapSystem::m_nCorrection 오차 수정
	nYOnImg = (int)((float)(nYOnImg - nStartMiniMapY) * rate + KMiniMapSystem::m_nCorrection) * m_byZoom;	

	m_nMap_inMyPointX = nXOnImg;
	m_nMap_inMyPointY = nYOnImg;

	nYOnImg = KMiniMapSystem::m_nSizeY * m_byZoom - nYOnImg;
	OffsetRect( &rc, -nXOnImg, -nYOnImg);

	m_nMovePoint = 0;
	m_nMovePointX = m_nMovePointY = 0;
	/*
	if( rc.top > clip.top)			
	{
	m_nMovePointY = rc.top - clip.top;
	rc.top = clip.top;
	m_nMovePoint += MOVE_TOP;
	}
	if( rc.left > clip.left)	
	{
	m_nMovePointX = rc.left - clip.left;
	rc.left = clip.left;
	m_nMovePoint += MOVE_LEFT;
	}
	if( rc.bottom < clip.bottom)
	{
	m_nMovePointY = clip.bottom - rc.bottom;
	rc.bottom = clip.bottom;
	m_nMovePoint += MOVE_BOTTOM;
	}
	if( rc.right < clip.right)	
	{
	m_nMovePointX = clip.right - rc.right;
	rc.right = clip.right;
	m_nMovePoint += MOVE_RIGHT;
	}
	*/
	if( m_Oldrc.top != rc.top || m_Oldrc.left != rc.left ||
		m_Oldrc.right != rc.right || m_Oldrc.bottom != rc.bottom)
	{
		m_nLastPaintX = int( CGame_Character::m_Master->m_vPosi.x);
		m_nLastPaintY = int( CGame_Character::m_Master->m_vPosi.z);

		m_Oldrc = rc;
	}
}

void View_Map::OnMouseMove( POINT pt, WPARAM wParam)
{
	int size = m_sizeWindow.cx;

	RECT rc = 
	{
		m_ptWindow.x, 
			m_ptWindow.y,
			m_ptWindow.x + m_sizeWindow.cx,
			m_ptWindow.y + m_sizeWindow.cy
	};

	if( Control::CContext::m_pctrTrack != this)
		if( PtInRect( &rc, pt))
			SetTrack();

	if (PtInRect(&rc, pt) && CGame_Character::m_Master)
	{
		BOOL bSetTip = FALSE;

		if (Control::CContext::m_pctrTrack == this)
		{
			for (CGame_Character::t_TargetInfoMap::iterator it = CGame_Character::m_TargetInfoMap.begin(); 
				it != CGame_Character::m_TargetInfoMap.end(); ++it)
			{
				CGameTarget* pTarget = (*it).second.m_pTarget;


				if( pTarget->m_byKind == CK_NPC) 
				{
					POINT ptOffset = TargetPosToScreen( pTarget);

					int nCenterX = m_ptWindow.x + size / 2;
					int nCenterY = m_ptWindow.y + size / 2;

					int nChangeX=nCenterX;
					int nChangeY=nCenterY;
					if( m_nMovePoint & MOVE_LEFT)
						nChangeX += m_nMovePointX;
					if( m_nMovePoint & MOVE_TOP)
						nChangeY += m_nMovePointY;
					if( m_nMovePoint & MOVE_RIGHT)
						nChangeX -= m_nMovePointX;
					if( m_nMovePoint & MOVE_BOTTOM)
						nChangeY -= m_nMovePointY;

					RECT rcNPC = { 
						ptOffset.x + nChangeX - TEXTUREHALFSIZE,
							ptOffset.y + nChangeY - TEXTUREHALFSIZE,
							ptOffset.x + nChangeX + TEXTUREHALFSIZE,
							ptOffset.y + nChangeY + TEXTUREHALFSIZE};

						if (PtInRect(&rcNPC, pt))
						{
							SetToolTip( pTarget->m_pCharaterName); // DEF_S34_DIOB_080424_23
							bSetTip = TRUE;
							break;
						}
				}
			}

			// Party
			for( KPartySystem::t_party::iterator it = KPartySystem::m_vParty.begin(); it != KPartySystem::m_vParty.end(); ++it) {
				POINT ptOffset = ServerPosToScreen( (*it).x, (*it).y);

				int nCenterX = m_ptWindow.x + size / 2;
				int nCenterY = m_ptWindow.y + size / 2;

				int nChangeX=nCenterX;
				int nChangeY=nCenterY;
				if( m_nMovePoint & MOVE_LEFT)
					nChangeX += m_nMovePointX;
				if( m_nMovePoint & MOVE_TOP)
					nChangeY += m_nMovePointY;
				if( m_nMovePoint & MOVE_RIGHT)
					nChangeX -= m_nMovePointX;
				if( m_nMovePoint & MOVE_BOTTOM)
					nChangeY -= m_nMovePointY;

				RECT rcParty = { 
					ptOffset.x + nChangeX - TEXTUREHALFSIZEPARTY,
						ptOffset.y + nChangeY - TEXTUREHALFSIZEPARTY,
						ptOffset.x + nChangeX + TEXTUREHALFSIZEPARTY,
						ptOffset.y + nChangeY + TEXTUREHALFSIZEPARTY};

					if( PtInRect( &rcParty, pt)) {
						SetToolTip( (*it).name.c_str());
						bSetTip = TRUE;
						break;
					}
			}

		}

		if (!bSetTip)
			KGameSys::SetToolTip( "");
	}

	KHyperView::OnMouseMove( pt, wParam);
}

void View_Map::OnLink( LPCSTR szName, lisp::var param) 
{
	POINT pt = { m_ptWindow.x, m_ptWindow.y};

	if( stricmp( szName, "reduce") == 0)
	{
		// 축소
		WritePrivateProfileInt( KMainCharInfo::m_szName.c_str(), "maptype", 0, "./setting.ini");
		if( m_byZoomType & MAP_ZOOM_A)
		{
			// 기존 창이 X2면 X1로...
			Close();
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( m_strMapName.c_str());
			pView->OnMove( pt);
			if( m_byZoomType & MAP_WINDOW_A)
				pView->OnSetType( MAP_NORMAL | MAP_WINDOW_A);
			else if( m_byZoomType & MAP_WINDOW_B)
				pView->OnSetType( MAP_NORMAL | MAP_WINDOW_B);
		}
		else if( m_byZoomType & MAP_ZOOM_B)
		{
			// 기존 창이 X3면 X2로...
			Close();
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( m_strMapName.c_str());
			pView->OnMove( pt);		
			if( m_byZoomType & MAP_WINDOW_A)
				pView->OnSetType( MAP_ZOOM_A | MAP_WINDOW_A);
			else if( m_byZoomType & MAP_WINDOW_B)
				pView->OnSetType( MAP_ZOOM_A | MAP_WINDOW_B);
		}			
	}
	else if( stricmp( szName, "extend") == 0)
	{
		// 확대
		WritePrivateProfileInt( KMainCharInfo::m_szName.c_str(), "maptype", 1, "./setting.ini");
		if( m_byZoomType & MAP_NORMAL)
		{
			// 기존 창이 X1면 X2로...
			Close();
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( m_strMapName.c_str());
			pView->OnMove( pt);			
			if( m_byZoomType & MAP_WINDOW_A)
				pView->OnSetType( MAP_ZOOM_A | MAP_WINDOW_A);
			else if( m_byZoomType & MAP_WINDOW_B)
				pView->OnSetType( MAP_ZOOM_A | MAP_WINDOW_B);
		}
		else if( m_byZoomType & MAP_ZOOM_A)
		{
			// 기존 창이 X2면 X3으로...
			Close();
			KHyperView* pView = (KHyperView*) KWindowCollector::Load( m_strMapName.c_str());
			pView->OnMove( pt);
			if( m_byZoomType & MAP_WINDOW_A)
				pView->OnSetType( MAP_ZOOM_B | MAP_WINDOW_A);
			else if( m_byZoomType & MAP_WINDOW_B)
				pView->OnSetType( MAP_ZOOM_B | MAP_WINDOW_B);
		}
	}
	else
		KHyperView::OnLink( szName, param);
}

void View_Map::OnMouseLeave( POINT pt, WPARAM wParam)
{
	KGameSys::SetToolTip( "");
	KHyperView::OnMouseLeave( pt, wParam);
}

void View_Map::OnSetType( BYTE byType)
{
	// 창 종류(크기가 다른창)가 2가지 있다.
	if( byType & MAP_WINDOW_A)		
		m_strMapName = "map";
	else if( byType & MAP_WINDOW_B)
		m_strMapName = "map2";

	m_byZoomType = byType;

	// 타입으로 몇배 확대인지 확인
	if( m_byZoomType & MAP_NORMAL)
		m_byZoom = 1;
	else if( m_byZoomType & MAP_ZOOM_A)
		m_byZoom = 2;
	else if( m_byZoomType & MAP_ZOOM_B)		
		m_byZoom = 4;

	m_nMovePoint = 0;

	InvalidateRect();
}
