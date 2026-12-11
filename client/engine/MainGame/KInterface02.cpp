#include "StdAfx.h"
#include "kInterface02.h"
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
#include "event.h"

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

//- sea 2006-02-09 ---------------------------------------------------------------------------------------
// 기타 게임 설정을 쓸경우만 쓴다. 
//#define _GUIDEBOOK

///////////////////////////////////////////////////////////////////////////////
// PROCESSORS ->
///////////////////////////////////////////////////////////////////////////////
//--------------------------------------------------------------------------------------------------------------//
// View_GraphicsOption
//--------------------------------------------------------------------------------------------------------------//

void View_GraphicsOption::OnInit()
{
	m_opPrev = KSetting::op;
	m_opEdit = m_opPrev;
	SAFE_LISTSEL( texturelod, m_opPrev.m_nTextureLOD);
	SAFE_LISTSEL( watereffect, m_opPrev.m_nWaterEffect);
	SAFE_LISTSEL( deco, m_opPrev.m_nGrassRendering);
	SAFE_LISTSEL( shadow, m_opPrev.m_nShadow);
	SAFE_LISTSEL( terrainlod, m_opPrev.m_nTerrain);
	SAFE_LISTSEL( gamma, m_opPrev.m_nGamma);
	SAFE_LISTSEL( charfov, m_opPrev.m_nCharFOV);
	SAFE_LISTSEL( effect, m_opPrev.m_nEffect);
	SAFE_LISTSEL( font, m_opEdit.m_nShowName);
	SAFE_LISTSEL( objectloadtype, m_opEdit.m_nObjectLoadtype);
	SAFE_LISTSEL( postProcess, m_opEdit.m_nPostProcess);
	SAFE_LISTSEL( postProcessBrightness, m_opEdit.m_nPostProcessBrightness);
}

void View_GraphicsOption::OnMessage( int nType, CControl* pFrom)
{
    if( nType == CControl::CM_LIST_SELCHANGE) {
        SAFE_LISTGET( texturelod, m_opEdit.m_nTextureLOD);
        SAFE_LISTGET( watereffect, m_opEdit.m_nWaterEffect);
        SAFE_LISTGET( deco, m_opEdit.m_nGrassRendering);
        SAFE_LISTGET( shadow, m_opEdit.m_nShadow);
        SAFE_LISTGET( terrainlod, m_opEdit.m_nTerrain);
        SAFE_LISTGET( gamma, m_opEdit.m_nGamma);
        SAFE_LISTGET( charfov, m_opEdit.m_nCharFOV);
        SAFE_LISTGET( effect, m_opEdit.m_nEffect);
        SAFE_LISTGET( font, m_opEdit.m_nShowName);
        SAFE_LISTGET( objectloadtype, m_opEdit.m_nObjectLoadtype);
        SAFE_LISTGET( postProcess, m_opEdit.m_nPostProcess);
        SAFE_LISTGET( postProcessBrightness, m_opEdit.m_nPostProcessBrightness);
    }
}

void View_GraphicsOption::OnOK()
{
	OnApply();
	Close();
}

void View_GraphicsOption::OnCancel()
{
	if( m_opPrev != KSetting::op){
		KSetting::OnChangeOp( m_opPrev);
		KSetting::Save();
	}
	Close();
}

void View_GraphicsOption::OnApply()
{
	if( KSetting::op != m_opEdit) {
		KSetting::OnChangeOp( m_opEdit);
		KSetting::Save();
	}
}

void View_GraphicsOption::OnLink( LPCTSTR szName, lisp::var var) 
{
	if( stricmp( szName, "apply") == 0)
		OnApply();
	else KHyperView::OnLink( szName, var);
}


void View_GraphicsOption::OnPaint()
{
	PaintWithDC();
	char buff[20];
	sprintf(buff, "%.02f FPS", XSystem::m_fFPS);

	XSystem::m_pFont->DrawText((float)(m_ptWindow.x + m_sizeWindow.cx -100),  (float)(m_ptWindow.y - 22), D3DCOLOR_ARGB(255,255,255,0), buff);
}


//--------------------------------------------------------------------------------------------------------------//
// View_SoundOption
//--------------------------------------------------------------------------------------------------------------//
void View_SoundOption::OnInit()
{
    // 현재 옵션을 백업하고 편집할 옵션을 따로 저장한다.
	m_opPrev = KSetting::op;
	m_opEdit = m_opPrev;

	SAFE_LISTSEL( effectvolume, m_opPrev.m_nEffectVolume);
	SAFE_LISTSEL( bgmvolume, m_opPrev.m_nBgmVolume);
	SAFE_LISTSEL( soundtype, m_opPrev.m_nSoundType);
}

void View_SoundOption::OnMessage( int nType, CControl* pFrom)
{
	if( nType == CControl::CM_LIST_SELCHANGE) {
		SAFE_LISTGET( effectvolume, m_opEdit.m_nEffectVolume);
		SAFE_LISTGET( bgmvolume, m_opEdit.m_nBgmVolume);
		SAFE_LISTGET( soundtype, m_opEdit.m_nSoundType);

		if( KSetting::op != m_opEdit) {
			KSetting::OnChangeOp( m_opEdit);
			KSetting::Save();
		}
	}
}

void View_SoundOption::OnOK()
{
	Close();
}


//--------------------------------------------------------------------------------------------------------------//
// View_GameEtcOption
//--------------------------------------------------------------------------------------------------------------//
void View_GameEtcOption::OnInit()
{
	m_opPrev = KSetting::op;
	m_opEdit = m_opPrev;


	SAFE_LISTSEL( tip, m_opPrev.m_nTip);
	SAFE_LISTSEL( guidelist, m_opPrev.m_nGuide);
	SAFE_LISTSEL( chatting, m_opPrev.m_nChattingType);
	SAFE_LISTSEL( filter, m_opPrev.m_nFilterOnOff);
	SAFE_LISTSEL( trade, m_opPrev.m_nTrade_Refusal);
	SAFE_LISTSEL( party, m_opPrev.m_nParty_Refusal);
	SAFE_LISTSEL( pvp, m_opPrev.m_nPVP_Refusal);
	SAFE_LISTSEL( showhelmet, m_opPrev.m_ShowHelmet);



}


void View_GameEtcOption::OnMessage( int nType, CControl* pFrom)
{
	if( nType == CControl::CM_LIST_SELCHANGE) {
		SAFE_LISTGET( tip, m_opEdit.m_nTip);
		SAFE_LISTGET( guidelist, m_opEdit.m_nGuide);		// sea 2006-02-09 초보자 가이드 기타 게임 설정에 추가분 
		SAFE_LISTGET( chatting, m_opEdit.m_nChattingType);
		SAFE_LISTGET( filter, m_opEdit.m_nFilterOnOff);
		SAFE_LISTGET( trade, m_opEdit.m_nTrade_Refusal);
		SAFE_LISTGET( party, m_opEdit.m_nParty_Refusal);
		SAFE_LISTGET( pvp, m_opEdit.m_nPVP_Refusal);
		SAFE_LISTGET( showhelmet, m_opEdit.m_ShowHelmet);


		if( KSetting::op != m_opEdit) {
			int nMsg;
			char Command[MAX_PATH]={0,};
			// 거래
			if( KSetting::op.m_nTrade_Refusal != m_opEdit.m_nTrade_Refusal)
			{
				if( m_opEdit.m_nTrade_Refusal)		nMsg = 276;
				else								nMsg = 274;
				sprintf( Command, KMsg::Get( nMsg));
				KCommand::ProcessCommand( Command);
			}
			// 일행
			if( KSetting::op.m_nParty_Refusal != m_opEdit.m_nParty_Refusal)
			{
				if( m_opEdit.m_nParty_Refusal)		nMsg = 280;
				else								nMsg = 278;
				sprintf( Command, KMsg::Get( nMsg));
				KCommand::ProcessCommand( Command);
			}
			// 대결
			if( KSetting::op.m_nPVP_Refusal != m_opEdit.m_nPVP_Refusal)
			{
				if( m_opEdit.m_nPVP_Refusal)		nMsg = 911;
				else								nMsg = 910;
				sprintf( Command, KMsg::Get( nMsg));
				KCommand::ProcessCommand( Command);
			}



			KSetting::OnChangeOp( m_opEdit);
			KSetting::Save();
		}
	}
}

void View_GameEtcOption::OnOK() 
{
	Close();
}

//--------------------------------------------------------------------------------------------------------------//
// View_EnchantItem
//--------------------------------------------------------------------------------------------------------------//
void View_EnchantItem::SetIID(int iidCharm,int iidTarget)
{
	m_iidCharm = iidCharm;
	m_iidTarget = iidTarget;
}

void View_EnchantItem::OnInit()
{
	KGameSys::MoveLock();
	SetCapture();
	Control::CContext::LockCapture();

	m_pProgressBar = (HyperElement::CProgressBar *)m_pRoot->FindElement("bar");
	m_pProgressBar->m_bar.SetProgress(0.f);
	m_pProgressBar->m_bar.m_nBrush = CProgress::ENCHANTIMG;

	m_progress = 0.f;

	m_bEnchanted = false;
	m_byType = ENCHANT;

	UpdateData();
}

void View_EnchantItem::OnDelete()
{
	KGameSys::ReleaseMoveLock();
	ReleaseCapture();
	Control::CContext::UnlockCapture();
}

void View_EnchantItem::OnPaint()
{
	if (m_bEnchanted)
		return;

	float fEnd = 5.f;
	switch( m_byType)
	{
	case WEAPON_UPGRADE_DESTROY:
	case WEAPON_UPGRADE_RATEUP:
		fEnd = 1.5f;
		break;
	case WEAPON_UPGRADE_LEVEL:
		fEnd = 5.f;
		break;
	}

	if (m_progress > fEnd)
	{
		Close();
		switch( m_byType)
		{
		case ENCHANT:
		case PROTECTENCHANT:
			{
                KSocket::WritePacketAutoCrc(C2S_ENCHANTITEM, "dd", m_iidCharm, m_iidTarget);
			}
			break;
		case WEAPON_UPGRADE_DESTROY:
			{
                KSocket::WritePacketAutoCrc(C2S_UPGRADEITEM, "bd", UI_DESTROY, m_iidCharm);
			}
			break;
		case WEAPON_UPGRADE_RATEUP:
			{
                KSocket::WritePacketAutoCrc(C2S_UPGRADEITEM, "bd", UI_RATEUP, m_iidCharm); 
			}
			break;
		case WEAPON_UPGRADE_LEVEL:
			{
                KSocket::WritePacketAutoCrc(C2S_UPGRADEITEM, "bd", UI_LEVEL, m_iidCharm);
			}
			break;
		case ITEM_MIXING:
			{
				View_ItemMixing* pView = (View_ItemMixing*)KWindowCollector::Find("mix");
				if( pView)
				{
					pView->Send_Data();
				}

			}
			break;


		}

		m_bEnchanted = true;
		return;
	}

	m_progress += g_pMyD3DApp->m_fElapsedTime;
	m_pProgressBar->m_bar.SetProgress(m_progress / fEnd);

	PaintWithDC();
}

void View_EnchantItem::OnSetType( BYTE byType)
{
	m_byType = byType;
	switch( m_byType)
	{
	case ENCHANT:					SetText( "title", KMsg::Get( 874));		break;
	case PROTECTENCHANT:			SetText( "title", KMsg::Get( 875));		break;
	case WEAPON_UPGRADE_DESTROY:	SetText( "title", KMsg::Get( 876));		break;
	case WEAPON_UPGRADE_RATEUP:		SetText( "title", KMsg::Get( 877));		break;
	case WEAPON_UPGRADE_LEVEL:		SetText( "title", KMsg::Get( 878));		break;
	case ITEM_MIXING:				SetText( "title", KMsg::Get( 1269));	break;
	}

	InvalidateRect();
}

//--------------------------------------------------------------------------------------------------------------//
// View_MoveItem
//--------------------------------------------------------------------------------------------------------------//
void View_MoveItem::ValidateCount( BOOL bUpdateEdit)
{
	if( IsTransform())
		m_nMaxCount = 1;

	if( m_nCount < 0)
		m_nCount = m_nMaxCount;

	m_nCount = max( 0 , min( m_nCount, m_nMaxCount));

	if( bUpdateEdit) {
		char dest[ MAX_PATH];
		char src[ MAX_PATH];

		GetText( "count", dest, MAX_PATH);
		itoa( m_nCount, src, 10);

		if( strcmp( src, dest) != 0) {
			if( m_nCount == 0)		SetText( "count", "");
			else					SetTexti( "count", m_nCount);
		}
	}


	InvalidateRect();
}

void View_MoveItem::OnMessage( int nType, CControl* pFrom) 
{
	if( nType == CM_EDIT_CHANGE) {			
		HyperElement::CEdit* pEdit = (HyperElement::CEdit*) FindElement( "count");	
		if( pFrom != &pEdit->m_editor)
			return;

		char buf[ MAX_PATH];
		GetText( "count", buf, MAX_PATH);

		if( buf[0] == '\0') {
			m_nCount = 0;
			ValidateCount( FALSE);
		} else {
			for( char* p = buf; p ; ++p)
			{
				if( *p & 0x80) {
					//	if(Control::IsDBCSLeadByteEx(m_nCodePage, *p)) {
					break;
				} else {
					if( !isdigit( *p))
						break;
				}
			}

			if( *p == '\0') {
				int nCount = atoi( buf);
				if( m_nCount != nCount) {
					m_nCount = nCount;
					ValidateCount();
				}
			}
			else {
				ValidateCount();
			}
		}
	}
}

void View_MoveItem::Set( int nType, int nIID, int nItemIndex, int nMaxCount) 
{
	m_nType = nType;
	m_nIID = nIID;
	m_nItemIndex = nItemIndex;
	m_nMaxCount = nMaxCount;
	m_nCount = 1;

	KMacro::CItem* pItem = KMacro::FindItem( m_nItemIndex);
	if( !pItem) {
		Close();
		return;
	}

	HyperElement::CEdit* pEdit = ( HyperElement::CEdit*) FindElement( "Message");
	if( pEdit) {
		std::string s;
		switch( m_nType) {
			case KWindowCollector::MOVEITEM_TRASH:
				s = KMsg::Make( 148, pItem->GetItemName());
				break;
			case KWindowCollector::MOVEITEM_BUY:
				s = KMsg::Make( 149, pItem->GetItemName());
				break;
			case KWindowCollector::MOVEITEM_SELL:
				s = KMsg::Make( 150, pItem->GetItemName());
				break;
			case KWindowCollector::MOVEITEM_DROP:
				s = KMsg::Make( 160, pItem->GetItemName());
				break;
		}

		pEdit->SetText( s.c_str());
	}

	ValidateCount();
}

void View_MoveItem::OnLink( LPCTSTR szName, lisp::var varParameter)
{		
	if( stricmp( szName, "plus") == 0) {
		m_nCount++;
		ValidateCount();
	}
	else if( stricmp( szName, "minus") == 0) {
		m_nCount--;
		ValidateCount();
	}	

	KHyperView::OnLink( szName, varParameter);
}

void View_MoveItem::OnOK()
{		
	// 알(둔갑술) 아이템일때...
	if( IsTransform())
		m_nCount = 1;

	if( m_nCount > 0) {
		switch( m_nType) {
			case KWindowCollector::MOVEITEM_BUY:
				{
                    KSocket::WritePacketAutoCrc(C2S_BUYITEM, "ww", m_nItemIndex, m_nCount);
				}
				break;
			case KWindowCollector::MOVEITEM_SELL:
				{
                    KSocket::WritePacketAutoCrc(C2S_SELLITEM, "dw", m_nIID, m_nCount);
				}
				break;
			case KWindowCollector::MOVEITEM_DROP:
				{
					if( CGame_Character::m_Master)
					{
						float height = XEngine::GetFloor( CGame_Character::m_Master->m_vPosi.x, CGame_Character::m_Master->m_vPosi.z);
						if( fabs( height - CGame_Character::m_Master->m_vPosi.y) < 4) {
                            KSocket::WritePacketAutoCrc(C2S_DROPITEM, "dd", m_nIID, m_nCount);
						} else {
							KWindowCollector::MBox( 161, MB_OK);
						}
					}
				}
				break;
		}
	}
	Close();
}

void View_MoveItem::OnCancel()
{
	Close();
}

BOOL View_MoveItem::IsTransform()
{
	CItemInfo *pInfo = KMainCharInfo::FindItemFromIID( m_nIID);
	BOOL bItemTypeIsTransform = FALSE;
	if( pInfo) 
	{
		KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, pInfo->wIndex);
		if( pItemDB->m_nBigClass == IC_TRANSFORM)			
			bItemTypeIsTransform = TRUE;			
	}
	return bItemTypeIsTransform;
}

//--------------------------------------------------------------------------------------------------------------//
// View_CookingList
//--------------------------------------------------------------------------------------------------------------//
void View_CookingList::OnInit()
{
	m_byType = KGameSys::COOKING;
	m_byCount = 1;
	if( (KMainCharInfo::m_dwGState & CGS_ONPK) || (KMainCharInfo::m_dwGState & CGS_ONPVP))
	{
		KGameSys::AddInfoMessage( KMsg::Get(535), TEXTCOLOR_INFOMSG);
		OnCancel();
	}

	// 고등어
	m_nTable[0][0].nIndex =239;
	m_nTable[0][0].nMoney =10;
	m_nTable[0][1].nIndex =239;
	m_nTable[0][1].nMoney =10;
	m_nTable[0][2].nIndex =239;
	m_nTable[0][2].nMoney =10;

	// 연어
	m_nTable[0][3].nIndex =240;
	m_nTable[0][3].nMoney =100;
	m_nTable[0][4].nIndex =240;
	m_nTable[0][4].nMoney =200;

	// 장어
	m_nTable[0][5].nIndex =241;
	m_nTable[0][5].nMoney =1000;
	m_nTable[0][6].nIndex =241;
	m_nTable[0][6].nMoney =1000;

	// 비약
	m_nTable[1][0].nIndex =446;
	m_nTable[1][0].nMoney =500;

	SetTexti( "count", 0);
}

void View_CookingList::UpdateData()
{
	HyperElement::CList* pCookList = (HyperElement::CList*) FindElement( "cook");
	if( pCookList) {
		pCookList->SetCurSel(0);
		if( m_byType == KGameSys::COOKING)
		{			
			pCookList->AddString( KMsg::Get( 322), TEXTCOLOR_GENERAL );
			pCookList->AddString( KMsg::Get( 323), TEXTCOLOR_GENERAL );
			pCookList->AddString( KMsg::Get( 324), TEXTCOLOR_GENERAL );
			pCookList->AddString( KMsg::Get( 325), TEXTCOLOR_GENERAL );
			pCookList->AddString( KMsg::Get( 326), TEXTCOLOR_GENERAL );
			pCookList->AddString( KMsg::Get( 327), TEXTCOLOR_GENERAL );
			pCookList->AddString( KMsg::Get( 328), TEXTCOLOR_GENERAL );
		}
		else if( m_byType == KGameSys::POTIONS)
		{				
			pCookList->AddString( KMsg::Get( 706), TEXTCOLOR_GENERAL );
		}
	}
	SetText( "count", "");

	InvalidateRect();
}

void View_CookingList::OnOK()
{
	HyperElement::CList* pCookList = (HyperElement::CList*) FindElement( "cook");
	int nCur = pCookList->GetCurSel();

	char buf[ MAX_PATH];
	GetText( "count", buf, MAX_PATH);
	int count = _tstoi( buf);

	count = min( 999, count);
	SetTexti( "count", count);

	if( nCur != -1 &&  count <= 999 && count > 0) {
		if( m_byType == KGameSys::COOKING)
		{
			if( KGameSys::ChkItem_Index( m_nTable[m_byType][nCur].nIndex, count) && (KMainCharInfo::m_nMoney >= count*m_nTable[m_byType][nCur].nMoney))
			{
                KSocket::WritePacketAutoCrc(C2S_COOKING, "bw", nCur, count);
			}
			else
			{
				KGameSys::AddInfoMessage( KMsg::Get(319), TEXTCOLOR_FAILED);
				return;
			}
		}
		else if( m_byType == KGameSys::POTIONS)
		{
			if( KGameSys::ChkItem_Index( m_nTable[m_byType][nCur].nIndex, count) && (KMainCharInfo::m_nMoney >= count*m_nTable[m_byType][nCur].nMoney))
			{
                KSocket::WritePacketAutoCrc(C2S_COOKING, "bw", 7, count);
			}
			else
			{
				KGameSys::AddInfoMessage( KMsg::Get(708), TEXTCOLOR_FAILED);
				return;
			}
		}

		KGameSys::BeginProductionbar( m_byType);

		Close();
	}
	else if( nCur == -1)
		KWindowCollector::MBox( 333, MB_OK);
	else if( count <= 0)
		KWindowCollector::MBox( 334, MB_OK);
}

void View_CookingList::OnLink( LPCSTR szName, lisp::var param)
{
	if( stricmp( szName,"ok") == 0) {
		OnOK();
	}else if( stricmp( szName, "close") == 0) {
		OnCancel();
	}
}

void View_CookingList::OnSetType( BYTE byType) 
{
	m_byType = byType;
	UpdateData();
}

void View_CookingList::OnMessage( int nType, CControl* pFrom) 
{
	if( nType == CM_EDIT_CHANGE) {			
		HyperElement::CEdit* pEdit = (HyperElement::CEdit*) FindElement( "count");
		if( pEdit)
		{	
			if( pFrom != &pEdit->m_editor)
				return;

			ValidateCount();			
		}
	}
}

void View_CookingList::ValidateCount()
{
	char buf[ MAX_PATH]={NULL,};

	GetText( "count", buf, MAX_PATH);
	int nNum = _tstoi( buf);
	nNum = max( 0 , min( nNum, 999));

	if( m_nCount != nNum)
	{
		m_nCount = nNum;
		SetTexti( "count", nNum);
	}
	InvalidateRect();
}

//--------------------------------------------------------------------------------------------------------------//
// View_Production_Bar
//--------------------------------------------------------------------------------------------------------------//
void View_Production_Bar::OnInit()
{
	KGameSys::MoveLock();
	SetCapture();
	Control::CContext::LockCapture();

	m_pProgressBar = (HyperElement::CProgressBar *)m_pRoot->FindElement("bar");
	m_pProgressBar->m_bar.SetProgress(0.f);
	m_pProgressBar->m_bar.m_nBrush = CProgress::ENCHANTIMG;	// 임시
	m_bStart = FALSE;
}

void View_Production_Bar::OnDelete()
{
	KGameSys::ReleaseMoveLock();
	ReleaseCapture();
	Control::CContext::UnlockCapture();
}

void View_Production_Bar::OnCancel()
{
	switch( m_byType)
	{
	case KGameSys::COOKING:
	case KGameSys::POTIONS:
		{
			if( !(KMainCharInfo::m_dwGState & CGS_COOKING)) {
				Close();
				return;
			}
		} return;


    case KGameSys::ITEMBOX:
		{
			int nPID = KBoxMonsterSystem::Get_BoxPID();
			if( nPID != -1)
			{
                KSocket::WritePacketAutoCrc(C2S_CANCELITEMMONSTER, "d", nPID);
			}
			else
				Close();

			HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "End");
			if( pButton) pButton->m_bDisabled = FALSE;
		} return;
		// sea 2006-01-09----------------------------------------------------------------------------------
		// 공성포 추가
	case KGameSys::SIEGEGUN:
		{
			int nPID = KSiegeGunSystem::Get_SiegeGunPID();
			if( nPID != -1)
			{
                KSocket::WritePacketAutoCrc(C2S_SIEGEGUN, "db", nPID, 2);
			}
			else
				Close();

			HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "End");
			if( pButton) pButton->m_bDisabled = FALSE;
		} return;
	case KGameSys::REMOVE_SIEGEGUN:
		{
			int nPID = KSiegeGunSystem::Get_SiegeGunPID();
			if( nPID != -1)
			{
                KSocket::WritePacketAutoCrc(C2S_SIEGEGUNSET, "db", nPID, 2);
			}
			else
				Close();

			HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "End");
			if( pButton) pButton->m_bDisabled = FALSE;
		} return;
	default:
		break;
	}

	if( KWindowCollector::CloseTop())
		return;

	if( NULL == KWindowCollector::Find( "optionmain")) {
		KWindowCollector::Load( "optionmain");
		return;
	}
}

void View_Production_Bar::OnLink( LPCTSTR szName, lisp::var var)
{
	if( stricmp( szName, "End") == 0)
	{
		switch( m_byType)
		{
		case KGameSys::COOKING:
		case KGameSys::POTIONS:
			{
                KSocket::WritePacketAutoCrc(C2S_QUESTJOB_END, "");
				Close();
			} break;
		case KGameSys::ITEMBOX:
			{
				int nPID = KBoxMonsterSystem::Get_BoxPID();
				if( nPID != -1)
				{
                    KSocket::WritePacketAutoCrc(C2S_CANCELITEMMONSTER, "d", nPID);
				}
				else
					Close();
			} break;



			// sea 2006-01-09----------------------------------------------------------------------------------
			// 공성포 추가
		case KGameSys::SIEGEGUN:
			{
				int nPID = KSiegeGunSystem::Get_SiegeGunPID();
				if( nPID != -1)
				{
                    KSocket::WritePacketAutoCrc(C2S_SIEGEGUN, "db", nPID, 2);
				}
				else
					Close();
			} break;
		case KGameSys::REMOVE_SIEGEGUN:
			{
				int nPID = KSiegeGunSystem::Get_SiegeGunPID();
				if( nPID != -1)
				{
                    KSocket::WritePacketAutoCrc(C2S_SIEGEGUNSET, "db", nPID, 2);
				}
				else
					Close();
			} break;
		case KGameSys::LUCKY_BAG:
			{
				Close();	
			}break;
		case KGameSys::LUCKY_POT:
			{
				Close();
			}break;

		}			
		HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "End");
		if( pButton) pButton->m_bDisabled = FALSE;
	}	
}

void View_Production_Bar::UpdateData()
{	
	m_nTime = GetTickCount();
	InvalidateRect();
}

void View_Production_Bar::OnPaint()
{
	if( m_bStart)
	{
		//	float fProgress = (float)((GetTickCount() - m_nTime)/1000);
		float fProgress = (float)(GetTickCount() - m_nTime);
		if( fProgress > m_fMaxProgress)
			fProgress = m_fMaxProgress;
		else if( fProgress < 0.0f)
		{
			fProgress = 0.0f;
			m_nTime = GetTickCount();
		}

		m_pProgressBar->m_bar.SetProgress( fProgress / m_fMaxProgress);		

		char buf[128]={0,};
		_snprintf( buf, 128, "%d%%", (int)( fProgress * ( 100.0f/m_fMaxProgress)));
		SetText( "Per", buf);

		if(m_byType ==  KGameSys::LUCKY_BAG)
		{
			int nRate = (int)( fProgress * ( 100.0f/m_fMaxProgress));

			if(nRate == 100)
			{
                KSocket::WritePacketAutoCrc(C2S_BOKJOOMUNY, "b", m_nTemp0);
				KGameSys::EndProductionbar();
			}
		}
		if(m_byType ==  KGameSys::LUCKY_POT)
		{
			int nRate = (int)( fProgress * ( 100.0f/m_fMaxProgress));			

			if(nRate == 100)
			{
                KSocket::WritePacketAutoCrc(C2S_DANJI, "b", m_nTemp0);
				KGameSys::EndProductionbar();
			}
		}

		if( m_byType == KGameSys::TOPRAYER)
		{
			POINT pos;
			pos.x = (LONG)( ( KWindowCollector::GetViewWidth() - (m_sizeWindow.cx))/2.0);		// quickslot창의 크기 빼기 
			pos.y = (LONG)( KWindowCollector::GetViewHeight() * 3 / 4 );
			OnMove( pos);

			HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "End");
			if( pButton) pButton->m_bShow = FALSE;
		}


		if ( m_byType == KGameSys::RESTORE_EXP )
		{
			int nRate = (int)( fProgress * ( 100.0f / m_fMaxProgress ) );
			if ( nRate == 100 )
			{
                KSocket::WritePacketAutoCrc(C2S_RESTORE_EXP, "b", 0);
				m_bStart = FALSE;
				KGameSys::EndProductionbar();

				// 레벨업 이펙트를 보여준다.
				g_fxEntityManager.AddFxToTarget( "effect_levelup", CGame_Character::m_Master->m_CharaterID );

				// 종료 버튼 초기화
				HyperElement::CButton* pButton = (HyperElement::CButton*)( FindElement( "End" ) );
				if ( pButton )
				{
					pButton->m_bDisabled = FALSE;
				}
			}
		}
	}
	else
	{
		m_pProgressBar->m_bar.SetProgress( 0.0f);
	}

	PaintWithDC();

	InvalidateRect();
}

void View_Production_Bar::UpdataProgress()
{
	m_bStart = TRUE;
	UpdateData();
}

void View_Production_Bar::OnSetType( BYTE byType) 
{
	m_byType = byType;

	switch( m_byType)
	{
	case KGameSys::COOKING:
		{
			m_fMaxProgress = 10000.0f;		// 10초 
			SetText( "title", KMsg::Get( 329));
		} break;
	case KGameSys::POTIONS:
		{
			m_fMaxProgress = 10000.0f;
			SetText( "title", KMsg::Get( 707));
		} break;
	case KGameSys::ITEMBOX:
		{
			m_fMaxProgress = 6000.0f;
			if( KBStateSystem::Chk_BState( CBS_LUCKYKEY))
				m_fMaxProgress = 2000.0f;

			SetText( "title", KMsg::Get( 983));
			m_bStart = TRUE;
            

			// 인터페이스의 KGameSys::MoveLock()으로 인해서
			// 기본 Motion으로 바뀌므로 자기자신은 여기서 ModelChange를 하자
			if( CGame_Character::m_Master)
				CGame_Character::m_Master->ModelChange( 9, 4);
		}break;
        // sea 2006-01-09----------------------------------------------------------------------------------
		// 공성포 추가
	case KGameSys::SIEGEGUN:
		{
			m_fMaxProgress = 30000.0f;				

			SetText( "title", KMsg::Get( 1202));
			m_bStart = TRUE;

			// 인터페이스의 KGameSys::MoveLock()으로 인해서
			// 기본 Motion으로 바뀌므로 자기자신은 여기서 ModelChange를 하자
			//				if( CGame_Character::m_Master)
			//					CGame_Character::m_Master->ModelChange( 9, 4);
		}break;
	case KGameSys::REMOVE_SIEGEGUN:
		{
			m_fMaxProgress = 30000.0f;				

			SetText( "title", KMsg::Get( 1203));
			m_bStart = TRUE;

			// 인터페이스의 KGameSys::MoveLock()으로 인해서
			// 기본 Motion으로 바뀌므로 자기자신은 여기서 ModelChange를 하자
			//				if( CGame_Character::m_Master)
			//					CGame_Character::m_Master->ModelChange( 9, 4);
		}break;
	case KGameSys::LUCKY_BAG:
		{
			m_fMaxProgress = 2000.0f;
			m_bStart = TRUE;
			SetText( "title", KMsg::Get( 1169));	//복주머니
            KSocket::WritePacketAutoCrc(C2S_BOKJOOMUNY, "b", 2);
		}
		break;
	case KGameSys::LUCKY_POT:
		{
			m_fMaxProgress = 2000.0f;				
			m_bStart = TRUE;
			SetText( "title", KMsg::Get( 1187));	//단지 확인 
            KSocket::WritePacketAutoCrc(C2S_DANJI, "b", 2);
		}
		break;
	case KGameSys::TOPRAYER:
		{
			m_fMaxProgress = 2000.0f;		// 2초 

			SetText( "title", KMsg::Get( 983));
			m_bStart = TRUE;

			HyperElement::CButton* pButton = ( HyperElement::CButton*) FindElement( "End");
			if( pButton) pButton->m_bDisabled = FALSE;
		}
		break;
	case KGameSys::RESTORE_EXP:
		{
			m_fMaxProgress = 2000.0f;		// 2초 

			SetText( "title", KMsg::Get( 875) );
			m_bStart = TRUE;

			SetText( "End", "......");
		}
		break;
	}
	UpdateData();
}

void View_Production_Bar::SetTime( BYTE byTime)
{		
	if(m_byType == KGameSys::LUCKY_BAG)
	{
		m_nTemp0 = (BOOL)byTime;
		if(byTime == 0)
			m_pProgressBar->m_bar.m_nBrush = CProgress::LUCKYBAG;	// 금 복주머니
		else
			m_pProgressBar->m_bar.m_nBrush = CProgress::SILVERLUCKYBAG;	// 은 복주머니
	}
	else if(m_byType == KGameSys::LUCKY_POT)
	{
		m_nTemp0 = (BOOL)byTime;
		if(byTime == 0)
			m_pProgressBar->m_bar.m_nBrush = CProgress::LUCKYBAG;	// 금 복주머니	똑같은 색이므로 같은 것을 썼음 금단지 
		else
			m_pProgressBar->m_bar.m_nBrush = CProgress::SILVERLUCKYBAG;	// 은 단지 
	}
	else if( m_byType == KGameSys::SIEGEGUN || m_byType == KGameSys::REMOVE_SIEGEGUN)
	{
		//		m_pProgressBar->m_bar.m_nBrush = CProgress::VIOLET;
		m_fMaxProgress = (float)byTime * 1000.0f;
	}
	else
		m_fMaxProgress = (float)byTime * 1000.0f;

	UpdateData();
}

//--------------------------------------------------------------------------------------------------------------//
// View_Skill
//--------------------------------------------------------------------------------------------------------------//
void View_Skill::OnInit()
{ 
	HyperElement::CPosition* p0 = (HyperElement::CPosition*) FindElement( "pos0");
	HyperElement::CPosition* p1 = (HyperElement::CPosition*) FindElement( "pos1");
	HyperElement::CPosition* p2 = (HyperElement::CPosition*) FindElement( "pos2");

	if( !p0 || !p1 || !p2)
		return;

    const int interval = LAYOUT_ICON_SIZE + BORDER;

	int nFrameWidth = interval * SLOTX + KControlDecorator::GetScrollWidth() + BORDER;
	int nFrameHeight = interval * PAGE  + BORDER;

	m_BaldongFrame.m_nCellHeight	= interval;
	m_BaldongFrame.m_nPage			= interval * PAGE;
	m_BaldongFrame.m_nFull			= interval * SLOTY;

	m_JukyongFrame.m_nCellHeight	= interval;
	m_JukyongFrame.m_nPage			= interval * PAGE;
	m_JukyongFrame.m_nFull			= interval * SLOTY;

	m_HangdongFrame.m_nCellHeight	= interval;
	m_HangdongFrame.m_nPage			= interval * PAGE;
	m_HangdongFrame.m_nFull			= interval * SLOTY;

    // 탭 생성
    m_tab.Create( this, m_ptWindow.x, m_ptWindow.y + 10, nFrameWidth, nFrameHeight);
    m_tab.AddPage( &m_BaldongFrame, KMsg::Get( 391));
    m_tab.AddPage( &m_JukyongFrame, KMsg::Get( 392));
    m_tab.AddPage( &m_HangdongFrame, KMsg::Get( 393));


    // 발동, 적용, 행동 슬롯들을 생성한다.
	int x, y;
	for( x = 0; x < SLOTX; ++x)
	{
		for( y = 0 ; y < SLOTY; ++y)
		{
			m_vBaldong[ y * SLOTX + x].Create( &m_BaldongFrame,
				                                BORDER + m_BaldongFrame.m_ptWindow.x + interval * x,
				                                BORDER + m_BaldongFrame.m_ptWindow.y + interval * y,
                                                CSlot::SKILL_BALDONG, y * SLOTX + x
                                                );

			m_vJukyong[ y * SLOTX + x].Create( &m_JukyongFrame,
				                                BORDER + m_JukyongFrame.m_ptWindow.x + interval * x,
				                                BORDER + m_JukyongFrame.m_ptWindow.y + interval * y,
                                                CSlot::SKILL_JUKYONG, y * SLOTX + x
                                                );

			m_vHangdong[ y * SLOTX + x].Create( &m_HangdongFrame,
				                                BORDER + m_HangdongFrame.m_ptWindow.x + interval * x,
				                                BORDER + m_HangdongFrame.m_ptWindow.y + interval * y,
                                                CSlot::SKILL_HANGDONG, y * SLOTX + x
                                                );
		}
	}

    // 초기 텝 페이지 설정
	m_tab.SelectPage( 0);

    // 스킬 업데이트
	UpdateData(); 
}


void View_Skill::UpdateData() 
{
	for( int i = 0 ; i < SLOTX * SLOTY; ++i) {
		m_vBaldong[ i].ClearMacro();
		m_vJukyong[ i].ClearMacro();
		m_vHangdong[ i].ClearMacro();
	}

	ClearIt();

	SetHangdongMacro( KMacro::CMacroBase::MT_SYSTEM, 7);
	SetHangdongMacro( KMacro::CMacroBase::MT_SYSTEM, 8);
	SetHangdongMacro( KMacro::CMacroBase::MT_SYSTEM, 10);
	if( KGameSystemChk::ChkSystemKey( KGameSystemChk::STALL))
		SetHangdongMacro( KMacro::CMacroBase::MT_SYSTEM, 11);

	if( KGameSystemChk::ChkSystemKey( KGameSystemChk::GUILD))
		SetHangdongMacro( KMacro::CMacroBase::MT_SYSTEM, 12);

	if( KGameSystemChk::ChkSystemKey( KGameSystemChk::TRANSFORM))
		SetHangdongMacro( KMacro::CMacroBase::MT_SYSTEM, 13);

	if( KGameSystemChk::ChkSystemKey( KGameSystemChk::MASTER))
		SetHangdongMacro( KMacro::CMacroBase::MT_SYSTEM, 18);

	if( KGameSystemChk::ChkSystemKey( KGameSystemChk::FRIEND))
		SetHangdongMacro( KMacro::CMacroBase::MT_SYSTEM, 20);

	SetHangdongMacro( KMacro::CMacroBase::MT_SYSTEM, 21);
	if (!KGameSys::ChkCountryCode(KGameSys::CHI))
	{
		for( int i =22; i < 22+20; i++)
		{		// 행동에 애니메이션을 추가한다.	sea 20051026
			if(i == 25)
			{
				if( KMainCharInfo::m_byJob != 0)
					SetHangdongMacro( KMacro::CMacroBase::MT_SYSTEM, 42);
				else
					SetHangdongMacro( KMacro::CMacroBase::MT_SYSTEM, i);
			}
			else
				SetHangdongMacro( KMacro::CMacroBase::MT_SYSTEM, i);
		}
	}

	KMacro::CJobSystem* pJobSys = KMacro::CJobSystem::Find( KMainCharInfo::m_byJob);
	if( pJobSys)
	{
		// 몇몇 스킬은 확장되는 스킬이므로 확장전 스킬 그림은 안 보여줘도 된다.
		for(KMainCharInfo::t_skillinfo::iterator it = KMainCharInfo::m_vSkillInfo.begin(); it != KMainCharInfo::m_vSkillInfo.end(); ++it)
		{				
			DWORD dwIndex = pJobSys->GetSkillIndex( (*it).byIndex);
			int level = KMainCharInfo::LearnSkillLevel( dwIndex);
			KMacro::CSkill* pSkill = KMacro::FindSkill( dwIndex);
			if( pSkill)
			{
				BYTE byLevel;
				for( i=0; i<MAXSKILLLEVEL; i++)
				{								
					byLevel = pSkill->m_byLevelLimit[i];
					if( byLevel <= KMainCharInfo::m_byLevel && byLevel != 0)
					{
						if( pSkill->m_byLastLevel[i] >= level)
						{	
							pSkill->SetIcon( i);
							break;
						}
					}								
				}

				if( pSkill->m_nType == KMacro::CSkill::ST_PASSIVE)					
					SetJukyongMacro( KMacro::CMacroBase::MT_SKILL, dwIndex);					
				else					
					SetBaldongMacro( KMacro::CMacroBase::MT_SKILL, dwIndex);					
			}
		}
	}

	SetTexti( "skillpoint", KMainCharInfo::m_wSupoint);
	InvalidateRect();
}

void View_Skill::CreateSlots( POINT pt, CControlEx::CSlot vSlot[], int nKind)
{
	int nWidth = 6;
	int nOffsetX = pt.x;
	int nOffsetY = pt.y;
}

void View_Skill::SetBaldongMacro( BYTE byClass, DWORD dwIndex)
{
	if( m_nBaldong >= SLOTX * SLOTY)
		return;
	m_vBaldong[ m_nBaldong++].SetMacro( byClass, dwIndex);
}

void View_Skill::SetJukyongMacro( BYTE byClass, DWORD dwIndex)
{
	if( m_nJukyong >= SLOTX * SLOTY)
		return;
	m_vJukyong[ m_nJukyong++].SetMacro( byClass, dwIndex);
}

void View_Skill::SetHangdongMacro( BYTE byClass, DWORD dwIndex)
{
	if( m_nHangdong >= SLOTX * SLOTY)
		return;
	m_vHangdong[ m_nHangdong++].SetMacro( byClass, dwIndex);
}

void View_Skill::ClearIt()
{
	m_nBaldong = 0;
	m_nJukyong = 0;
	m_nHangdong = 0;
}

//--------------------------------------------------------------------------------------------------------------//
// View_Transform
//--------------------------------------------------------------------------------------------------------------//
void View_Transform::OnInit() 
{ 
	const int interval = LAYOUT_ICON_SIZE + BORDER;
	int nFrameWidth = interval * SLOTX + KControlDecorator::GetScrollWidth() + BORDER;
	int nFrameHeight = interval * BORDER;

	int x, y;
	for( x = 0; x < SLOTX; ++x)
	{
		for( y = 0 ; y < SLOTY; ++y)
		{
			m_vSkill[ y * SLOTX + x].Create( 
				this,
				BORDER + m_ptWindow.x + interval * x,
				BORDER + m_ptWindow.y + interval * y +49,
				CSlot::SKILL_BALDONG, y * SLOTX + x);
		}
	}
	m_vTransform[ 0].Create( this,
		BORDER + m_ptWindow.x +1,
		BORDER + m_ptWindow.y+4,
		CSlot::SKILL_BALDONG, 0);

	m_vTransform[ 1].Create( this,
		BORDER + m_ptWindow.x + interval +18,
		BORDER + m_ptWindow.y+4,
		CSlot::SKILL_BALDONG, 1);

	m_vTransform[ 2].Create( this,
		BORDER + m_ptWindow.x + interval*2 +35,
		BORDER + m_ptWindow.y+4,
		CSlot::SKILL_BALDONG, 2);

	UpdateData(); 
}

void View_Transform::UpdateData() 
{
	for( int i = 0 ; i < SLOTX * SLOTY; ++i) {
		m_vSkill[ i].ClearMacro();
	}

	ClearIt();

	m_vTransform[0].ClearMacro();
	m_vTransform[1].ClearMacro();
	m_vTransform[2].ClearMacro();

	m_vTransform[0].SetMacro( KMacro::CMacroBase::MT_SKILL, 100);
	m_vTransform[1].SetMacro( KMacro::CMacroBase::MT_SKILL, 101);
	m_vTransform[2].SetMacro( KMacro::CMacroBase::MT_SKILL, 102);
	// 변신해야지만 변신후 사용할 수 있는 기술이 보인다
	if( KMainCharInfo::m_dwGState & CGS_ONTRANSFORM)
	{
		for( int nSkill = 64; nSkill< MAX_SKILL+64; nSkill++)
        {
			KMacro::CSkill* pSkill = KMacro::FindShinsuSkill( CGame_Character::m_Master->m_metamoType, nSkill);	

			if( pSkill)
			{
				if( (pSkill->m_byJobLimit-100) == CGame_Character::m_Master->m_metamoType && pSkill->m_byGradeLimit <= CGame_Character::m_Master->m_metamoLevel)
				{
					KMacro::CJobSystem* pShinsuJobSys = KMacro::CJobSystem::Find( pSkill->m_byJobLimit);
					if( pShinsuJobSys)
					{
						DWORD dwLimit = pSkill->m_byJobLimit;
						DWORD dwIndex =  ( dwLimit << 16) | nSkill;
						SetSkillMacro( KMacro::CMacroBase::MT_SKILL, dwIndex);
					}
				}
			}
		}
	}


	InvalidateRect();
}


void View_Transform::CreateSlots( POINT pt, CControlEx::CSlot vSlot[], int nKind) 
{
	int nWidth = 6;
	int nOffsetX = pt.x;
	int nOffsetY = pt.y;
}

void View_Transform::SetSkillMacro( BYTE byClass, DWORD dwIndex)
{
	if( m_nSkill >= SLOTX * SLOTY)
		return;
	m_vSkill[ m_nSkill++].SetMacro( byClass, dwIndex);
}

void View_Transform::ClearIt() 
{
	m_nSkill = 0;
}

//--------------------------------------------------------------------------------------------------------------//
// View_ChangeFace
//--------------------------------------------------------------------------------------------------------------//
void View_ChangeFace::OnInit()
{	
	KGameSys::MoveLock();
	SetCapture();
	Control::CContext::LockCapture();

	SetCharInfo( CGame_Character::m_Master);

	CGame_Character::Set_RenderFlag( CGame_Character::RENDERFLAG_ALL);
}

void View_ChangeFace::OnLink( LPCSTR szName, lisp::var param)
{
	BOOL bChange=FALSE;
	if (stricmp(szName, "ok") == 0) {

		if( m_vShape[ 0] == m_vShape_Save[ 0] && m_vShape[ 1] == m_vShape_Save[ 1])
		{
			KWindowCollector::MBox( 1071, MB_OK);
			Close();
			return;
		}

		KWindowCollector::MBox( 1078, MB_YESNO, KWindowCollector::ACTION_CHANGEFACE, m_vShape[ 0], m_vShape[ 1]);
	}
	else if( stricmp( szName, "cancel") == 0) {	
		Close();
	}
	else if( stricmp( szName, "plus_a") == 0){
		if( m_vShape[ 0] < MAX_SHAPE)	m_vShape[ 0]++;
		else							m_vShape[ 0] = 1;
		bChange = TRUE;
	}
	else if( stricmp( szName, "minus_a") == 0){			
		if( m_vShape[ 0] > 1)			m_vShape[ 0]--;
		else							m_vShape[ 0] = MAX_SHAPE;
		bChange = TRUE;
	}
	else if( stricmp( szName, "plus_b") == 0){
		if( m_vShape[ 1] < MAX_SHAPE)	m_vShape[ 1]++;
		else							m_vShape[ 1] = 1;
		bChange = TRUE;
	}
	else if( stricmp( szName, "minus_b") == 0){			
		if( m_vShape[ 1] > 1)			m_vShape[ 1]--;
		else							m_vShape[ 1] = MAX_SHAPE;
		bChange = TRUE;
	}

	if( bChange)
	{			
		if( m_pUser) {
			CGameUser* pUser = (CGameUser*) m_pUser;
			if( pUser) {
				pUser->m_ClothesItem[ 4] = m_vShape[ 0]; // face
				pUser->m_ClothesItem[ 5] = m_vShape[ 1]; // helmet
				pUser->OnChangedPart();
			}
		}
		SetTexti( "face", m_vShape[ 0]);
		SetTexti( "hair", m_vShape[ 1]);

		InvalidateRect();
	}
}

void View_ChangeFace::OnCancel()
{		
}

void View_ChangeFace::EndChangeFace()
{	
	Close();
}

void View_ChangeFace::OnDelete()
{
	if( m_pUser) {
		CGameUser* pUser = (CGameUser*) m_pUser;
		if( pUser) {
			pUser->m_ClothesItem[ 4] = m_vShape_Save[ 0]; // face
			pUser->m_ClothesItem[ 5] = m_vShape_Save[ 1]; // helmet
			pUser->OnChangedPart();				
			OnOffHelmet( TRUE);
		}
	}

	KGameSys::ReleaseMoveLock();

	ReleaseCapture();
	Control::CContext::UnlockCapture();

	KCamera::SetCameraState( KCamera::CAMERA_FOLLOW_PLAYER, m_nPID);	

	CGame_Character::Set_RenderFlag( CGame_Character::RENDERFLAG_NONE);
}

void View_ChangeFace::SetCharInfo( CGameTarget* pTarget)
{	
	if( pTarget)
	{
		m_pUser = pTarget;
		m_nPID = pTarget->m_CharaterID;
		m_nHelmet = -1;
		m_vShape_Save[ 0] = m_vShape[ 0] = ((CGameUser*)pTarget)->m_byFace;
		m_vShape_Save[ 1] = m_vShape[ 1] = ((CGameUser*)pTarget)->m_byHair;
		SetTexti( "face", m_vShape[ 0]);
		SetTexti( "hair", m_vShape[ 1]);
		OnOffHelmet( FALSE);

		KCamera::SetCameraState( KCamera::CAMERA_CHANGEFACE_VIEW_FACE, m_nPID);
		KCamera::SetCameraAnimation( 0);

		InvalidateRect();
	}
}

void View_ChangeFace::OnOffHelmet( BOOL bOn)
{
	if( bOn)
	{
		if( m_nHelmet != -1)
		{			
			for( unsigned int i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
			{						
				CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
				KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
				if( !pItemDB)
					continue;

				if( r.IsWearItem() && pItemDB)
				{				
					if( pItemDB->m_nSmallClass == ISC_HELMET)
					{
						if( m_nHelmet == r.nIID)
							pItemDB->WearItem( (CGameUser*)CGame_Character::m_Master, 1);

						break;
					}
				}
			}
		}
	}
	else
	{
		for( unsigned int i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
		{						
			CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
			KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
			if( !pItemDB)
				continue;

			if( r.IsWearItem() && pItemDB)
			{				
				if( pItemDB->m_nSmallClass == ISC_HELMET)
				{
					m_nHelmet = r.nIID;
					pItemDB->WearItem( (CGameUser*)CGame_Character::m_Master, 0);

					break;
				}
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------------------//
// View_Limit18Warning
//--------------------------------------------------------------------------------------------------------------//
void View_Limit18Warning::OnInit()
{
	if( KGameSys::GetClientCountryCode() != 1)
	{
		Close();
		return;
	}

	POINT pos;
	pos.x = KWindowCollector::GetViewWidth()/2 - m_sizeWindow.cx/2;
	pos.y = KWindowCollector::GetViewHeight() - 90;
	OnMove( pos);

	InvalidateRect();
}

//--------------------------------------------------------------------------------------------------------------//
// View_BillingInfo
//--------------------------------------------------------------------------------------------------------------//
void View_BillingInfo::OnInit()
{
	POINT pos;
	pos.x = KWindowCollector::GetViewWidth() - (m_sizeWindow.cx+10);
	pos.y = 10;
	OnMove( pos);

	// 남은시간
	switch( KMyBillingInfo::m_byType)
	{
	case LT_FLATRATE:
		SetText( "msg", KMsg::Make( 612, KMsg::Get( 1107), KMyBillingInfo::m_nDay, KMyBillingInfo::m_nHour,	KMyBillingInfo::m_nMin).c_str());
		break;
	case LT_PRORATE:
		SetText( "msg", KMsg::Make( 612, KMsg::Get( 1108), KMyBillingInfo::m_nDay, KMyBillingInfo::m_nHour,	KMyBillingInfo::m_nMin).c_str());
		break;
	}

	InvalidateRect();
}

//***********************************************************************************************//
// - 2006-02-17 ----------------------------------------------------------------------------
// sea 
// 세부 사항 : 은아가 초보자 가이드 테스트 중 
// 주의점 : 위의 View_Beginner_GuideLine 를 좀더 효과적으로 수정하기 위한것 지우지 말자 위에것두 
//***********************************************************************************************//

void View_GuideBook::OnInit()
{
	// 2006-03-16 창의 위치 조절 하는 부분 수정 
	POINT pos;
	m_pGuideList = NULL;

	pos.x = KWindowCollector::GetViewWidth() - (m_sizeWindow.cx) - 50;		// quickslot창의 크기 빼기 
	pos.y = KWindowCollector::GetViewHeight()- (m_sizeWindow.cy);

	OnMove( pos);

	if( KMainCharInfo::m_byLevel < LEVEL_MIN || KMainCharInfo::m_byLevel > LEVEL_MAX)	 //레벨 20 까지만 띄운다. 
		Close();
	else
	{			
		guide_level	= KMainCharInfo::m_byLevel;
		m_nPageCount = 0;

		m_guidetab.Create(this, m_ptWindow.x, m_ptWindow.y + 30, FRAME_WIDTH, FRAME_HEIGHT );

		m_pGuideList = (HyperElement::CList*)( FindElement( "guide_list") );
		m_nBeforePage = -1;		// 초기에는 -1 해서 페이지가 0이 되어도 그릴수 있게 

		CreateTab();
		if (m_nPageCount == 0)
		{
			Close();
			return;
		}

		UpdateData();
	}
}

void View_GuideBook::CreateTab()
{
	char szlistname[ MAX_PATH];	
	unsigned  int m_nGuideline;

	if(m_nBeforePage != -1 )
	{
		m_guidetab.DeletePage();

		m_guidetab.Create(this, m_ptWindow.x, m_ptWindow.y + 30, FRAME_WIDTH, FRAME_HEIGHT );
	}
	if( !CGuideBook::BuildGuideBook( guide_level))		// 가이드 레벨로 데이타 받아 오기 
		return;	


	for( int i =0; i < 4; i++)
	{	
		wsprintf(szlistname, "[%02d]",  i);
		for( m_nGuideline = 0; m_nGuideline < CGuideBook::m_vSection.size(); m_nGuideline++)
		{
			if(strncmp( CGuideBook::m_vSection[ m_nGuideline].m_strLine.c_str(), szlistname,4) == 0)			// 꺽쇠가 있는것은 하늘색
			{
				switch(i)
				{
				case 0:
					m_guidetab.AddPage( &m_SystemFrame, KMsg::Get( 1227) );
					wsprintf(szlistname, "[%02d]",  ++i);
					m_nPageCount= i;
					break;
				case 1:					
					m_guidetab.AddPage( &m_MonsterFrame, KMsg::Get( 1230) );						
					wsprintf(szlistname, "[%02d]",  ++i);
					m_nPageCount= i;
					break;
				case 2:
					m_guidetab.AddPage( &m_QuestFrame, KMsg::Get( 1228) );					
					wsprintf(szlistname, "[%02d]",  ++i);
					m_nPageCount= i;
					break;
				case 3:
					m_guidetab.AddPage( &m_orderFrame, KMsg::Get( 1229) );
					m_nPageCount= ++i;
					break;
				}
			}
		}
	}

	m_guidetab.SelectPage( 0);
}
void View_GuideBook::OnSetType(BYTE byType)
{
	if( KMainCharInfo::m_byLevel > LEVEL_MAX)
		guide_level = LEVEL_MAX;
	else 
		guide_level = KMainCharInfo::m_byLevel;		// 현재 캐릭터의 레벨을 받는다. 
}
void View_GuideBook::OnDelete()
{
	CGuideBook::m_vSection.clear();

	Close();		
}

void View_GuideBook::UpdateData()
{	
	SetTexti( "guide_level" , guide_level);					// 가이드의 레벨
	SetTexti( "user_level", KMainCharInfo::m_byLevel);		// 캐릭터의 레벨 

	HyperElement::CButton* pButton1 = NULL;	
	HyperElement::CButton* pButton2 = NULL;	
	pButton1 = ( HyperElement::CButton*) FindElement( "before");

	if(pButton1)
	{
		if( guide_level == 1)	// 레벨이 1 이면 이전 버튼이 없어야 한다. 
			pButton1->m_bShow = FALSE;
		else 
			pButton1->m_bShow = TRUE;
	}

	pButton2 = ( HyperElement::CButton*) FindElement( "next");

	if(pButton2)
	{
		if( guide_level >= KMainCharInfo::m_byLevel || guide_level >= 20 )	// 레벨이 1 이면 이전 버튼이 없어야 한다. 
			pButton2->m_bShow = FALSE;
		else 
			pButton2->m_bShow = TRUE;
	}

	InvalidateRect();
}

void View_GuideBook::OnLink( LPCSTR szName, lisp::var param)
{
	if( stricmp( szName, "before") == 0)
	{		
		guide_level--;	

		if(guide_level < LEVEL_MIN)
			guide_level = LEVEL_MIN;

		CreateTab();
		m_nBeforePage = -1;
		UpdateData();
		m_guidetab.SelectPage( 0);		
	}
	else if( stricmp( szName, "next") == 0)
	{		
		guide_level++;	

		if( guide_level > KMainCharInfo::m_byLevel)
			guide_level = KMainCharInfo::m_byLevel;

		CreateTab();
		m_nBeforePage = -1;
		UpdateData();
		m_guidetab.SelectPage( 0);		
	}
	else if( stricmp( szName, "close") == 0)
	{
		Close();
	}
	else
		KHyperView::OnLink( szName, param);		
}		

void View_GuideBook::OnPaint()
{
	LoadData();

	PaintWithDC();
}

void View_GuideBook::LoadData()
{
	unsigned int m_nGuideline = 0;
	char szlistname[ MAX_PATH];	
	BOOL bAdd = FALSE;

	int nPage = m_guidetab.GetPage();

	if( nPage == m_nBeforePage)
		return;
	else 
	{
		m_nBeforePage = nPage;
	}

	if( !CGuideBook::BuildGuideBook( guide_level))		// 가이드 레벨로 데이타 받아 오기 
		return;	

	wsprintf(szlistname, "[%02d]",  nPage);
	if ( m_pGuideList != NULL )
	{
		m_pGuideList->AllClear();			// 리스트 클리어 
	}

	for( m_nGuideline = 0; m_nGuideline < CGuideBook::m_vSection.size(); m_nGuideline++)
	{			
		if(strncmp( CGuideBook::m_vSection[ m_nGuideline].m_strLine.c_str(), szlistname,4) == 0)			// 꺽쇠가 있는것은 하늘색
		{
			bAdd = TRUE;
		}
		else if(strncmp( CGuideBook::m_vSection[ m_nGuideline].m_strLine.c_str(), "[",1) == 0)			// 꺽쇠가 있는것은 하늘색
			bAdd = FALSE;
		else if( bAdd )
		{
			if( (strncmp( CGuideBook::m_vSection[ m_nGuideline].m_strLine.c_str(), "*",1) == 0)	
				|| (strncmp( CGuideBook::m_vSection[ m_nGuideline].m_strLine.c_str(), "/",1) == 0))		// '*', '/' 표가 없는 것은 노란색 
				m_pGuideList->AddString( CGuideBook::m_vSection[ m_nGuideline].m_strLine.c_str(), TEXTCOLOR_GENERAL);		
			else 
				m_pGuideList->AddString( CGuideBook::m_vSection[ m_nGuideline].m_strLine.c_str(), TEXTCOLOR_YELLOW);				
		}
	}	
	UpdateData();

}

//***********************************************************************************************//
// - 2006_03_21 View_CookUpBoard----------------------------------------------------------------------------
// sea 
// 세부 사항 : cub.txt 스크립트 이용 
// 주의점 : 요리 비약 통합 제작 시스템 4월 5일 업데이트  
//***********************************************************************************************//

void View_CookUpBoard::OnInit()
{
	KGameSys::MoveLock();
	//SetCapture();
	//Control::CContext::LockCapture();

	m_byType = KGameSys::COOKING;		// 처음은 요리로 설정 
	//	m_byType = KGameSys::POTIONS;		// 처음은 요리로 설정 

	if( (KMainCharInfo::m_dwGState & CGS_ONPK) || (KMainCharInfo::m_dwGState & CGS_ONPVP))
	{
		KGameSys::AddInfoMessage( KMsg::Get(PVPERROR_MSG), TEXTCOLOR_INFOMSG);
		OnCancel();
	}	// 대결이나 자객 모드일때는 할수없게 하기 

	pCookList = (HyperElement::CList*) FindElement( "list_cook");
	pCookCountList = (HyperElement::CList*) FindElement( "list_count");
	pItemList = (HyperElement::CList*) FindElement( "list_item");
	pItemCountList = (HyperElement::CList*) FindElement( "list_remain");	
	pMsgList = (HyperElement::CList*) FindElement( "list_msg");

	Setting_Data();
	Setting_Table();
	Display_Table(TRUE);
	UpdateData();
}


void View_CookUpBoard::OnDelete()
{

	KHyperView* pView = (KHyperView* )KWindowCollector::Find("selcountnormal2") ;
	if( pView)	
	{			// 숫자 계산 차이 열려 있을때 닫기 	
		KWindowCollector::CloseReservation("selcountnormal2");
	}

	KGameSys::ReleaseMoveLock();
	/*ReleaseCapture();
	Control::CContext::UnlockCapture();*/
}
void View_CookUpBoard::OnSetType( BYTE byType) 
{
	m_byType = byType;	
	Setting_Table();
	Display_Table(TRUE);
	UpdateData();		// 업데이트 하기 
}

void View_CookUpBoard::OnSetCount(int ncount)
{		// 계산기로 부터 받은 데이타를 전송 
	KMacro::CItem* pItem ;

	pCookList->SetCurSel(-1);
	pCookCountList->SetCurSel(-1);

	if( ncount == -1 )
		return ;


	// 메세지 창에 메세지 출력
	pItem = KMacro::FindItem( t_CookList.nMadeItemIndex[m_nSelCount]);
	pMsgList->AddString( KMsg::Make(PRODUCTION_MSG,  KMsg::Get(KMsg::T_ITEMNAME, pItem->m_nName), ncount).c_str(), TEXTCOLOR_GENERAL );

	t_CookCount.nCount[m_nSelCount] = ncount;
	Revision_Count(m_nSelCount, ncount, TRUE);
	if( !( m_byType == KGameSys::POTIONS && t_CookList.nProduction_Cost[m_nSelCount] == 1))	
	{
		m_nNeedMoney = 0;
		for( int i =0; i< t_CookCount.nListMax; i++)
		{
			m_nNeedMoney += t_CookCount.nCount[i] * t_CookList.nProduction_Cost[i];
		}
		//		m_nNeedMoney += ncount* t_CookList.nProduction_Cost[m_nSelCount];
	}

	UpdateData();

}



void View_CookUpBoard::OnMessage( int nType, CControl* pFrom) 
{

	if( nType == CM_LIST_SELCHANGE)		
	{	// list선택했을 경우
		Selchange_ListControl(nType, pFrom);
	}
}


void View_CookUpBoard::OnLink( LPCSTR szName, lisp::var param)
{	
	if( stricmp ( szName, "apply") == 0)
	{
		Apply_Cooking();
	}
	else if( stricmp ( szName, "reset") == 0)
	{
		Reset_Data();
	}
	else if( stricmp ( szName, "close") == 0)
	{
		OnCancel();
	}
	else 
		OnCancel();
}



void View_CookUpBoard::UpdateData()
{
	SetTexti("need", m_nNeedMoney);								// 필요 자모전 
	SetTexti("money", m_nMoney);				// 현재 자모전

	if( m_byType == KGameSys::COOKING )
		SetText("title", KMsg::Get(329));		// sea 2006-03-23 요리 
	else
		SetText("title", KMsg::Get(707));		// sea 2006-03-23 비약 제조 
	Display_Table(FALSE);	
}


void View_CookUpBoard::Setting_Data()
{
	m_nMoney = GetCountOfItemIndex(MONEY_INDEX);
	m_nNeedMoney = 0;	// 제작에 필요한 자모전
}

void View_CookUpBoard::Setting_Table()
{// 리스트에 각각의 값을 넣어주기 

	int nlist, i ;

	// 각각의 리스트에 최대값 넣어주기 
	if( m_byType == KGameSys::COOKING )
	{
		t_CookList.nListMax = CATALOG_COOK;
		t_CookCount.nListMax = CATALOG_COOK;
		t_ItemList.nListMax = ITEMLIST_COOK;		
	}
	else if( m_byType == KGameSys::POTIONS )
	{
		t_CookList.nListMax = CATALOG_POTIONS;
		t_CookCount.nListMax = CATALOG_POTIONS;
		t_ItemList.nListMax = ITEMLIST_POTIONS;		
	}


	// 제조 목록 리스트 
	for( nlist = 0; nlist < t_CookList.nListMax; nlist++ )
	{
		t_CookList.nSelCount[nlist] = nlist;

		if( m_byType == KGameSys::COOKING )		// 요리 
		{
			t_CookList.nList_CatalogMsg[nlist] = nlist + COOK_CATALOGMSG;	
			t_CookList.nMadeItemIndex[nlist] = nlist + COOK_MADEINDEX;			
		}
		else	// if( m_byType == KGameSys::POTIONS ) // 비약 제조 
		{
			t_CookList.nList_CatalogMsg[nlist] = nlist + POTIONS_MSG;	
			if(nlist < 3)
				t_CookList.nMadeItemIndex[nlist] = BLOODFISH;		//혈액으로 녹인 도미 
			else			
				t_CookList.nMadeItemIndex[nlist] = SPEEDMEDICINE;		// 속도의 비약 
		}		
	}

	// 재료 목록 리스트 
	for( i = 0; i < t_CookCount.nListMax; i++ )
	{
		if( m_byType == KGameSys::COOKING )		// 요리 
		{
			switch(i) {
			case 0:		// 고등어		
			case 1:
			case 2:
				{
					t_CookCount.nIndex[i] =MACKEREL;
					t_CookList.nProduction_Cost[i] = COST_COOK1;
				}
				break;
			case 3:		// 연어
			case 4:
				{
					t_CookCount.nIndex[i] =SALMON;
					if(i == 3)
						t_CookList.nProduction_Cost[i] = COST_COOK2;
					else 
						t_CookList.nProduction_Cost[i] = COST_COOK3;
				}
				break;
			case 5:		// 장어
			case 6:
				{
					t_CookCount.nIndex[i] =EEL;
					t_CookList.nProduction_Cost[i] = COST_COOK4;
				}
				break;
			}
		}
		else 
		{
			if( i ==2 || i== 3 )
				t_CookCount.nIndex[i] = BLOODFISH;		// 혈액을 녹인 도미가 필요함 			
			else 
				t_CookCount.nIndex[i] = SPEEDMEDICINE;		//나머지 재료들 

			if( i < 2 )
				t_CookList.nProduction_Cost[i] = 1;
			else 
				t_CookList.nProduction_Cost[i] = COST_POTIONS;
		}
		t_CookCount.nCount[i] = 0;		// 현재는 만들려는 갯수가 없으므로 
	}


	// 아이템 목록 리스트 
	for( nlist =0; nlist < t_ItemList.nListMax; nlist++ )
	{
		if(m_byType == KGameSys::COOKING)
			t_ItemList.nIndex[nlist] = MACKEREL + nlist;
		else 
			t_ItemList.nIndex[nlist] = DEMONS_BLOOD + nlist;

		t_ItemList.nCount[nlist] = GetCountOfItemIndex(t_ItemList.nIndex[nlist]);
	}
	if(m_byType == KGameSys::COOKING)
		t_ItemList.nCount[3] = 0;
}

void View_CookUpBoard::Reset_Data()
{
	int nlist, i ;

	pMsgList->AllClear();

	Setting_Data();

	KHyperView* pView = (KHyperView* )KWindowCollector::Find("selcountnormal2") ;
	if( pView)	
	{			// 숫자 계산 차이 열려 있을때 닫기 	
		KWindowCollector::CloseReservation("selcountnormal2");
	}

	// 재료 목록 리스트 
	for( i = 0; i < t_CookCount.nListMax; i++ )
		t_CookCount.nCount[i] = 0;		// 현재는 만들려는 갯수가 없으므로 


	// 아이템 목록 리스트 
	for( nlist =0; nlist < t_ItemList.nListMax; nlist++ )
		t_ItemList.nCount[nlist] = GetCountOfItemIndex(t_ItemList.nIndex[nlist]);
	UpdateData();
}


void View_CookUpBoard::Display_Table(BOOL bDis)
{
	int i, k;
	KMacro::CItem* pItem ;

	if( bDis )	// 모든 리스트의 목록을 다시 디스 플레이한다. 
	{
		pCookList->AllClear();
		pItemList->AllClear();
		for( i =0; i < t_CookList.nListMax; i++)
			pCookList->AddString( KMsg::Get(t_CookList.nList_CatalogMsg[i]), TEXTCOLOR_GENERAL );
		for( k =0; k < t_ItemList.nListMax; k++)
		{
			pItem = KMacro::FindItem( t_ItemList.nIndex[k]);
			pItemList->AddString( KMsg::Make( KMsg::Get(KMsg::T_ITEMNAME, pItem->m_nName)).c_str(), TEXTCOLOR_GENERAL );
		}
	}

	pCookCountList->AllClear();
	pItemCountList->AllClear();
	pMsgList->SetCurSel(-1);

	for( i =0; i < t_CookCount.nListMax; i++)
	{
		if( m_byType == KGameSys::POTIONS && i%2 == 0)
			pCookCountList->AddString(" ", TEXTCOLOR_GENERAL);	
		else 
			pCookCountList->AddString(KMsg::Make( DISPLAY_MSG, t_CookCount.nCount[i]).c_str(), TEXTCOLOR_GENERAL );
	}
	for( k =0; k < t_ItemList.nListMax; k++)
		pItemCountList->AddString(KMsg::Make( DISPLAY_MSG, t_ItemList.nCount[k]).c_str(), TEXTCOLOR_GENERAL );	

}



int View_CookUpBoard::GetCountOfItemIndex(int nIndex)
{
	for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
	{						
		CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];		 
		if( r.wIndex == nIndex)
		{
			return r.nNum;
		}
	}
	return 0;
}


void View_CookUpBoard::Selchange_ListControl( int nType, CControl* pFrom)
{
	int nSel = 0;
	int nMaxCount = 0;

	// 요리 목록의 셀과 요리 갯수의 셀을 호환 시킨다. 
	if ( pFrom == &pItemList->m_listbox			
		|| pFrom == &pItemCountList->m_listbox 
		|| pFrom == &pMsgList->m_listbox )				// 다른 list 일경우 선택하지 않고 보낸다 
	{
		pItemList->SetCurSel(-1);
		pItemCountList->SetCurSel(-1);
		pMsgList->SetCurSel(-1);
		return; 
	}

	if( m_byType == KGameSys::COOKING )
	{
		if( pFrom == &pCookCountList->m_listbox)
			pCookList->SetCurSel(pCookCountList->GetCurSel());
		else if ( pFrom == &pCookList->m_listbox)
			pCookCountList->SetCurSel(pCookList->GetCurSel());
	}
	else		//( m_byType == KGameSys::POTIONS )
	{
		if( pFrom == &pCookCountList->m_listbox)
		{
			nSel = pCookCountList->GetCurSel();
			if( nSel%2 == 0)
			{
				pCookList->SetCurSel(nSel+1);
				pCookCountList->SetCurSel(nSel+1);
			}
			else
				pCookList->SetCurSel(nSel);


		}
		else if ( pFrom == &pCookList->m_listbox)
		{
			nSel = pCookList->GetCurSel();
			if( nSel%2 == 0)
			{
				pCookCountList->SetCurSel(nSel+1);
				pCookList->SetCurSel(nSel+1);
			}
			else
				pCookCountList->SetCurSel(pCookList->GetCurSel());
		}	

	}


	m_nSelCount = pCookCountList->GetCurSel();
	nMaxCount = Made_MaxCount(m_nSelCount) ;
	if( nMaxCount == 0  && t_CookCount.nCount[m_nSelCount] == 0)
	{	
		KWindowCollector::MBox( COUNTERROR_MSG, MB_OK);
		return;
	}
	if( t_CookCount.nCount[m_nSelCount] == 0)
	{
		KHyperView* pView = (KHyperView* )KWindowCollector::Find("selcountnormal2") ;
		if( !pView)		// 창이 닫히면 배팅창도 닫는다. 
		{			// 배팅	


			pView = (KHyperView*) KWindowCollector::Load("selcountnormal2");
			pView->OnSetType(m_byType+SETTYPE);
			pView->OnSetCount(nMaxCount);		// 최대 개수 전송
		}
	}
	else
	{
		KWindowCollector::MBox(1268, MB_YESNO, KWindowCollector::ACTION_COOKUPBOARD) ;
	}

}

int View_CookUpBoard::Made_MaxCount(int nSel )
{
	int nMaxCount;
	int nMoneyCount;

	if( m_byType ==  KGameSys::COOKING)
	{
		nMaxCount = GetCountForIndex( t_ItemList, t_CookCount.nIndex[nSel]);
		nMoneyCount = (m_nMoney - m_nNeedMoney) / t_CookList.nProduction_Cost[nSel];
		return min(nMaxCount, nMoneyCount);
	}
	else
	{
		if( nSel == 3)
		{
			nMaxCount = t_ItemList.nCount[nSel];
		}
		else
		{
			nMaxCount = t_ItemList.nCount[0]/DEMON_BLOOD;
			for( int i = 1 ; i < t_ItemList.nListMax -1 ; i++)
			{			
				nMaxCount = min(nMaxCount, t_ItemList.nCount[i]);
			}
		}

		nMoneyCount = (m_nMoney - m_nNeedMoney) / t_CookList.nProduction_Cost[nSel];
		return min(nMaxCount, nMoneyCount);
	}
	return 0;
}
int View_CookUpBoard::GetCountForIndex( t_BasicTable tTabel, int nIndex)
{
	int i;
	for( i =0; i < tTabel.nListMax; i++)
	{
		if( nIndex == tTabel.nIndex[i])
			return tTabel.nCount[i];
	}
	return 0;
}

void View_CookUpBoard::Revision_Count(int nSel, int nCount, BOOL bope )
{
	int i;
	if( m_byType == KGameSys::COOKING)
	{
		for( i =0; i < t_ItemList.nListMax; i++)
		{
			if( t_CookCount.nIndex[nSel] == t_ItemList.nIndex[i])
			{
				if(bope == TRUE)		//뺄셈
					t_ItemList.nCount[i] -= nCount;
				else
					t_ItemList.nCount[i] += nCount;

				break;
			}
		}
	}
	else
	{
		if( nSel == 3)
		{
			if( bope == TRUE )
				t_ItemList.nCount[nSel] -= nCount;
			else 
				t_ItemList.nCount[nSel] += nCount;
		}
		else
		{
			if( bope == TRUE )
				t_ItemList.nCount[0]-= (nCount*DEMON_BLOOD);
			else
				t_ItemList.nCount[0]+= (nCount*DEMON_BLOOD);

			for( int i = 1 ; i < t_ItemList.nListMax -1 ; i++)
			{	
				if( bope == TRUE)
					t_ItemList.nCount[i] -= nCount;
				else
					t_ItemList.nCount[i] += nCount;
			}
		}
	}
}


void View_CookUpBoard::Apply_Cooking()
{
	if( m_byType == KGameSys::COOKING)
	{
        KSocket::WritePacketAutoCrc(C2S_COOKING, "bwwwwwww", m_byType, t_CookCount.nCount[0], t_CookCount.nCount[1], t_CookCount.nCount[2], t_CookCount.nCount[3], t_CookCount.nCount[4], t_CookCount.nCount[5], t_CookCount.nCount[6]);
	}
	else 
	{
        KSocket::WritePacketAutoCrc(C2S_COOKING, "bwww", m_byType, t_CookCount.nCount[1], t_CookCount.nCount[3],  t_CookCount.nCount[5]);
	}

	KGameSys::BeginProductionbar( m_byType);
	Close();
}

void View_CookUpBoard::OnSelClear()
{	
	int nSel=0;
	int nMaxCount =0;

	nSel = m_nSelCount;

	KHyperView* pView = (KHyperView* )KWindowCollector::Find("selcountnormal2") ;
	if( pView)	
	{			// 숫자 계산 차이 열려 있을때 닫기 	
		KWindowCollector::CloseReservation("selcountnormal2");
	}


	Revision_Count(nSel, t_CookCount.nCount[nSel], FALSE);
	t_CookCount.nCount[nSel] = 0;

	if( !( m_byType == KGameSys::POTIONS && t_CookList.nProduction_Cost[m_nSelCount] == 1))	
	{
		m_nNeedMoney = 0;
		for( int i =0; i< t_CookCount.nListMax; i++)
		{
			m_nNeedMoney += t_CookCount.nCount[i] * t_CookList.nProduction_Cost[i];
		}
	}

	m_nSelCount = nSel;

	nMaxCount = Made_MaxCount(m_nSelCount) ;
	if( nMaxCount == 0 &&  t_CookCount.nCount[m_nSelCount] == 0)
	{	
		KWindowCollector::MBox( COUNTERROR_MSG, MB_OK);
		return;
	}
	if( t_CookCount.nCount[m_nSelCount] == 0)
	{
		KHyperView* pView = (KHyperView* )KWindowCollector::Find("selcountnormal2") ;
		if( !pView)		// 창이 닫히면 배팅창도 닫는다. 
		{			// 배팅	


			pView = (KHyperView*) KWindowCollector::Load("selcountnormal2");
			pView->OnSetType(m_byType+SETTYPE);
			pView->OnSetCount(nMaxCount);		// 최대 개수 전송
		}
	}

	UpdateData();
}

//***********************************************************************************************//
// - 2006-02-28 2006-04-11~12(수정)----------------------------------------------------------------------------
// sea		View_ItemMixing
// 세부 사항 :	 조합시스템 슬롯 5개를 생성시켜서 조합하기 
// 주의점 : 조합 특성에 따 필요 갯수와 특성이 달라진다. 
//***********************************************************************************************//
void View_ItemMixing::OnInit() 
{
	KGameSys::MoveLock();

	m_nType = ITEM_UP;

	Create_ShapeOfSlot( SUV_WEAPON, 0, 1);
	Create_ShapeOfSlot( SUV_DEFENSE,1, 0);


	Create_ShapeOfSlot( MAIN_WEAPON, 1, 1);
	Create_ShapeOfSlot( MAIN_MATERIAL, 2, 1);
	Create_ShapeOfSlot( SUV_MATERIAL, 1, 2);

	m_listPos = (HyperElement::CList*) FindElement( "msg_pos");
	m_listMade = (HyperElement::CList*) FindElement( "msg_made");

	m_nGradeType = 0;
	m_bStone[0] =FALSE;
	m_bStone[1] =FALSE;	
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
	KGameSys::bItemMixing= FALSE;
#endif
	Made_ItemMixing();
	Clear_DataOfSlot(SLOTMAX);
	UpdateData();
}
void View_ItemMixing::OnDelete()
{
	KGameSys::ReleaseMoveLock();
	Close();
}

void View_ItemMixing::UpdateData() 
{
	int i =0;

	//- sea 2006-04-11- 조합 시스템 설명 ----------------------------------------------------------------
	SetText( "title", KMsg::Get( 1290 + m_nType));

	m_listPos->AllClear();
	m_listMade->AllClear();
	for( i = 0; i< 3 ; i++)
	{
		if( i == 1 || i == 2)
			m_listPos->AddString(" ", TEXTCOLOR_GENERAL);
		m_listPos->AddString( KMsg::Get(MSG_CONTENT0 + i), TEXTCOLOR_GENERAL);
	}

	for( i = 0; i< 5 ; i++)
	{
		if( i == 1 || i == 2)
			m_listMade->AddString(" ", TEXTCOLOR_GENERAL);	

		m_listMade->AddString( KMsg::Get(MSG_CONTENT1 + i), TEXTCOLOR_GENERAL);
	}

	SettingSlot();

	InvalidateRect();
}

void View_ItemMixing::OnPaint()
{
	PaintWithDC();

	for( int i=0; i < SLOTMAX; i++)	
	{		
		if(m_vItemSlot[i].m_pMacro )
		{
			if( i == 0 )
			{
				m_vMainSlot.OnPaint();
			}
			else
			{
				m_vItemSlot[i].OnPaint();
			}
		}
	}
}


void View_ItemMixing::OnMessage(int nType, CControl* pFrom)
{
	if( nType == CM_LIST_SELCHANGE)		
	{	// list선택했을 경우
		if ( pFrom == &m_listPos->m_listbox			
			|| pFrom == &m_listMade->m_listbox )			//리스트 박스는 에디트 용이므로  
		{
			m_listPos->SetCurSel(-1);
			m_listMade->SetCurSel(-1);
			return; 
		}

	}
}

void View_ItemMixing::OnLink( LPCSTR szName, lisp::var param)
{	
	if( stricmp ( szName, "mix_button") == 0)
	{	
		IS_SendData();
	}
	else if( stricmp ( szName, "cancel") == 0)
	{
		OnCancel();
	}
	else 
		OnCancel();
}

void View_ItemMixing::OnSetType( BYTE byType)
{
	m_nType = byType;
	UpdateData();
}
void View_ItemMixing::Create_ShapeOfSlot( int nSlot, float x, float y)
{

	//m_vItemSlot[ nSlot].Create(
	//	this,
	//	int( BORDER + ( BORDER + LAYOUT_ICON_SIZE) * x + m_ptWindow.x + OFFSETX),
	//	int( BORDER + ( BORDER + LAYOUT_ICON_SIZE) * y + m_ptWindow.y + OFFSETY),
	//	CSlot::ITEM_MIXING, nSlot);

	if( nSlot == MAIN_WEAPON)
	{
		m_vMainSlot.Create(
			this,
			int(m_ptWindow.x + OFFSETX + (LAYOUT_ICON_SIZE + BORDER)*x ),
			int(m_ptWindow.y + OFFSETY + (LAYOUT_ICON_SIZE + BORDER)*y ),
			CSlot::ITEM_MIXING, nSlot);
	}
	else
	{
		m_vItemSlot[ nSlot].Create(
			this,
			int(m_ptWindow.x + OFFSETX + (LAYOUT_ICON_SIZE + BORDER)*x ),
			int(m_ptWindow.y + OFFSETY + (LAYOUT_ICON_SIZE + BORDER)*y ),
			CSlot::ITEM_MIXING, nSlot);
	}


}

void View_ItemMixing::ClearSlot() 
{
	int i;
	for( i = 0; i < SLOTMAX; ++i)
		m_vItemSlot[ i].ClearMacro();

	m_vMainSlot.ClearMacro();
}

void View_ItemMixing::Clear_DataOfSlot(int nSlot)
{
	if( nSlot == SLOTMAX)
	{		// 전체 클리어
		for( int i =0; i < SLOTMAX; i++)
		{
			if( m_tItemData[i].nKind == MAIN_MATERIAL)
				m_bStone[0] = FALSE;
			else if( m_tItemData[i].nKind == SUV_MATERIAL)
				m_bStone[1] = FALSE;

			m_tItemData[i].bUse = FALSE;
			m_tItemData[i].nIID =0;
			m_tItemData[i].nLevel = 0;
			m_tItemData[i].nClass = -1;
			m_tItemData[i].nKind = -1;
			m_tItemData[i].nIndex = 0;			
		}
	}
	else
	{		// 하나만 클리어 

		if( m_tItemData[nSlot].nKind == MAIN_MATERIAL)
			m_bStone[0] = FALSE;
		else if( m_tItemData[nSlot].nKind == SUV_MATERIAL)
			m_bStone[1] = FALSE;

		m_tItemData[nSlot].bUse = FALSE;
		m_tItemData[nSlot].nIID =0;
		m_tItemData[nSlot].nLevel = 0;
		m_tItemData[nSlot].nClass = -1;
		m_tItemData[nSlot].nKind = -1;
		m_tItemData[nSlot].nIndex = 0;
	}
}
void View_ItemMixing::Made_ItemMixing()
{
	MixingForItem s;

	int nWeapon[LIST_MAXCOUNT] = {40, 45, 48, 50, 53, 56, 59, 62, 65 };
	int nSuvWeapon[LIST_MAXCOUNT] = {40, 45, 48, 50, 50, 53, 53, 56, 59 };
	int nDefense[LIST_MAXCOUNT] = {42, 42, 46, 46, 50, 50, 50, 50, 50 };
	int nDefense_Kind[LIST_MAXCOUNT] = {0, 1, 0, 1, 0, 0, 0, 1, 1 };

	for( int i = 0; i < LIST_MAXCOUNT ; i++ )
	{
		s.nMainWeapon  = nWeapon[i];
		s.nSuvWeapon = nSuvWeapon[i];
		s.nSuvItem = nDefense[i];

		if( nDefense_Kind[i] == 1)
			s.bDef = FALSE;
		else 
			s.bDef = TRUE;
		m_vItemMixingList.push_back(s);

	}
}





void View_ItemMixing::IS_SendData()
{
	int nNum=0;

	if( !m_vMainSlot.m_pMacro  || !m_tItemData[0].bUse)
		return;

	for( int i =0; i < SLOTMAX ; i++)
	{
		if( m_tItemData[i].bUse == TRUE)
		{
			if(  KMacro::FindItem(m_tItemData[i].nIndex) == NULL)
			{
				Clear_DataOfSlot(i);
				KWindowCollector::MBox(MSG_ERRORITEM, MB_OK);	
				UpdateData();
				return;
			}
			else
			{
				nNum++;			
				m_tSendData[m_tItemData[i].nKind].nIID = m_tItemData[i].nIID;
				m_tSendData[m_tItemData[i].nKind].pItemDB  = KMacro::FindItem(m_tItemData[i].nIndex);						
				if( m_nGradeType == 3 && 
					(m_tItemData[i].nIndex== ITEM_STONE1 || m_tItemData[i].nIndex== ITEM_STONE2 
					|| m_tItemData[i].nIndex== ITEM_STONE3 || m_tItemData[i].nIndex== ITEM_STONE4))		// 신비석, 혈마석 
				{// 유료아이템추가 

					m_nGradeType = 4;
				}			
			}
		}
	}

	if( m_nGradeType == 4 )
	{
		if( nNum <= ITEM_UP+4 )		// 혈마석과 신비석일때는 보조석이 필요 총 5개의 아이템이 필요 
			KWindowCollector::MBox(MSG_ERRORITEM, MB_OK);	
		else
		{
			if(KGameSys::ChkItem_Index(MONEY_INDEX, MONEY_BEEFUP) ==FALSE)
			{
				KWindowCollector::MBox(MSG_ERRORMONEY, MB_OK);
				Close();
			}
			else
			{
				KWindowCollector::MBox( KMsg::Make(MSG_YESORNO, m_tSendData[0].pItemDB->GetItemName(),  m_tSendData[1].pItemDB->GetItemName(), 
					m_tSendData[2].pItemDB->GetItemName(),  m_tSendData[3].pItemDB->GetItemName(),m_tSendData[4].pItemDB->GetItemName(), MONEY_BEEFUP).c_str(), MB_YESNO,KWindowCollector::ACTION_ITEMMIXING);	
			}
		}
	}
	else if( nNum <= ITEM_UP+3 )
		KWindowCollector::MBox(MSG_ERRORITEM, MB_OK);	

	else
	{
		if( m_nType == ITEM_UP &&  m_bStone[1] == TRUE)
		{
			m_tSendData[3].nIID = m_tSendData[4].nIID;
			m_tSendData[3].pItemDB  = m_tSendData[4].pItemDB;
		}

		if( m_nType == ITEM_UP && (m_bStone[0]== TRUE || m_bStone[1] == TRUE ))
		{
			if(KGameSys::ChkItem_Index(MONEY_INDEX, MONEY_BEEFUP) ==FALSE)
			{
				KWindowCollector::MBox(MSG_ERRORMONEY, MB_OK);
				Close();
			}
			else
			{
				KWindowCollector::MBox( KMsg::Make(MSG_YESORNO+1, m_tSendData[0].pItemDB->GetItemName(),  m_tSendData[1].pItemDB->GetItemName(), 
					m_tSendData[2].pItemDB->GetItemName(),  m_tSendData[3].pItemDB->GetItemName(), MONEY_BEEFUP).c_str(), MB_YESNO,KWindowCollector::ACTION_ITEMMIXING);	
			}

		}
		else if(  m_nType == ITEM_NEW )
		{
			if( nNum != 5)
			{
				KWindowCollector::MBox(MSG_ERRORITEM, MB_OK);	
				Close();
			}
			else
			{
				if(KGameSys::ChkItem_Index(MONEY_INDEX, MONEY_MADENEW) ==FALSE)
				{
					KWindowCollector::MBox(MSG_ERRORMONEY, MB_OK);			
					Close();
				}
				else
				{
					KWindowCollector::MBox( KMsg::Make(MSG_YESORNO, m_tSendData[0].pItemDB->GetItemName(),  m_tSendData[1].pItemDB->GetItemName(), m_tSendData[2].pItemDB->GetItemName(), 
						m_tSendData[3].pItemDB->GetItemName(), m_tSendData[4].pItemDB->GetItemName(), MONEY_MADENEW).c_str(), MB_YESNO,KWindowCollector::ACTION_ITEMMIXING);
				}
			}
		}
		else
		{
			KWindowCollector::MBox(MSG_ERRORITEM, MB_OK);		// 아이템이 부족합니다.
		}
	}

}
void View_ItemMixing::Send_Data()
{
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13	
	if( m_nType == ITEM_UP)
	{
		KGameSys::bItemMixing= TRUE;
		if( m_nGradeType == 4)
		{
            KSocket::WritePacketAutoCrc(C2S_MIXING, "bddddd", 2, m_tSendData[0].nIID, m_tSendData[1].nIID, m_tSendData[2].nIID, m_tSendData[3].nIID, m_tSendData[4].nIID);
		}
		else
		{
            KSocket::WritePacketAutoCrc(C2S_MIXING, "bdddd", m_nType, m_tSendData[0].nIID, m_tSendData[1].nIID, m_tSendData[2].nIID, m_tSendData[3].nIID);
		}
	}
	else if (m_nType == ITEM_NEW)
	{
		KGameSys::bItemMixing= TRUE;
        KSocket::WritePacketAutoCrc(C2S_MIXING, "bddddd", m_nType, m_tSendData[0].nIID, m_tSendData[1].nIID, m_tSendData[2].nIID, m_tSendData[3].nIID, m_tSendData[4].nIID);
	}
	else
	{
		KWindowCollector::MBox(MSG_ERRORCONDITION, MB_OK);
	}
#else
	if( m_nType == ITEM_UP)
	{
        KSocket::WritePacketAutoCrc(C2S_MIXING, "bdddd", m_nType, m_tSendData[0].nIID, m_tSendData[1].nIID, m_tSendData[2].nIID, m_tSendData[3].nIID);
	}
	else if (m_nType == ITEM_NEW)
	{
        KSocket::WritePacketAutoCrc(C2S_MIXING, "bddddd", m_nType, m_tSendData[0].nIID, m_tSendData[1].nIID, m_tSendData[2].nIID, m_tSendData[3].nIID , m_tSendData[4].nIID);
	}
	else
	{
		KWindowCollector::MBox(MSG_ERRORCONDITION, MB_OK);
	}
#endif 
	Close();
}


void View_ItemMixing::SettingSlot()
{	
	int nKind_Item=0;
	BOOL nKind_Stone =FALSE;
	KMacro::CItem *pItemDBFrom;
	CItemInfo* pItemInfo;
	int i;
	int nNeed_Count =0;		// 마구니도 필요갯수
	BOOL bMainChange = TRUE;
	//- sea 2006-04-12 ---------------------------------------------------------------------------------------
	// 메인이 없으면 에러 표시하고 모두 클리어한다. 
	if ( !m_vMainSlot.m_pMacro)
	{ 		
		m_vMainSlot.ClearMacro();

		for(i = 0; i < SLOTMAX ; i++ )
			m_vItemSlot[i].ClearMacro();

		Clear_DataOfSlot(SLOTMAX);

		//		KWindowCollector::MBox(1280, MB_OK);
		return;
	}

	for(  i=0; i < SLOTMAX; i++)	
	{	
		if( i == 0 )
		{
			if( !m_vMainSlot.m_pMacro  )
				continue;

			if(m_vMainSlot.m_nItemID == m_tItemData[i].nIID)
				continue;

			pItemInfo =KMainCharInfo::FindItemFromIID( m_vMainSlot.m_nItemID);
			pItemDBFrom = KMacro::FindItem(pItemInfo->wIndex);

			if(m_tItemData[i].bUse)
			{
				bMainChange = FALSE;
				Clear_DataOfSlot(i);
			}

			if( Chk_ItemClass(pItemDBFrom) ==  MAIN_ITEM)
			{
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13

				if( pItemInfo->wInfo&ITEM_MIX_LEVEL1)		// 아이템의 레벨 1이있으면 2단계 진행상태가 된다
				{
					m_nGradeType = 2;
				}
				else if( pItemInfo->wInfo&ITEM_MIX_LEVEL2)		// 2단계 진행후에 혈마석과 신비석을 입힐수가 있다. 
				{
					m_nGradeType = 3;
				}
				else 
				{
					m_nGradeType = 1;						// 나머지는 단계가 없으므로 1단계가 된다. 
				}
#endif
				m_vMainSlot.SetMacro( KMacro::CMacroBase::MT_ITEM, pItemInfo->wIndex);
				m_vMainSlot.SetInfo( *pItemInfo);	
				SettingTable(i, pItemDBFrom, pItemInfo, MAIN_WEAPON);
			}
			else 
			{
				m_vMainSlot.ClearMacro();
				Clear_DataOfSlot(i);
			}
		}
		else
		{	
			if( !m_vItemSlot[i].m_pMacro  || ( m_vItemSlot[i].m_nItemID == m_tItemData[i].nIID && bMainChange) )
				continue;

			pItemInfo =KMainCharInfo::FindItemFromIID( m_vItemSlot[i].m_nItemID);				
			pItemDBFrom = KMacro::FindItem(pItemInfo->wIndex);


			if(m_tItemData[i].bUse)
				Clear_DataOfSlot(i);

			if(pItemInfo->wIndex == ITEM_WEAPON || 
//#ifdef DEF_2007_CRISMAS_OEN_071112
                pItemInfo->wIndex == 1293 ||           // 1293 크리스마스 마구니의 도
//#endif
                pItemInfo->wIndex == ITEM_WEAPON2)
			{
				switch(m_tItemData[0].nLevel)
				{
				case 40:
					nNeed_Count =1;
					break;
				case 45:
					nNeed_Count =2;
					break;
				case 48:
					nNeed_Count =4;
					break;
				case 50:
				case 53:
					nNeed_Count =6;
					break; 				
				case 56:
				case 59:
					nNeed_Count =20;
					break;				
				case 62:
					nNeed_Count =75;
					break;
				case 65:
					nNeed_Count =450;
					break;
				}

                // 마구니의 도가 존재한다면
                if (KGameSys::ChkItem_Index(pItemInfo->wIndex, nNeed_Count) == TRUE)
				{// 유료아이템추가
					KWindowCollector::MBox( KMsg::Make(1319, nNeed_Count).c_str(), MB_OK);		//( sys 1319 "마구니도 %1!d!개가 소모됩니다 ")
					nKind_Item = 100;
				}
				else
				{
					KWindowCollector::MBox( KMsg::Make(1320, nNeed_Count).c_str(), MB_OK);		// 마구니도 개수 부족 
					nKind_Item = -1;
					continue;					
				}
			}
			else
				nKind_Item = Chk_ItemClass(pItemDBFrom);	
			nKind_Stone = Is_Stone(pItemInfo->wIndex) ;

			if( nKind_Item == -1)
			{
				KWindowCollector::MBox(1280, MB_OK);		// 주 무기가 없음 
				m_vItemSlot[i].ClearMacro();
				Clear_DataOfSlot(i);
				continue;
			}
			else if( nKind_Item == -10)
			{				
				m_vItemSlot[i].ClearMacro();
				Clear_DataOfSlot(i);
				continue;
			}

			if( nKind_Item != 0  || nKind_Stone== TRUE)
			{
				SettingTable( i, pItemDBFrom, pItemInfo, nKind_Item);

				if( Chk_ItemOverlap(pItemDBFrom, i) == TRUE)
				{
					m_vItemSlot[i].SetMacro( KMacro::CMacroBase::MT_ITEM, pItemInfo->wIndex);
					m_vItemSlot[i].SetInfo( *pItemInfo);
				}
				else
				{
					m_vItemSlot[i].ClearMacro();
					Clear_DataOfSlot(i);
				}
			}
			else
			{
				m_vItemSlot[i].ClearMacro();
				Clear_DataOfSlot(i);
			}
		}	
	}

}

void View_ItemMixing::SettingTable( int nSlot,KMacro::CItem *pItemDB, CItemInfo* pItemInfo, int ntype)
{
	if( ntype == 100)
	{
		m_tItemData[nSlot].bUse = TRUE;
		m_tItemData[nSlot].nIID = pItemInfo->nIID;
		m_tItemData[nSlot].nLevel = 0;
		m_tItemData[nSlot].nClass = pItemDB->m_nSmallClass;
		m_tItemData[nSlot].nKind = MAIN_ITEM;
		m_tItemData[nSlot].nIndex = pItemInfo->wIndex;
		m_tItemData[nSlot].nKind = SUV_WEAPON;
	}
	else
	{
		m_tItemData[nSlot].bUse = TRUE;
		m_tItemData[nSlot].nIID = pItemInfo->nIID;
		m_tItemData[nSlot].nLevel = pItemDB->m_nLevel;
		m_tItemData[nSlot].nClass = pItemDB->m_nSmallClass;
		m_tItemData[nSlot].nKind = ntype;
		m_tItemData[nSlot].nIndex = pItemInfo->wIndex;

		if(nSlot == 0)		// main 
		{
			m_tItemData[nSlot].nKind = MAIN_WEAPON;
		}	
		else if( ntype == MAIN_ITEM)
		{
			m_tItemData[nSlot].nKind = SUV_WEAPON;
		}
		else if( ntype == SUV_ITEM)
		{
			m_tItemData[nSlot].nKind = SUV_DEFENSE;
		}
		else if( ntype == 0)
		{
			if( m_bStone[0] == FALSE)
			{
				m_tItemData[nSlot].nKind = MAIN_MATERIAL;
				m_bStone[0] = TRUE;
			}
			else if( m_bStone[1] == FALSE)
			{
				m_tItemData[nSlot].nKind = SUV_MATERIAL;
				m_bStone[1] = TRUE;
			}
			else
			{
				m_tItemData[nSlot].nKind = SLOTMAX;			// 오버 했을경우
			}
		}	
	}
}
int View_ItemMixing::Chk_ItemClass( KMacro::CItem *pItem)
{	
	switch(pItem->m_nSmallClass)
	{	
	case ISC_SWORD:		
	case ISC_SWORD2HAND:
	case ISC_BOW:				
	case ISC_WAND:
		{		
			if (m_tItemData[0].bUse != TRUE)		// 메인의 아이템 판별
			{
				for(t_MixingForItem::iterator it = m_vItemMixingList.begin(); it != m_vItemMixingList.end(); ++it) 
				{				
					if( pItem->m_nLevel == (*it).nMainWeapon)
						return MAIN_ITEM;
				}			
			}
			else						// 다른 서브 무기 추가시 
			{
				for(t_MixingForItem::iterator it = m_vItemMixingList.begin(); it != m_vItemMixingList.end(); ++it) 
				{
					if( m_vMainSlot.m_pMacro)
					{
						if( m_tItemData[0].nLevel== (*it).nMainWeapon  &&  pItem->m_nLevel == (*it).nSuvWeapon)
							return MAIN_ITEM;

					}
					else
						return -1;
				}

			}

			return 0;
		}
		break;
	case ISC_BOOTS:	
	case ISC_GAUNTLET:
	case ISC_LOWERARMOR:
	case ISC_UPPERARMOR:
	case ISC_HELMET:
	case ISC_ETC:
		{
			for(t_MixingForItem::iterator it = m_vItemMixingList.begin(); it != m_vItemMixingList.end(); ++it) 
			{
				if( m_vMainSlot.m_pMacro)
				{
					//					if( pItemDBFrom->m_nLevel == (*it).nMainWeapon  &&  pItem->m_nLevel == (*it).nSuvItem)
					if( m_tItemData[0].nLevel == (*it).nMainWeapon  &&  pItem->m_nLevel == (*it).nSuvItem)
					{
						if( (*it).bDef || pItem->m_nSmallClass == ISC_UPPERARMOR)		// 상의 방어구만 되는 레벨이 있어서 체크
							return SUV_ITEM;
						else 
							return -10;
					}

				}
				else
				{
					return -1;
				}
			}
			return 0;

		}
		break;
	default :
		return 0;
	}
}

BOOL View_ItemMixing::Chk_ItemOverlap( KMacro::CItem *pItem, int nNum )
{
	int nStone_Count = 0;
	for( int i = 0; i< SLOTMAX; i++)
	{
		if(nNum != i  && m_tItemData[i].nIID == m_tItemData[nNum].nIID )
			return FALSE;
		else if( nNum != i && m_tItemData[i].nKind  == m_tItemData[nNum].nKind )
			return FALSE;			
		else if(m_nGradeType <3 &&m_tItemData[i].nKind > 3+m_nType)
		{
			return FALSE;
		}
		else if(m_tItemData[i].nKind > 4)
			return FALSE;
	}	

	return TRUE;
}

BOOL View_ItemMixing::Is_Stone(int nIndex)
{
	if( m_nType)		// 1 이면 무기 생성
	{
		if( nIndex >= ITEM_STONE0 && nIndex <= ITEM_STONE2)
			return TRUE;
		else if( nIndex == ITEM_STONE3 || nIndex == ITEM_STONE4)
			return TRUE;		// 유료아이템추가 
		else
			return FALSE;
	}
	else // 0이면 무기 강화
	{
		if( m_nGradeType < 3)
		{
			if( nIndex >= ITEM_STONE0 && nIndex < ITEM_STONE1)
				return TRUE;
			else if( nIndex == ITEM_STONE1 || nIndex == ITEM_STONE2 || nIndex == ITEM_STONE3 || nIndex == ITEM_STONE4)
			{ // 유료아이템추가 

				KWindowCollector::MBox( KMsg::Get( 1317), MB_OK);
				return FALSE;
			}
			else 
				return FALSE;
		}
		else 
		{
			if( nIndex >= ITEM_STONE0 && nIndex <= ITEM_STONE2)
				return TRUE;
			else if( nIndex == ITEM_STONE3 || nIndex == ITEM_STONE4)
				return TRUE;		// 유료아이템추가 

			else
				return FALSE;
		}
	}
}

//***********************************************************************************************//
// - 2006-02-28 2006-04-11~12(수정)----------------------------------------------------------------------------
// sea		View_ItemMixing_Table
// 세부 사항 :	 조합시스템의 목록을 보여준다. 
// 주의점 : 늘어날수 있음 수정할것이 많아짐 정리 요망.
//***********************************************************************************************//
void View_ItemMixing_Table::OnInit()
{
	char buf[ MAX_PATH];

	for( int i =0; i < LIST_COUNT ; i++)
	{
		sprintf( buf, "msg_%02d", i);
		m_listmsg[i] = (HyperElement::CList*) FindElement( buf);
	}
	UpdateData();
}

void View_ItemMixing_Table::OnMessage( int nType, CControl* pFrom)
{
	if( nType == CM_LIST_SELCHANGE)		
	{	// list선택했을 경우
		for( int i =0; i < LIST_COUNT ; i++ )
		{
			m_listmsg[i]->SetCurSel(-1);			
		}
		return; 
	}
}
void View_ItemMixing_Table::UpdateData()
{
	int i;

	int nMainWea[9] = {40, 45, 48, 50, 53, 56, 59, 62, 65 };
	int nSuvWea[9] = {40, 45, 48, 50, 50, 53, 53, 56, 59 };
	int nDef[9] = {42, 42, 46, 46, 50, 50, 50, 50, 50 };
	int nDef_Kind[9] ={0, 1, 0, 1, 0, 0, 0, 1, 1 };
	int nItem[2] = {1, 2};

	//for( int m=0; m < 8 ; m++)
	//	m_listmsg[i]->AllClear();

	std::string s;	

	for( i = 0 ; i< 9; i++ )
	{	
		s = KMsg::Make(302);
		s += KMsg::Make( 1264, nMainWea[i]);
		m_listmsg[0]->AddString(s.c_str(), TEXTCOLOR_GENERAL );
		m_listmsg[1]->AddString(KMsg::Make( 1264, nMainWea[i]).c_str(), TEXTCOLOR_GENERAL );
		m_listmsg[2]->AddString(KMsg::Make( 1264, nSuvWea[i]).c_str(), TEXTCOLOR_GENERAL );

		if( nDef_Kind[i] == 0)
			m_listmsg[3]->AddString(KMsg::Make( 1265, nDef[i]).c_str(), TEXTCOLOR_GENERAL );
		else 
			m_listmsg[3]->AddString(KMsg::Make( 1266, nDef[i]).c_str(), TEXTCOLOR_GENERAL );

		m_listmsg[4]->AddString(KMsg::Make( 1267, nItem[0]).c_str(), TEXTCOLOR_GENERAL );

		s = KMsg::Make(1318);
		s += KMsg::Make( 1264, nMainWea[i]);
		m_listmsg[5]->AddString(s.c_str(), TEXTCOLOR_GENERAL );
		m_listmsg[6]->AddString(KMsg::Make( 1264, nMainWea[i]).c_str(), TEXTCOLOR_GENERAL );
		m_listmsg[7]->AddString(KMsg::Make( 1264, nSuvWea[i]).c_str(), TEXTCOLOR_GENERAL );

		if( nDef_Kind[i] == 0)
			m_listmsg[8]->AddString(KMsg::Make( 1265, nDef[i]).c_str(), TEXTCOLOR_GENERAL );
		else 
			m_listmsg[8]->AddString(KMsg::Make( 1266, nDef[i]).c_str(), TEXTCOLOR_GENERAL );

		m_listmsg[9]->AddString(KMsg::Make( 1267, nItem[1]).c_str(), TEXTCOLOR_GENERAL );
	}
}
