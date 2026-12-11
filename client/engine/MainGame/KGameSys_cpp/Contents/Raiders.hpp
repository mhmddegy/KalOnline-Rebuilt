    
using namespace GroupSystem;

/***************************************************************************************************************************************

  공격대 생성 스크립트 클래스 (army_list_raiders.txt)

***************************************************************************************************************************************/

int View_ARMY_LIST_RAIDERS::m_nFocusID[2] = { 0 };

//--------------------------------------------------------------------------------------------------------------------------------------
// 인터페이스
//--------------------------------------------------------------------------------------------------------------------------------------

void View_ARMY_LIST_RAIDERS::OnInit()
{
    char num[10] = {0};
    std::string ListName = "party";
    std::string BtnName = "check";
    memset( m_pList, 0, sizeof(m_pList) );

    for (int i = 0; i < MAX_RAIDER_ELEMENT; ++i)
    {
        *(HyperElement::CList**)&m_pList[i] = (HyperElement::CList*) FindElement( std::string( ListName + itoa(i + 1, num, 10)).c_str() );
    }

    memset( m_nFocusID, 0, sizeof(m_nFocusID) );

    UpdateData();
}

int View_ARMY_LIST_RAIDERS::getID(int nIndex)
{
    return m_nFocusID[nIndex];
}

void View_ARMY_LIST_RAIDERS::setID(int nIndex, int nCharID)
{
    m_nFocusID[nIndex] = nCharID;
}

void View_ARMY_LIST_RAIDERS::UpdateData()
{    
    HyperElement::CList* pList = NULL;

    // 공대 설정
    GROUP_INFO* pGI = g_pGroupMgr->getEditGroup();
    *pGI = CGroupMgr::DEFAULT_GROUP;
	PARTY_ELEMENT* pPartyElement = NULL;

    // 0번 공대의 정보를 가져와서 갱신한다.
    for (int i = 0; i < MAX_RAIDER_ELEMENT; ++i)
    {
        pList = (HyperElement::CList*)m_pList[i];
        pGI->nPartyIndex = i;

        if (pList)
        {
			pList->AllClear();

			for (int j = 0; j < MAX_PARTY_ELEMENT; ++j)
			{
				g_pGroupMgr->setEditGroupUnique(RTTI_ELEMENT_PARTY, j);
				pPartyElement = (PARTY_ELEMENT*)g_pGroupMgr->getElement();

				if (pPartyElement)
				{
					pList->AddString( pPartyElement->m_pMemberInfo->name.c_str(), RGB(255, 255, 255) );
				}
				else
				{
					pList->AddString( " ", RGB(255, 255, 255) );
				}
			}
        }
    }

    // 자신의 상태에 따라 버튼을 활성, 비활성 처리를 한다.
    SetBtn();

    // 화면 갱신
    refresh();
}

void View_ARMY_LIST_RAIDERS::SetBtn()
{
    const int BTN_SIZE = 4;
    std::string btnName[BTN_SIZE] = { "PartyInvite", "PosChange", "Banish", "Disjoint" };

    // 자신의 요소를 찾는다.
    PARTY_ELEMENT* pPartyEle = g_pGroupMgr->getElementFromId(CGame_Character::m_Master->m_CharaterID);

    // 자신이 공대장이 아닐 때 추방, 해체, 초대를 막는다.
    for (int i = 0; i < BTN_SIZE; ++i)
    {
        // 해당 버튼을 찾아 없애 준다.
        HyperElement::CButton* pBtn = (HyperElement::CButton*) FindElement( btnName[i].c_str() );

        // 디저블 시킨다.
        if (pBtn)
        {
            if (pPartyEle)
                pBtn->m_bDisabled = !(pPartyEle->m_nAuthority & RAIDER_MASTER);
            else
                pBtn->m_bDisabled = true;
        }
    }

    // 현재 무조건 교환을 막는다.
    HyperElement::CButton* pBtn = (HyperElement::CButton*) FindElement("PosChange");

    if (pBtn)
        pBtn->m_bDisabled = true;
}

PARTY_ELEMENT* View_ARMY_LIST_RAIDERS::getPartyMemberInfo(int nRaiderIndex, int nPartyIndex, int nPartyMember)
{
    PARTY_ELEMENT* pPartyElement = NULL;
    *g_pGroupMgr->getEditGroup() = CGroupMgr::DEFAULT_GROUP;
    g_pGroupMgr->getEditGroup()->nRaiderIndex = nRaiderIndex;
    g_pGroupMgr->getEditGroup()->nPartyIndex = nPartyIndex;
    g_pGroupMgr->setEditGroupUnique(RTTI_ELEMENT_PARTY, nPartyMember);
    return (PARTY_ELEMENT*) g_pGroupMgr->getElement();
}

void View_ARMY_LIST_RAIDERS::OnPosChange()
{
    // 현재 선택되어 있는 사람을 얻어 온다.
    int nCount = 0;
    char pName[MAX_RAIDER_ELEMENT * MAX_PARTY_ELEMENT][MAX_PATH] = { 0 };
    int nOutPartyIndex[MAX_RAIDER_ELEMENT * MAX_PARTY_ELEMENT] = { 0,};
    int nOutPartyMember[MAX_RAIDER_ELEMENT * MAX_PARTY_ELEMENT] = { 0,};
	PARTY_ELEMENT part[2];
	memset( part, 0, sizeof(part) );

    TempHuntGroupIndex temp[2];

    if (GetText( pName, MAX_PATH, nCount, nOutPartyIndex, nOutPartyMember ) && nCount == 2)
    {
        // 2개의 id를 얻는다.
        int nId[2] = { 0 };

        for (int i = 0; i < 2; ++i)
        {
			PARTY_ELEMENT* pEle = getPartyMemberInfo(0, nOutPartyIndex[i], nOutPartyMember[i]);

            if (pEle)
            {
                temp[i].nId = pEle->m_pMemberInfo->id;
            }

            temp[i].m_nPrivateIdx = nOutPartyMember[i] + 1;
            temp[i].m_nPartyIdx = nOutPartyIndex[i] + 1;
            temp[i].m_nPlatoonIdx = 1;
        }

        if (temp[0].nId == 0)
            std::swap(temp[0], temp[1]);

        m_nFocusID[0] = temp[0].nId;
        m_nFocusID[1] = temp[1].nId;
        
        // 현재 교환 패킷이 없어져서 막는다.
        //KSocket::WritePacketAutoCrc( C2S_EXCHANGE_PLAYERS_PLATOON, "m", &temp, sizeof(temp) );
    }
    else if (nCount == 0 || nCount == 2)
        KWindowCollector::MBox(KMsg::Get(RAIDER_MSG_SWAP_EMPTY), MB_OK);
    else
        KWindowCollector::MBox(KMsg::Get(RAIDER_MSG_SWAP_3_SELECTION), MB_OK);
}

void View_ARMY_LIST_RAIDERS::OnBanish()
{
    // 추방 처리 ( 자기 자신이 추방 당했을 때 )
    g_pGroupMgr->deleteTeam();
	KPartySystem::m_nPartyType &= (~KPartySystem::RAIDER);
    KWindowCollector::CloseReservation("army_list_raiders");

    //m_vParty.clear();
    KWindowCollector::CloseReservation( "partysmall");
}

void View_ARMY_LIST_RAIDERS::OnSecede()
{
    // 탈퇴 처리
    g_pGroupMgr->deleteTeam();
	KPartySystem::m_nPartyType &= (~KPartySystem::RAIDER);
    KWindowCollector::CloseReservation("army_list_raiders");

    //m_vParty.clear();
    KWindowCollector::CloseReservation( "partysmall");
}

void View_ARMY_LIST_RAIDERS::OnDisjoint()
{
    // 해체 처리
    g_pGroupMgr->deleteTeam();
    KPartySystem::m_nPartyType &= (~KPartySystem::RAIDER);
    KWindowCollector::CloseReservation("army_list_raiders");

    //m_vParty.clear();
    KWindowCollector::CloseReservation( "partysmall");
}

//--------------------------------------------------------------------------------------------------------------------------------------
// 패킷 처리
//--------------------------------------------------------------------------------------------------------------------------------------

void View_ARMY_LIST_RAIDERS::OnSendCreateRaiders()
{
    // 파티원이 부족할 경우 처리
    if ( KPartySystem::m_vParty.size() < (size_t)g_pGroupMgr->getMaxSizePartyMember() )
    {
        KWindowCollector::MBox(KMsg::Get(RAIDER_MSG_NOT_FULL_RAIDER), MB_OK);
        return;
    }

    // 이미 공대일 경우
    if (KPartySystem::m_nPartyType == KPartySystem::RAIDER)
    {
        KWindowCollector::MBox(KMsg::Get(RAIDER_MSG_ALREADY_RAIDER), MB_OK);
        return;
    }

    // 공격대 생성 요청 패킷
    KSocket::WritePacketAutoCrc(C2S_UPGRADE_PARTY_BY_PLATOON, "");
}

void View_ARMY_LIST_RAIDERS::OnPostCreateRaider()
{
    // 현재 상태가 공대임을 등록 한다.
    KPartySystem::m_nPartyType |= KPartySystem::RAIDER;

    // 파티대 창 처리
    CHyperView* pViewParty = KWindowCollector::Find("party");

    if (pViewParty)
    {
        KWindowCollector::CloseReservation(pViewParty);
        KWindowCollector::LoadAndFind("army_list_raiders");
    }

    // 팀창 처리
    CHyperView* pViewTeam = KWindowCollector::Find("army_list_team");

    if (pViewTeam)
    {
        KWindowCollector::CloseReservation(pViewTeam);
        KWindowCollector::LoadAndFind("army_list_raiders");
    }

    // 현재 내역을 업데이트 하도록 한다.
    g_pGroupMgr->onNotifier();
}

char* View_ARMY_LIST_RAIDERS::OnMessage(char* p, int nMsg)
{
    if ( !(KPartySystem::m_nPartyType & KPartySystem::RAIDER) )
        return p;

    const char* pName = NULL;
    int nClientMsg = -1;

    switch (nMsg)
    {
    //case MSG_NOT_PLATOON_LESS_MEM:                          // "공격대로 전환하기 위한 인원이 부족합니다."
    //    nClientMsg = RAIDER_MSG_NOT_FULL_RAIDER;
    //    break;
    case MSG_JOINED_IN_PLATOON:                             // "공격대에 합류하셨습니다."
        nClientMsg = RAIDER_MSG_INVATE_MEMBER_OK;
        break;

    case MSG_PLATOON_IS_FULL:                               // "더이상 공격대에 가입할 수 없습니다."    
        nClientMsg = RAIDER_MSG_INVATE_MEMBER_FULL_PARTY;
        {
            int nCharID = getID(0);
            CGameTarget* pTarget = CGame_Character::FindCharacter(nCharID);
            if (pTarget && pTarget->m_byKind == CK_PLAYER) 
            {
                pName = pTarget->m_pCharaterName;
            }
        }
        break;
    
    case MSG_LACK_SPACE_PLATOON:                            // "공격대내 공간이 부족하여 파티를 초대할 수 없습니다. 파티초대를 위해서는 공격대내 파티 한 개 이상 비워두어야 합니다."    
        nClientMsg = RAIDER_MSG_INVATE_PARTY_FULL_PARTY;
        break;
    case MSG_LACK_MAN_PLATOON:                              //  "해당 파티는 파티원이 6명이 되지 않기 때문에 정상적인 공격대 초대가 불가능 합니다."
        nClientMsg = RAIDER_MSG_INVATE_PARTY_NOT_FULL_MEMBER;
        break;
    case MSG_THIS_NOT_PARTY_HEAD:                           //  "파티 초대는 파티장의 이름으로만 할 수 있습니다. 확인 후 다시 초대해 주십시오."
        nClientMsg = RAIDER_MSG_INVATE_PARTY_NOT_LEADER;
        break;
    case MSG_NOT_EXISTENT_PARTY:                            //  "파티 초대는 파티를 대상으로 하여야 합니다. 1인의 초대는 개인초대를 이용하십시오."
        nClientMsg = RAIDER_MSG_INVATE_PARTY_NOT_EXIST;
        break;

    case MSG_LEFT_PLATOON:                                  // "공격대에서 탙퇴하였습니다."   < - 자신에게
        nClientMsg = RAIDER_MSG_SECEDE_SUCCESS;
        OnSecede();
        break;
	case MSG_LEFT_ALL_PLATOON:
    case MSG_END_PLATOON:                                   // "공격대가 해체되었습니다."
        nClientMsg = RAIDER_MSG_DISJOINT_SUCCESS;
        OnDisjoint();
        break;
    case MSG_EXILED_FROM_PLATOON:                           // "공격대에서 추방되었습니다."   < - 추방 당사자에게
        nClientMsg = RAIDER_MSG_BANISH_U_OK;
        OnBanish();
        break;

    case MSG_BECOME_PLATOON_HEAD:                           // "공격대의 장이 되었습니다."
        {
            nClientMsg = RAIDER_MSG_COMMON_LEADER;

            // 자신이 공격대 장 권한을 준다.
            PARTY_ELEMENT* pPartyEle = g_pGroupMgr->getElementFromId(CGame_Character::m_Master->m_CharaterID);
            if (pPartyEle)
            {
                pPartyEle->m_nAuthority |= RAIDER_MASTER;
                g_pGroupMgr->onNotifier();
            }
        }
        break;
    case MSG_NO_RIGHT_OF_PLATOON_HEAD:                      // "공격대 신청의 의사를 표시할 권한을 가지고 있지 않습니다."
        nClientMsg = RAIDER_MSG_COMMON_FAIL;
        break;
    case MSG_NO_PLATOON_WITHENEMY:                          // "전장 참여 중 일 때 에는 상대편과 파티가 불가능 합니다."
        nClientMsg = RAIDER_MSG_COMMON_EVENT;
        break;
    case MSG_NOT_READY_TO_PLATOON:                          // "대결 상태의 대상에게는 공격대신청이 불가능합니다"
        nClientMsg = RAIDER_MSG_COMMON_PVP;
        break;
    }

    if (nClientMsg != -1)
    {
        if (pName)
            KGameSys::AddInfoMessage(KMsg::Make(nClientMsg, pName).c_str(), KGameSys::TEXTCOLOR_INFOMSG);
        else
            KGameSys::AddInfoMessage(KMsg::Get(nClientMsg), KGameSys::TEXTCOLOR_INFOMSG);
    }

    return p;
}

char* View_ARMY_LIST_RAIDERS::OnMessageV(char* p, int nMsg)
{
    if ( !(KPartySystem::m_nPartyType & KPartySystem::RAIDER) )
        return p;

	char pTemp[50] = {0};
    char* pName = NULL;
    int nClientMsg = -1;

    switch (nMsg)
    {
    case MSG_LEFT_PLATOON:
	case MSG_EXILED_FROM_PLATOON:
		{
			int nId = 0;
			p = ReadPacket(p, "d", &nId);
			GROUP_INFO gi;
			PARTY_ELEMENT* pEle = g_pGroupMgr->getElementFromId(nId, &gi);

			if (pEle)
			{
				strcpy(pTemp, pEle->m_pMemberInfo->name.c_str() );
				pName = pTemp;
				*(g_pGroupMgr->getEditGroup()) = gi;
				g_pGroupMgr->deleteElement();

				switch (nMsg)
				{
				case MSG_LEFT_PLATOON:
					nClientMsg = RAIDER_MSG_SECEDE_OK;
					break;
				case MSG_EXILED_FROM_PLATOON:
					nClientMsg = RAIDER_MSG_BANISH_SUCCESS;
                    View_ARMY_LIST_RAIDERS* pView = (View_ARMY_LIST_RAIDERS*)KWindowCollector::Find("army_list_raiders");
                    if (pView)
                    {
                        HyperElement::CList* pList = (HyperElement::CList*)pView->m_pList[gi.nPartyIndex];
                        if (pList)
                            pList->SetCurSel(-1);
                    }
					break;
				}
			}
		}
		break;
    case MSG_ASK_JOIN_PLATOON:
    case MSG_REJECT_PARTY_GROUP_JOIN:
    case MSG_REJECT_JOIN_PLATOON:
    case MSG_JOINED_IN_OTHER_PLATOON:
    case MSG_JOINED_PARTY_GROUP:
        {
            p = ReadPacket(p, "s", &pName);

            switch (nMsg)
            {
            case MSG_REJECT_PARTY_GROUP_JOIN:               // "%1가 공격대 합류를 거절하였습니다."
                nClientMsg = RAIDER_MSG_INVATE_MEMBER_REJECT;
                break;                
            case MSG_ASK_JOIN_PLATOON:                      // "%1님께 공격 합류를 신청했습니다."
                nClientMsg = RAIDER_MSG_INVATE_MEMBER_SEND;                
                break;
            case MSG_REJECT_JOIN_PLATOON:                   // "%1님의 공격대 신청을 거절 하셨습니다."
                nClientMsg = RAIDER_MSG_INVATE_MEMBER_REJECT;
                break;
            case MSG_JOINED_IN_OTHER_PLATOON:               // "%1님께서는 이미 다른 공격대에 합류하여 있습니다."
                nClientMsg = RAIDER_MSG_INVATE_MEMBER_OTHER_PARTY;
                break;            
            case MSG_JOINED_PARTY_GROUP:                    // "%1의 공격대로 합류하였습니다. 'P'버튼으로 공격대 정보를 열람할 수 있습니다."
                nClientMsg = RAIDER_MSG_INVATE_PARTY_OK;
                break;
            }
        }
        break;

	case MSG_JOINED_IN_PLATOON:    
		{
			MEMBER_INFO tempInfo;
			p = GetMemberInfo(p, &tempInfo);
			SetMemberInfo(&tempInfo);

			nClientMsg = RAIDER_MSG_INVATE_MEMBER_SUCCESS;
			pName = (char*)tempInfo.strName;
		}
		break;
    }

    if (nClientMsg != -1)
    {
        if (pName)
            KGameSys::AddInfoMessage(KMsg::Make(nClientMsg, pName).c_str(), KGameSys::TEXTCOLOR_INFOMSG);
        else
            KGameSys::AddInfoMessage(KMsg::Get(nClientMsg), KGameSys::TEXTCOLOR_INFOMSG);
    }

    return p;
}

char* View_ARMY_LIST_RAIDERS::OnMessageEx(char* p, int nMsg)
{
    if ( !(KPartySystem::m_nPartyType & KPartySystem::RAIDER) )
        return p;

    char pTemp[50] = {0};
    char* pName = NULL;
    int nClientMsg = -1;

    switch (nMsg)
    {
    case MSG_UPGRADE_PARTY_BY_PLATOON:
        nClientMsg = RAIDER_MSG_SUCCESS_RAIDER_MAKE;
        break;
    case MSG_NOT_ZONE_JOIN_PLATOON:                         // "제사장에 탑 10층에 위치하여야 합니다. 확인 후 다시 시도해 주십시오."
        nClientMsg = RAIDER_MSG_NOT_FULL_POSTION;
        break;
    }

    if (nClientMsg != -1)
    {
        if (pName)
            KGameSys::AddInfoMessage(KMsg::Make(nClientMsg, pName).c_str(), KGameSys::TEXTCOLOR_INFOMSG);
        else
            KGameSys::AddInfoMessage(KMsg::Get(nClientMsg), KGameSys::TEXTCOLOR_INFOMSG);
    }

    return p;
}


void View_ARMY_LIST_RAIDERS::SwapMember(TempHuntGroupIndex* p1, TempHuntGroupIndex* p2, int nType)
{
    // 서버는 1 번부터 인덱스이고 클라는 0번부터이므로 -1을 해준다.
    GROUP_INFO If0, If1, If2;

    If0 = *( g_pGroupMgr->getEditGroup() );

    If1.nTeamIndex = 0;
    If1.nUnique = g_pGroupMgr->makeUnique(nType, p1->m_nPrivateIdx - 1);
    If1.nPartyIndex = p1->m_nPartyIdx - 1;
    If1.nRaiderIndex = p1->m_nPlatoonIdx - 1;

    If2.nTeamIndex = 0;
    If2.nUnique = g_pGroupMgr->makeUnique(nType, p2->m_nPrivateIdx - 1);
    If2.nPartyIndex = p2->m_nPartyIdx - 1;
    If2.nRaiderIndex = p2->m_nPlatoonIdx - 1;

    // 요소가 없다면 임시로 생성해 준다.
    if (p2->nId == 0)
    {
        // 2번이 없다면 1번을 만들어 준다.
        *( g_pGroupMgr->getEditGroup() ) = If1;
        g_pGroupMgr->createElement();        
    }

    //if (p1->nId == 0)
    //{
    //    *( g_pGroupMgr->getEditGroup() ) = If2;7
    //    g_pGroupMgr->createElement();
    //}

    *( g_pGroupMgr->getEditGroup() ) = If1;

    if (g_pGroupMgr->swapElement(&If2) )
        *( g_pGroupMgr->getEditGroup() ) = If2;
    else
        *( g_pGroupMgr->getEditGroup() ) = If1;

    // 강제로 만든것을 삭제 한다.
    if (p2->nId == 0)
        PARTY_ELEMENT* pPartyElemen = (PARTY_ELEMENT*)g_pGroupMgr->deleteElement();

    *( g_pGroupMgr->getEditGroup() ) = If0;
}

char* View_ARMY_LIST_RAIDERS::GetMemberInfo(char* pPacket, MEMBER_INFO* pRaiderInfo, DWORD dwFlags)
{
	memset( pRaiderInfo, 0, sizeof(MEMBER_INFO) );

	char* p = ReadPacket(pPacket, "dsbbww", &pRaiderInfo->nId,
											&pRaiderInfo->strName,
											&pRaiderInfo->btClass, 
											&pRaiderInfo->btLevel,
                                            &pRaiderInfo->wCurHp,
                                            &pRaiderInfo->wMaxHp);

    if (dwFlags & FLAG_MEMBER_INDEX)
        p = ReadPacket(p, "b", &pRaiderInfo->btMemberIndex);
    if (dwFlags & FLAG_PARTY_INDEX)
        p = ReadPacket(p, "b", &pRaiderInfo->btPartyIndex);
    if (dwFlags & FLAG_RAIDER_INDEX)
        p = ReadPacket(p, "b", &pRaiderInfo->btRaiderIndex);

	return p;
}

void View_ARMY_LIST_RAIDERS::SetMemberInfo(MEMBER_INFO* pRaiderInfo)
{
	// 공대 설정
	GROUP_INFO* pGII = g_pGroupMgr->getEditGroup();
    pGII->nTeamIndex = pRaiderInfo->btTeamIndex > 0 ? pRaiderInfo->btTeamIndex - 1 : pRaiderInfo->btTeamIndex;
	pGII->nRaiderIndex = pRaiderInfo->btRaiderIndex > 0 ? pRaiderInfo->btRaiderIndex - 1 : pRaiderInfo->btRaiderIndex;
	pGII->nPartyIndex = pRaiderInfo->btPartyIndex > 0 ? pRaiderInfo->btPartyIndex - 1 : pRaiderInfo->btPartyIndex;    

    // 그룹을 만들고 해당 엘리먼트를 만든다.!!! 주의
    g_pGroupMgr->setEditGroupUnique(RTTI_ELEMENT_PARTY, pRaiderInfo->btMemberIndex > 0 ? pRaiderInfo->btMemberIndex - 1 : pRaiderInfo->btMemberIndex);
    PARTY_ELEMENT* pPartyElemen = (PARTY_ELEMENT*)g_pGroupMgr->createElement();

	if (pPartyElemen)
	{
		pPartyElemen->m_pMemberInfo->name = pRaiderInfo->strName;
		pPartyElemen->m_pMemberInfo->job = pRaiderInfo->btClass;
		pPartyElemen->m_pMemberInfo->id = pRaiderInfo->nId;
		pPartyElemen->m_pMemberInfo->level = pRaiderInfo->btLevel;
        pPartyElemen->m_pMemberInfo->hp = pRaiderInfo->wCurHp;

        // 권한을 입력 한다.
        pPartyElemen->m_nAuthority = 0;
	}
}

//--------------------------------------------------------------------------------------------------------------------------------------
// 내부 인터페이스
//--------------------------------------------------------------------------------------------------------------------------------------

void View_ARMY_LIST_RAIDERS::Add(int nParty, MEMBER_INFO& rhPartInfo)
{

    UpdateData();
}

void View_ARMY_LIST_RAIDERS::Banish(int nParty, MEMBER_INFO& rhPartInfo)
{

    UpdateData();
}

void View_ARMY_LIST_RAIDERS::OnPaint()
{
    if ( g_pGroupMgr->isUpdateNotifier() )
    {
        UpdateData();
        g_pGroupMgr->offNotifier();
    }

    CHyperView::OnPaint();
}

//--------------------------------------------------------------------------------------------------------------------------------------
// 기타
//--------------------------------------------------------------------------------------------------------------------------------------

void View_ARMY_LIST_RAIDERS::OnLink(LPCSTR szName, lisp::var varParameter)
{
    if (stricmp(szName, "CharInvite") == 0)
    {
        // 개인 추가
        KWindowCollector::LoadAndFind("army_add_char_raiders");
    }
    else if (stricmp(szName, "PartyInvite") == 0)
    {
        // 파티 추가
        KWindowCollector::LoadAndFind("army_add_party_raiders");
    }
    else if (stricmp(szName, "PosChange") == 0)
    {
        // 위치 변경
        OnPosChange();
    }
    else if (stricmp(szName, "Banish") == 0)
    {
        // 추방
        int nCount = 0;
        char pName[MAX_RAIDER_ELEMENT][MAX_PATH] = {0};
        int nOutPartyIndex[MAX_RAIDER_ELEMENT * MAX_PARTY_ELEMENT] = { 0,};
        int nOutPartyMember[MAX_RAIDER_ELEMENT * MAX_PARTY_ELEMENT] = { 0,};

        if ( GetText( pName, MAX_PATH, nCount, nOutPartyIndex, nOutPartyMember ) )
        {
            if (nCount == 1)
            {
                PARTY_ELEMENT* pMember = getPartyMemberInfo(0, nOutPartyIndex[0], nOutPartyMember[0]);

                if (pMember)
                {
                    m_nFocusID[0] = pMember->m_pMemberInfo->id;
                    std::string tempStr = KMsg::Make(KMsg::Get( RAIDER_MSG_BANISH_COMFIRM ), pName);
                    KWindowCollector::MBoxEx( tempStr, BANISH, (KWindowCollector::MBOXEX_CALLBACK)MBoxExCallBack, (char*)this, 
                                                KWindowCollector::MBOXEX_BOX_TYPE_YESNO | KWindowCollector::MBOXEX_BOX_TYPE_MODALLESS );
                }
            }
            else
            {
                KWindowCollector::MBox(KMsg::Get(RAIDER_MSG_BANISH_ONLY_ONE), MB_OK);
            }
        }
        else
        {
            KWindowCollector::MBox(KMsg::Get(RAIDER_MSG_BANISH_EMPTY), MB_OK);
        }
    }
    else if (stricmp(szName, "Secede") == 0)
    {
        // 탈퇴
        KWindowCollector::MBoxEx( std::string( KMsg::Get( RAIDER_MSG_SECEDE_COMFIRM ) ), SECEDE, (KWindowCollector::MBOXEX_CALLBACK)MBoxExCallBack, (char*)this, 
                                  KWindowCollector::MBOXEX_BOX_TYPE_YESNO | KWindowCollector::MBOXEX_BOX_TYPE_MODALLESS );
    }
    else if (stricmp(szName, "Disjoint") == 0)
    {
        // 해체
        KWindowCollector::MBoxEx( std::string( KMsg::Get( RAIDER_MSG_DISJOINT_COMFIRM ) ), DISJOINT, (KWindowCollector::MBOXEX_CALLBACK)MBoxExCallBack, (char*)this, 
                                  KWindowCollector::MBOXEX_BOX_TYPE_YESNO | KWindowCollector::MBOXEX_BOX_TYPE_MODALLESS );
    }
    else
        Close();
}

bool View_ARMY_LIST_RAIDERS::GetText(char OUT str[][MAX_PATH], int nSize, int& OUT nOutSize, int* OUT nOutPartyIndex, int* OUT nOutPartyMemeberIndex)
{
    int nEmpty = 0;
    int i = 0, j = 0;
    HyperElement::CList* pList = NULL;

    nOutSize = 0;    

    for (i = 0; i < MAX_RAIDER_ELEMENT; ++i)
    {
        pList = (HyperElement::CList*)m_pList[i];        

        // -1 이 아닐 때 선택된 요소에 값을 입력하고 총 수를 카운트 한다.
        if (pList->GetCurSel() != -1)
        {
            if (std::string(" ") == std::string(pList->GetSelText()) )
                nEmpty++;
                //break;

            strcpy( str[j], pList->GetSelText() );
            nOutPartyIndex[j] = i;
            nOutPartyMemeberIndex[j] = pList->GetCurSel();
            nOutSize++;
            j++;
        }
    }

    return (nOutSize != 0) && (nEmpty != 2);
}

void View_ARMY_LIST_RAIDERS::MBoxExCallBack(int nActType, bool nResult, char* pCaller)
{
    switch (nActType)
    {
    case BANISH:
        if (nResult)
        {
            // 추방 처리
            KSocket::WritePacketAutoCrc( C2S_EXILE_PLATOON, "d", ( (View_ARMY_LIST_RAIDERS*)pCaller )->getID(0) );
        }
        break;

    case SECEDE:
        if (nResult)
        {
            // 탈퇴 패킷 전송
            KSocket::WritePacketAutoCrc(C2S_LEAVE_PLATOON, "");
        }
        break;

    case DISJOINT:
        if (nResult)
        {
            // 해체 패킷 전송
            KSocket::WritePacketAutoCrc(C2S_LEAVE_ALL_PLATOON, "");
        }
        break;

    }
}

//---------------------------------------------------------------------------------------------------------------------------------------
// 공격대 개인 추가 스크립트 클래스 ( army_add_char_raiders.txt )
//---------------------------------------------------------------------------------------------------------------------------------------

void View_ARMY_ADD_CHAR_RAIDERS::OnInit()
{
    char num[10] = {0};
    std::string BtnName = "check";

    for (int i = 0; i < View_ARMY_LIST_RAIDERS::PARTY_QUANTITY; ++i)        
    {
        *(HyperElement::CCheckButton**)&m_pBtn[i] = (HyperElement::CCheckButton*) FindElement( std::string( BtnName + itoa(i + 1, num, 10)).c_str() );
    }

    nFocusBtn = nOldFocusBtn = -1;
}

void View_ARMY_ADD_CHAR_RAIDERS::OnUpdateBtn()
{
    HyperElement::CCheckButton* pBtn = NULL;

    for (int i = 0; i < View_ARMY_LIST_RAIDERS::PARTY_QUANTITY; ++i)
    {
        pBtn = (HyperElement::CCheckButton*)m_pBtn[i];
        pBtn->m_bCheck = false;

        if (i == nFocusBtn)
            pBtn->m_bCheck = true;
    }

    nOldFocusBtn = nFocusBtn;
    InvalidateRect();
}

void View_ARMY_ADD_CHAR_RAIDERS::OnFocus()
{
    HyperElement::CCheckButton* pBtn = NULL;

    for (int i = 0; i < View_ARMY_LIST_RAIDERS::PARTY_QUANTITY; ++i)
    {
        pBtn = (HyperElement::CCheckButton*)m_pBtn[i];

        if (pBtn && pBtn->m_bCheck && i != nFocusBtn)
        {
            nFocusBtn = i;
            break;
        }
    }
}


void View_ARMY_ADD_CHAR_RAIDERS::OnOK()
{
    // 리스트의 이름을 가져온다.
    HyperElement::CEdit* pName = (HyperElement::CEdit*) FindElement("name");

    if (pName)
    {
        char str[MAX_PATH] = {0};

        // 텍스트를 얻는다.
        pName->GetText(str, MAX_PATH);

        CGameTarget* pTarget = CGame_Character::FindCharacterName(str);

        if (pTarget && pTarget->m_byKind == CK_PLAYER) 
        {
            View_ARMY_LIST_RAIDERS::setID(0, pTarget->m_CharaterID);
            KSocket::WritePacketAutoCrc(C2S_ASK_PLATOON, "d", pTarget->m_CharaterID);
        }
        else if (NULL == pTarget)
            KGameSys::AddInfoMessage( KMsg::Get(255) );
    }

    Close();
}

void View_ARMY_ADD_CHAR_RAIDERS::OnPaint()
{
    OnFocus();

    if (nFocusBtn != -1 && nOldFocusBtn != nFocusBtn)
        OnUpdateBtn();

    CHyperView::OnPaint();
}

//---------------------------------------------------------------------------------------------------------------------------------------
// 공격대 일행 추가 스크립트 클래스 ( army_add_party_raiders.txt )
//---------------------------------------------------------------------------------------------------------------------------------------

void View_ARMY_ADD_PARTY_RAIDERS::OnOK()
{
    // 리스트의 이름을 가져온다.
    HyperElement::CEdit* pName = (HyperElement::CEdit*) FindElement("name");

    if (pName)
    {
        char str[MAX_PATH] = {0};

        // 텍스트를 얻는다.
        pName->GetText(str, MAX_PATH);

        CGameTarget* pTarget = CGame_Character::FindCharacterName(str);

        if (pTarget && pTarget->m_byKind == CK_PLAYER) 
        {
            View_ARMY_LIST_RAIDERS* pView = (View_ARMY_LIST_RAIDERS*)KWindowCollector::Find("army_list_raiders");
            if (pView)
                pView->setID(0, pTarget->m_CharaterID);

            KSocket::WritePacketAutoCrc(C2S_ASK_PARTY_IN_PLATOON, "d", pTarget->m_CharaterID);
        }
        else if (NULL == pTarget)
            KGameSys::AddInfoMessage( KMsg::Get(255) );
    }

    Close();
}

//---------------------------------------------------------------------------------------------------------------------------------------
// 팀 생성 스크립트 클래스 ( army_add_party_raiders.txt )
//---------------------------------------------------------------------------------------------------------------------------------------

int View_ARMY_LIST_TEAM::m_nFocusID[2] = { 0 };

void View_ARMY_LIST_TEAM::OnInit()
{    
    char num[10] = {0};
    std::string ListName = "team";
    HyperElement::CList** ppList = NULL;

    std::string tempListName;

    memset( m_pList, 0, sizeof(m_pList) );

    for (int i = 0; i < MAX_TEAM_ELEMENT; ++i)        
    {
        tempListName = ListName;
        tempListName += itoa(i + 1, num, 10);
        tempListName += "_";

        std::string tempListName2;

        for (int j = 0; j < MAX_RAIDER_ELEMENT; ++j)
        {
            ppList = (HyperElement::CList**)&m_pList[i][j];
            tempListName2 = tempListName;
            tempListName2 += itoa(j + 1, num, 10);

            *ppList = (HyperElement::CList*) FindElement( tempListName2.c_str() );
        }
    }

    UpdateData();
}

int View_ARMY_LIST_TEAM::getID(int nIndex)
{
    return m_nFocusID[nIndex];
}

void View_ARMY_LIST_TEAM::setID(int nIndex, int nCharID)
{
    m_nFocusID[nIndex] = nCharID;
}

void View_ARMY_LIST_TEAM::OnPosChange()
{
    // 현재 선택되어 있는 사람을 얻어 온다.
    int nCount = 0;
    char pName[MAX_TEAM_ELEMENT * MAX_RAIDER_ELEMENT][MAX_PATH] = {0};
    int nOutRaiderMember[MAX_TEAM_ELEMENT * MAX_RAIDER_ELEMENT] = { 0,};
    int nOutPartyIndex[MAX_TEAM_ELEMENT * MAX_RAIDER_ELEMENT] = { 0,};
    int nOutPartyMember[MAX_TEAM_ELEMENT * MAX_RAIDER_ELEMENT] = { 0,};
	PARTY_ELEMENT part[2];
	memset( part, 0, sizeof(part) );

    View_ARMY_LIST_RAIDERS::TempHuntGroupIndex temp[2];

    if ( GetText( pName, MAX_PATH, nCount, nOutRaiderMember, nOutPartyIndex, nOutPartyMember ) && nCount == 2 )
    {
        // 2개의 id를 얻는다.
        int nId[2] = { 0 };

        for (int i = 0; i < 2; ++i)
        {
            PARTY_ELEMENT* pEle = View_ARMY_LIST_RAIDERS::getPartyMemberInfo(nOutRaiderMember[i], nOutPartyIndex[i], nOutPartyMember[i]);

            if (pEle)
            {
                temp[i].nId = pEle->m_pMemberInfo->id;
            }

            temp[i].m_nPrivateIdx = nOutPartyMember[i] + 1;
            temp[i].m_nPartyIdx = nOutPartyIndex[i] + 1;
            temp[i].m_nPlatoonIdx = nOutRaiderMember[i] + 1;
        }

        if (temp[0].nId == 0)
            std::swap(temp[0], temp[1]);

        m_nFocusID[0] = temp[0].nId;
        m_nFocusID[1] = temp[1].nId;

        // 현재 교환 패킷이 없어져서 막는다.
        //KSocket::WritePacketAutoCrc( C2S_EXCHANGE_PLAYERS_COMPANY, "m", &temp, sizeof(temp) );
    }
    else if (nCount == 0 || nCount == 2)
        KWindowCollector::MBox(KMsg::Get(TEAM_MSG_SWAP_EMPTY), MB_OK);
    else
        KWindowCollector::MBox(KMsg::Get(TEAM_MSG_SWAP_3_SELECTION), MB_OK);
}

void View_ARMY_LIST_TEAM::OnBanish()
{
    // 추방 처리 ( 자기 자신이 추방 당했을 때 )
    g_pGroupMgr->deleteTeam();
	KPartySystem::m_nPartyType &= (~KPartySystem::TEAM);
    KWindowCollector::CloseReservation("army_list_team");

    //m_vParty.clear();
    KWindowCollector::CloseReservation( "partysmall");
}

void View_ARMY_LIST_TEAM::OnSecede()
{
    // 탈퇴 처리
    g_pGroupMgr->deleteTeam();
	KPartySystem::m_nPartyType &= (~KPartySystem::TEAM);
    KWindowCollector::CloseReservation("army_list_team");

    //m_vParty.clear();
    KWindowCollector::CloseReservation( "partysmall");
}

void View_ARMY_LIST_TEAM::OnDisjoint()
{
    // 해체 처리
    g_pGroupMgr->deleteTeam();
	KPartySystem::m_nPartyType &= (~KPartySystem::TEAM);
    KWindowCollector::CloseReservation("army_list_team");
    
    //m_vParty.clear();
    KWindowCollector::CloseReservation( "partysmall");
}

void View_ARMY_LIST_TEAM::OnPaint()
{
    if ( g_pGroupMgr->isUpdateNotifier() )
    {
        UpdateData();
        g_pGroupMgr->offNotifier();
    }

    CHyperView::OnPaint();
}


void View_ARMY_LIST_TEAM::UpdateData()
{
    HyperElement::CList* pList = NULL;

    // 공대 설정
    GROUP_INFO* pGI = g_pGroupMgr->getEditGroup();
    *pGI = CGroupMgr::DEFAULT_GROUP;
	PARTY_ELEMENT* pPartyElement = NULL;

    for (int i = 0; i < MAX_TEAM_ELEMENT; ++i)
    {
        pGI->nRaiderIndex = i;

        for (int j = 0; j < MAX_RAIDER_ELEMENT; ++j)
        {
			pList = (HyperElement::CList*)m_pList[i][j];
			pGI->nPartyIndex = j;

			if (pList)
			{
				pList->AllClear();

				for (int k = 0; k < MAX_PARTY_ELEMENT; ++k)
				{
					g_pGroupMgr->setEditGroupUnique(RTTI_ELEMENT_PARTY, k);
					pPartyElement = (PARTY_ELEMENT*)g_pGroupMgr->getElement();

					if (pPartyElement)
					{
						pList->AddString( pPartyElement->m_pMemberInfo->name.c_str(), RGB(255, 255, 255) );
					}
					else
					{
						pList->AddString( " ", RGB(255, 255, 255) );	
					}
				}
			}
        }
    }

    // 자신의 권한에 따라 버튼을 활성, 비활성 시킨다.
    SetBtn();

    // 화면 갱신
    refresh();
}

void View_ARMY_LIST_TEAM::SetBtn()
{
    const int BTN_SIZE = 4;
    std::string btnName[BTN_SIZE] = { "PartyInvite", "RaiderInvite", "Banish", "Disjoint" };

    // 자신의 요소를 찾는다.
    PARTY_ELEMENT* pPartyEle = g_pGroupMgr->getElementFromId(CGame_Character::m_Master->m_CharaterID);

    // 자신이 팀장이 아닐 때 추방, 해체, 초대를 막는다.
    for (int i = 0; i < BTN_SIZE; ++i)
    {
        // 해당 버튼을 찾아 없애 준다.
        HyperElement::CButton* pBtn = (HyperElement::CButton*) FindElement( btnName[i].c_str() );

        // 디저블 시킨다.
        if (pBtn)
        {
            if (pPartyEle)
                pBtn->m_bDisabled = !(pPartyEle->m_nAuthority & TEAM_MASTER);
            else
                pBtn->m_bDisabled = true;
        }
    }

    // 현재 무조건 교환을 막는다.
    HyperElement::CButton* pBtn = (HyperElement::CButton*) FindElement("PosChange");

    if (pBtn)
        pBtn->m_bDisabled = true;
}

void View_ARMY_LIST_TEAM::OnSendCreateTeam()
{
    CRaider* pRaider = g_pGroupMgr->getRaider();

    if (pRaider)
    {
        // 전체 공대원 수 체크
        if ( (int)pRaider->getSizePartyMember() < (g_pGroupMgr->getMaxSizePartyMember() * g_pGroupMgr->getMaxSizeRaiderMember()) )
        {
            KWindowCollector::MBox(KMsg::Get(TEAM_MSG_NOT_FULL_RAIDER), MB_OK);
            return;
        }

        // 이미 팀일 경우
        if (KPartySystem::m_nPartyType == KPartySystem::TEAM)
        {
            KWindowCollector::MBox(KMsg::Get(TEAM_MSG_ALREADY_TEAM), MB_OK);
            return;
        }

        // 팀 생성 요청 패킷
        KSocket::WritePacketAutoCrc(C2S_UPGRADE_PLATOON_BY_COMPANY, "");
    }
	else
		KWindowCollector::MBox(KMsg::Get(TEAM_MSG_NOT_RAIDER), MB_OK);
}

void View_ARMY_LIST_TEAM::OnPostCreateTemm()
{
    // 공격대 상태라면 공격대 상태를 뺀다.
    KPartySystem::m_nPartyType &= (~KPartySystem::RAIDER);

    // 팀 상태로 변경
	KPartySystem::m_nPartyType |= KPartySystem::TEAM;

    // 파티대 창 처리
    CHyperView* pViewParty = KWindowCollector::Find("party");

    if (pViewParty)
    {
        KWindowCollector::CloseReservation(pViewParty);
        KWindowCollector::LoadAndFind("army_list_team");
    }

    // 팀창 처리
    CHyperView* pViewRaider = KWindowCollector::Find("army_list_raiders");

    if (pViewRaider)
    {
        KWindowCollector::CloseReservation(pViewRaider);
        KWindowCollector::LoadAndFind("army_list_team");
    }


    // 현재 내역을 업데이트 하도록 한다.
    g_pGroupMgr->onNotifier();
}

char* View_ARMY_LIST_TEAM::OnMessage(char* p, int nMsg)
{
    if ( !(KPartySystem::m_nPartyType & KPartySystem::TEAM) )
        return p;

    const char* pName = NULL;
    int nClientMsg = -1;

    switch (nMsg)
    {
    //case MSG_NOT_COMPANY_LESS_MEM:                          // "팀으로 전환하기 위한 인원이 부족합니다."
    //    nClientMsg = TEAM_MSG_NOT_FULL_RAIDER;
    //    break;
    case MSG_JOINED_IN_COMPANY:                             // "팀에 합류하셨습니다."
        nClientMsg = TEAM_MSG_INVATE_MEMBER_OK;        
        break;

    case MSG_COMPANY_IS_FULL:                               // "더이상 팀에 가입할 수 없습니다."
        nClientMsg = TEAM_MSG_INVATE_MEMBER_FULL_PARTY;

        {
            int nCharID = getID(0);
            CGameTarget* pTarget = CGame_Character::FindCharacter(nCharID);
            if (pTarget && pTarget->m_byKind == CK_PLAYER) 
            {
                pName = pTarget->m_pCharaterName;
            }
        }
        break;   

    case MSG_LACK_SPACE_COMPANY:                            // "공격대내 공간이 부족하여 파티를 초대할 수 없습니다. 파티초대를 위해서는 공격대내 파티 한 개 이상 비워두어야 합니다."
        nClientMsg = TEAM_MSG_INVATE_RAIDER_FULL_PARTY;
        break;
    case MSG_LACK_MAN_COMPANY:                              //  "해당 공격대는 공격대원이 6명이 되지 않기 때문에 정상적인 공격대 초대가 불가능 합니다."
        nClientMsg = TEAM_MSG_INVATE_RAIDER_NOT_FULL_MEMBER;
        break;
    case MSG_THIS_NOT_PLATOON_HEAD:                         //  "공격대 초대는 공격대장의 이름으로만 할 수 있습니다. 확인 후 다시 초대해 주십시오."
        nClientMsg = TEAM_MSG_INVATE_RAIDER_NOT_LEADER;
        break;
    case MSG_NOT_EXISTENT_PLATOON:                          //  "공격대 초대는 공격대를 대상으로 하여야 합니다. 1인의 초대는 개인초대를 이용하십시오."
        nClientMsg = TEAM_MSG_INVATE_RAIDER_NOT_EXIST;
        break;

    case MSG_LEFT_COMPANY:                                  // "팀에서 탙퇴하였습니다." < - 자신에게
        nClientMsg = TEAM_MSG_SECEDE_SUCCESS;
        OnSecede();
        break;
	case MSG_LEFT_ALL_COMPANY:
    case MSG_END_COMPANY:                                   // "팀이 해산되었습니다."
        nClientMsg = TEAM_MSG_DISJOINT_SUCCESS;
		OnDisjoint();
        break;
    case MSG_EXILED_FROM_COMPANY:                           // "팀에서 추방되었습니다." < - 추방 당사자에게
        nClientMsg = TEAM_MSG_BANISH_U_OK;
		OnBanish();
        break;

    case MSG_BECOME_COMPANY_HEAD:                           // "팀장이 되었습니다."
        {     
            if (CGame_Character::m_Master)
            {
                nClientMsg = TEAM_MSG_COMMON_LEADER;

                // 팀 장 권한을 준다.
                PARTY_ELEMENT* pPartyEle = g_pGroupMgr->getElementFromId(CGame_Character::m_Master->m_CharaterID);
                if (pPartyEle)
                {
                    pPartyEle->m_nAuthority |= TEAM_MASTER;
                    g_pGroupMgr->onNotifier();
                }
            }
        }
        break;
    case MSG_NO_RIGHT_OF_COMPANY_HEAD:                      // "팀 신청의 의사를 표시할 권한을 가지고 있지 않습니다."
        nClientMsg = TEAM_MSG_COMMON_FAIL;
        break;
    case MSG_NO_COMPANY_WITHENEMY:                          // "전장 참여 중 일 때 에는 상대편과 팀이 불가능 합니다."
        nClientMsg = TEAM_MSG_COMMON_EVENT;
        break;
    case MSG_NOT_READY_TO_COMPANY:                          // "대결 상태의 대상에게는 팀신청이 불가능합니다"
        nClientMsg = TEAM_MSG_COMMON_PVP;
        break;
    }

    if (nClientMsg != -1)
    {
        if (pName)
            KGameSys::AddInfoMessage(KMsg::Make(nClientMsg, pName).c_str(), KGameSys::TEXTCOLOR_INFOMSG);
        else
            KGameSys::AddInfoMessage(KMsg::Get(nClientMsg), KGameSys::TEXTCOLOR_INFOMSG);
    }

    return p;
}

char* View_ARMY_LIST_TEAM::OnMessageV(char* p, int nMsg)
{
    if ( !(KPartySystem::m_nPartyType & KPartySystem::TEAM) )
        return p;

	char pTemp[50] = {0};
    char* pName = NULL;
    int nClientMsg = -1;

    switch (nMsg)
    {
    case MSG_LEFT_COMPANY:
	case MSG_EXILED_FROM_COMPANY:
		{
			int nId = 0;
			p = ReadPacket(p, "d", &nId);
			GROUP_INFO gi;
			PARTY_ELEMENT* pEle = g_pGroupMgr->getElementFromId(nId, &gi);

			if (pEle)
			{
				strcpy(pTemp, pEle->m_pMemberInfo->name.c_str() );
				pName = pTemp;
				*(g_pGroupMgr->getEditGroup()) = gi;
				g_pGroupMgr->deleteElement();

				switch (nMsg)
				{
				case MSG_LEFT_COMPANY:
					nClientMsg = TEAM_MSG_SECEDE_OK;
					break;
				case MSG_EXILED_FROM_COMPANY:
					nClientMsg = TEAM_MSG_BANISH_SUCCESS;
                    View_ARMY_LIST_TEAM* pView = (View_ARMY_LIST_TEAM*)KWindowCollector::Find("army_list_team");
                    if (pView)
                    {
                        HyperElement::CList* pList = (HyperElement::CList*)pView->m_pList[gi.nRaiderIndex][gi.nPartyIndex];
                        if (pList)
                            pList->SetCurSel(-1);
                    }
					break;
				}
			}
		}
		break;
    case MSG_ASK_JOIN_COMPANY_GROUP:
    case MSG_REJECT_PLATOON_GROUP_JOIN:
    case MSG_ASK_JOIN_COMPANY:    
    case MSG_REJECT_JOIN_COMPANY:
    case MSG_JOINED_IN_OTHER_COMPANY:
    case MSG_JOINED_PLATOON_GROUP:
        {
            p = ReadPacket(p, "s", &pName);

            switch (nMsg)
            {
            case MSG_ASK_JOIN_COMPANY:                      // "%1님께 공격대 합류를 신청했습니다."
                nClientMsg = TEAM_MSG_INVATE_MEMBER_SEND;
                break;
            case MSG_REJECT_PLATOON_GROUP_JOIN:             // "%1가 팀 합류를 거절하였습니다."
                nClientMsg = TEAM_MSG_INVATE_MEMBER_REJECT;
                break;
            case MSG_REJECT_JOIN_COMPANY:                   // "%1님의 공격대대 신청을 거절 하셨습니다."
                nClientMsg = TEAM_MSG_INVATE_MEMBER_REJECT;
                break;
            case MSG_JOINED_IN_OTHER_COMPANY:               // "%1님께서는 이미 다른 팀에 합류하여 있습니다."
                nClientMsg = TEAM_MSG_INVATE_MEMBER_OTHER_PARTY;
                break;
            case MSG_ASK_JOIN_COMPANY_GROUP:                // "%1님께 팀 합류를 신청했습니다."
                nClientMsg = TEAM_MSG_INVATE_RAIDER_SEND;
                break;
            case MSG_JOINED_PLATOON_GROUP:                  // "%1의 팀으로 합류하였습니다. 'P'버튼으로 팀 정보를 열람할 수 있습니다."
                nClientMsg = TEAM_MSG_INVATE_RAIDER_OK;
                break;
            }
        }
        break;

	case MSG_JOINED_IN_COMPANY:
		{
			View_ARMY_LIST_RAIDERS::MEMBER_INFO tempInfo;
			p = View_ARMY_LIST_RAIDERS::GetMemberInfo(p, &tempInfo, View_ARMY_LIST_RAIDERS::FLAG_MEMBER_INDEX | 
                                                                    View_ARMY_LIST_RAIDERS::FLAG_PARTY_INDEX |
                                                                    View_ARMY_LIST_RAIDERS::FLAG_RAIDER_INDEX
                                                                    );
			View_ARMY_LIST_RAIDERS::SetMemberInfo(&tempInfo);
                        
			nClientMsg = TEAM_MSG_INVATE_MEMBER_SUCCESS;
			pName = (char*)tempInfo.strName;
		}
		break;
    }

    if (nClientMsg != -1)
    {
        if (pName)
            KGameSys::AddInfoMessage(KMsg::Make(nClientMsg, pName).c_str(), KGameSys::TEXTCOLOR_INFOMSG);
        else
            KGameSys::AddInfoMessage(KMsg::Get(nClientMsg), KGameSys::TEXTCOLOR_INFOMSG);
    }

    return p;
}

char* View_ARMY_LIST_TEAM::OnMessageEx(char* p, int nMsg)
{
    if ( !(KPartySystem::m_nPartyType & KPartySystem::TEAM) )
        return p;

    char pTemp[50] = {0};
    char* pName = NULL;
    int nClientMsg = -1;

    switch (nMsg)
    {
    case MSG_UPGRADE_PLATOON_BY_COMPANY:
        nClientMsg = TEAM_MSG_SUCCESS_TEAM_MAKE;
        break;
    case MSG_NOT_ZONE_JOIN_COMPANY:                         // "제사장에 탑 10층에 위치하여야 합니다. 확인 후 다시 시도해 주십시오."
        nClientMsg = TEAM_MSG_NOT_FULL_POSTION;
        break;
    }

    if (nClientMsg != -1)
    {
        if (pName)
            KGameSys::AddInfoMessage(KMsg::Make(nClientMsg, pName).c_str(), KGameSys::TEXTCOLOR_INFOMSG);
        else
            KGameSys::AddInfoMessage(KMsg::Get(nClientMsg), KGameSys::TEXTCOLOR_INFOMSG);
    }

    return p;
}


void View_ARMY_LIST_TEAM::OnLink(LPCSTR szName, lisp::var varParameter)
{ 
    if (stricmp(szName, "CharInvite") == 0)
    {
        // 개인 추가
        KWindowCollector::LoadAndFind("army_add_char_team");
    }
    else if (stricmp(szName, "RaiderInvite") == 0)
    {
        // 공대 추가
        //KWindowCollector::LoadAndFind("army_add_raider_team");
        // 공격 대장 목록 요청
        KSocket::WritePacketAutoCrc(C2S_ASK_PLATOON_HEAD_LIST, "");
    }
    else if (stricmp(szName, "PartyInvite") == 0)
    {
        // 위치 변경 -> 파티 초대로 변경
        //OnPosChange();
        KWindowCollector::LoadAndFind("army_add_party_team");
    }
    else if (stricmp(szName, "Banish") == 0)
    {
        // 추방
        int nCount = 0;
        char pName[MAX_RAIDER_ELEMENT][MAX_PATH] = {0};
        int nOutRaiderMember[MAX_RAIDER_ELEMENT * MAX_PARTY_ELEMENT] = { 0,};
        int nOutPartyIndex[MAX_RAIDER_ELEMENT * MAX_PARTY_ELEMENT] = { 0,};
        int nOutPartyMember[MAX_RAIDER_ELEMENT * MAX_PARTY_ELEMENT] = { 0,};

        if ( GetText( pName, MAX_PATH, nCount, nOutRaiderMember, nOutPartyIndex, nOutPartyMember ) )
        {
            if (nCount == 1)
            {
                PARTY_ELEMENT* pMember = View_ARMY_LIST_RAIDERS::getPartyMemberInfo(nOutRaiderMember[0], nOutPartyIndex[0], nOutPartyMember[0]);

                if (pMember)
                {
                    m_nFocusID[0] = pMember->m_pMemberInfo->id;
                    std::string tempStr = KMsg::Make(KMsg::Get( TEAM_MSG_BANISH_COMFIRM ), pName);
                    KWindowCollector::MBoxEx( tempStr, BANISH, (KWindowCollector::MBOXEX_CALLBACK)MBoxExCallBack, (char*)this, 
                        KWindowCollector::MBOXEX_BOX_TYPE_YESNO | KWindowCollector::MBOXEX_BOX_TYPE_MODALLESS );
                }
            }
            else
            {
                KWindowCollector::MBox(KMsg::Get(View_ARMY_LIST_RAIDERS::RAIDER_MSG_BANISH_ONLY_ONE), MB_OK);
            }
        }
        else
        {
            KWindowCollector::MBox(KMsg::Get(View_ARMY_LIST_RAIDERS::RAIDER_MSG_BANISH_EMPTY), MB_OK);
        }
    }
    else if (stricmp(szName, "Secede") == 0)
    {
        // 탈퇴
        KWindowCollector::MBoxEx( std::string( KMsg::Get( TEAM_MSG_SECEDE_COMFIRM ) ), SECEDE, (KWindowCollector::MBOXEX_CALLBACK)MBoxExCallBack, (char*)this, 
            KWindowCollector::MBOXEX_BOX_TYPE_YESNO | KWindowCollector::MBOXEX_BOX_TYPE_MODALLESS );
    }
    else if (stricmp(szName, "Disjoint") == 0)
    {
        // 해체
        KWindowCollector::MBoxEx( std::string( KMsg::Get( TEAM_MSG_DISJOINT_COMFIRM ) ), DISJOINT, (KWindowCollector::MBOXEX_CALLBACK)MBoxExCallBack, (char*)this, 
            KWindowCollector::MBOXEX_BOX_TYPE_YESNO | KWindowCollector::MBOXEX_BOX_TYPE_MODALLESS );
    }
    else
        Close();
}

bool View_ARMY_LIST_TEAM::GetText(char OUT str[][MAX_PATH], int nSize, int& OUT nOutSize, int* OUT nOutRaiderIndex, int* OUT nOutPartyIndex, int* OUT nOutPartyMemeberIndex)
{
    int nEmpty = 0;
    int k = 0;
    HyperElement::CList* pList = NULL;

    nOutSize = 0;

    for (int i = 0; i < MAX_TEAM_ELEMENT; ++i)
    {
        for (int j = 0; j < MAX_RAIDER_ELEMENT; ++j)
        {
            pList = (HyperElement::CList*)m_pList[i][j];

            // -1 이 아닐 때 선택된 요소에 값을 입력하고 총 수를 카운트 한다.
            if (pList->GetCurSel() != -1)
            {
                if ( std::string(" ") == std::string(pList->GetSelText()) )
                    nEmpty++;

                strcpy( str[k], pList->GetSelText() );
                nOutRaiderIndex[k] = i;
                nOutPartyIndex[k] = j;
                nOutPartyMemeberIndex[k] = pList->GetCurSel();
                k++;
                nOutSize++;
            }
        }
    }

    return (nOutSize != 0) && (nEmpty != 2);
}

void View_ARMY_LIST_TEAM::MBoxExCallBack(int nActType, bool nResult, char* pCaller)
{
    switch (nActType)
    {
    case BANISH:
        if (nResult)
        {
            // 추방 처리
            KSocket::WritePacketAutoCrc( C2S_EXILE_COMPANY, "d", ( (View_ARMY_LIST_TEAM*)pCaller )->getID(0) );
        }
        break;

    case SECEDE:
        if (nResult)
        {
            // 탈퇴 패킷 전송
            KSocket::WritePacketAutoCrc(C2S_LEAVE_COMPANY, "");
        }
        break;

    case DISJOINT:
        if (nResult)
        {
			// 해체 패킷 전송
			KSocket::WritePacketAutoCrc(C2S_LEAVE_ALL_COMPANY, "");
        }
        break;

    }
}

//---------------------------------------------------------------------------------------------------------------------------------------
// 팀 개인 추가 스크립트 클래스 ( army_add_char_team.txt )
//---------------------------------------------------------------------------------------------------------------------------------------

void View_ARMY_ADD_CHAR_TEAM::OnInit()
{
    char num[10] = {0};
    std::string BtnName = "check";

    for (int i = 0; i < View_ARMY_LIST_TEAM::TEAM_QUANTITY; ++i)        
    {
        *(HyperElement::CCheckButton**)&m_pBtn[i] = (HyperElement::CCheckButton*) FindElement( std::string( BtnName + itoa(i + 1, num, 10)).c_str() );
    }

    // 현재 컨트롤을 캡춰하고 타 컨트롤이 캡춰하지 못하도록 잠근다.
    SetCapture();
    Control::CContext::LockCapture();

    nFocusBtn = nOldFocusBtn = -1;
}

void View_ARMY_ADD_CHAR_TEAM::OnDelete()
{
    // 잠금을 풀어준다.
    Control::CContext::UnlockCapture();
}

void View_ARMY_ADD_CHAR_TEAM::OnUpdateBtn()
{
    HyperElement::CCheckButton* pBtn = NULL;

    for (int i = 0; i < View_ARMY_LIST_TEAM::TEAM_QUANTITY; ++i)
    {
        pBtn = (HyperElement::CCheckButton*)m_pBtn[i];
        pBtn->m_bCheck = false;

        if (i == nFocusBtn)
            pBtn->m_bCheck = true;
    }

    nOldFocusBtn = nFocusBtn;
    InvalidateRect();
}

void View_ARMY_ADD_CHAR_TEAM::OnFocus()
{
    HyperElement::CCheckButton* pBtn = NULL;

    for (int i = 0; i < View_ARMY_LIST_TEAM::TEAM_QUANTITY; ++i)
    {
        pBtn = (HyperElement::CCheckButton*)m_pBtn[i];

        if (pBtn && pBtn->m_bCheck && i != nFocusBtn)
        {
            nFocusBtn = i;
            break;
        }
    }
}

void View_ARMY_ADD_CHAR_TEAM::OnOK()
{
    // 리스트의 이름을 가져온다.
    HyperElement::CEdit* pName = (HyperElement::CEdit*) FindElement("name");

    if (pName)
    {
        char str[MAX_PATH] = {0};

        // 텍스트를 얻는다.
        pName->GetText(str, MAX_PATH);

        CGameTarget* pTarget = CGame_Character::FindCharacterName(str);
        if (pTarget && pTarget->m_byKind == CK_PLAYER) 
        {
            View_ARMY_LIST_RAIDERS* pView = (View_ARMY_LIST_RAIDERS*)KWindowCollector::Find("army_list_team");
            if (pView)
                pView->setID(0, pTarget->m_CharaterID);

            KSocket::WritePacketAutoCrc(C2S_ASK_COMPANY, "d", pTarget->m_CharaterID);
        }
        else if (NULL == pTarget)
            KGameSys::AddInfoMessage( KMsg::Get( 255) );
    }

    Close();
}

void View_ARMY_ADD_CHAR_TEAM::OnPaint()
{
    OnFocus();

    if (nFocusBtn != -1 && nOldFocusBtn != nFocusBtn)
        OnUpdateBtn();

    CHyperView::OnPaint();
}

//---------------------------------------------------------------------------------------------------------------------------------------
// 팀 공격대 추가 스크립트 클래스 ( army_add_raider_team.txt )
//---------------------------------------------------------------------------------------------------------------------------------------

void View_ARMY_ADD_RAIDER_TEAM::OnInit()
{
    char num[10] = {0};
    std::string ListName = "list";

    memset( m_pList, 0, sizeof(m_pList) );

    for (int i = 0; i < LIST_QUANTITY; ++i)
    {
        *(HyperElement::CList**)&m_pList[i] = (HyperElement::CList*) FindElement( std::string( ListName + itoa(i + 1, num, 10) ).c_str() );
    }

    UpdataPartyMasterInfo();
}

void View_ARMY_ADD_RAIDER_TEAM::UpdataPartyMasterInfo()
{
    DrawPartyMasterInfo();
}

void View_ARMY_ADD_RAIDER_TEAM::OnOK()
{
    // 리스트의 이름을 가져온다.
    //HyperElement::CEdit* pName = (HyperElement::CEdit*) FindElement("name");

    //if (pName)
    //{
    //    char str[MAX_PATH] = {0};

    //    // 텍스트를 얻는다.
    //    pName->GetText(str, MAX_PATH);

    //    CGameTarget* pTarget = CGame_Character::FindCharacterName(str);

    //    if (pTarget && pTarget->m_byKind == CK_PLAYER) 
    //    {
    //        View_ARMY_LIST_RAIDERS* pView = (View_ARMY_LIST_RAIDERS*)KWindowCollector::Find("army_list_raiders");
    //        if (pView)
    //            pView->setID(0, pTarget->m_CharaterID);

    //        KSocket::WritePacketAutoCrc(C2S_ASK_PARTY_IN_PLATOON, "d", pTarget->m_CharaterID);
    //    }
    //    else if (NULL == pTarget)
    //        KGameSys::AddInfoMessage( KMsg::Get(255) );
    //}

    RAIDERS_MASTER_INFO* pInfo = NULL;

    if ( pInfo = GetPartyMasterInfo() )
    {
        KSocket::WritePacketAutoCrc(C2S_ASK_PLATOON_IN_COMPANY, "d", pInfo->nID);
    }

    Close();
}

char* View_ARMY_ADD_RAIDER_TEAM::ProcessPacket(char* p)
{
    int nCount = 0;
    RAIDERS_MASTER_INFO info;
    LPCTSTR pzName;

    p = ReadPacket(p, "b", &nCount);

    for (int i = 0; i < nCount; ++i)
    {
        p = ReadPacket(p, "ds", &info.nID, &pzName);
        info.strName = pzName;
        InsertPartyMasterInfo(info);
    }

    if (nCount)
    {
        UpdataPartyMasterInfo();
    }

    return p;
}

void View_ARMY_ADD_RAIDER_TEAM::DrawPartyMasterInfo()
{
    // 리스트 삽입
    if ( !m_vMasterInfo.empty() )
    {
        std::vector<RAIDERS_MASTER_INFO>::iterator it = m_vMasterInfo.begin();

        for ( ; it != m_vMasterInfo.end(); ++it)
        {
            AddString( LIST_NAME, it->strName.c_str() );
        }
    }
}

void View_ARMY_ADD_RAIDER_TEAM::InsertPartyMasterInfo(RAIDERS_MASTER_INFO& rhinfo)
{
    m_vMasterInfo.push_back(rhinfo);
}

void View_ARMY_ADD_RAIDER_TEAM::DeletePartyMasterInfo(LPCSTR pzName)
{
    if ( m_vMasterInfo.empty() )
        return;

    std::vector<RAIDERS_MASTER_INFO>::iterator it = m_vMasterInfo.begin();

    for ( ; it != m_vMasterInfo.end(); ++it)
    {
        if (it->strName == pzName)
        {
            m_vMasterInfo.erase(it);
            return;
        }
    }
}

void View_ARMY_ADD_RAIDER_TEAM::DeletePartyMasterInfo(int nID)
{
    if ( m_vMasterInfo.empty() )
        return;

    std::vector<RAIDERS_MASTER_INFO>::iterator it = m_vMasterInfo.begin();

    for ( ; it != m_vMasterInfo.end(); ++it)
    {
        if (it->nID == nID)
        {
            m_vMasterInfo.erase(it);
            return;
        }
    }
}

View_ARMY_ADD_RAIDER_TEAM::RAIDERS_MASTER_INFO* View_ARMY_ADD_RAIDER_TEAM::GetPartyMasterInfo(int nList)
{
    if ( m_vMasterInfo.empty() )
        return NULL;

    if (nList >= LIST_QUANTITY || m_pList[nList] == NULL)
        return NULL;

    return &m_vMasterInfo[ ( (HyperElement::CList*)m_pList[nList] )->GetCurSel() ];
}

void View_ARMY_ADD_RAIDER_TEAM::AddString(int nList, LPCTSTR pStr)
{
    if (nList >= LIST_QUANTITY || m_pList[nList] == NULL)
        return;

    ( (HyperElement::CList*)m_pList[nList] )->AddString(pStr, KGameSys::TEXTCOLOR_GENERAL);
}
