
//-------------------------------------------------------------------------
// 이관 비 동의자 스크립트 연동 클래스 (hell_lobby.txt)
//-------------------------------------------------------------------------

void View_Hell_Lobby::OnInit()
{
    char num[10] = {0};
    std::string ListName = "list";  
    std::string ChkBtnName = "chkbtn";
    std::string BtnName = "btn";

    memset( m_pList, 0, sizeof(m_pList) );
    memset( m_pChkBtn, 0, sizeof(m_pChkBtn) );
    memset( m_pBtn, 0, sizeof(m_pBtn) );

    for (int i = 0; i < LIST_QUANTITY; ++i)
    {
        *(HyperElement::CList**)&m_pList[i] = (HyperElement::CList*) FindElement( std::string( ListName + itoa(i + 1, num, 10) ).c_str() );
    }
    
    for (int i = 0; i < CHKBTN_QUANTITY; ++i)
    {
        *(HyperElement::CCheckButton**)&m_pChkBtn[i] = (HyperElement::CCheckButton*) FindElement( std::string( ChkBtnName + itoa(i + 1, num, 10) ).c_str() );
    }

    for (int i = 0; i < BTN_QUANTITY; ++i)
    {
        *(HyperElement::CButton**)&m_pBtn[i] = (HyperElement::CButton*) FindElement( std::string( BtnName + itoa(i + 1, num, 10) ).c_str() );
    }

    // 테스트용
    // 자신이 파티장인지 체크하여 
    // 파티장이 아니면 출발 버튼이 없고 해산이 탈퇴가 된다.
    if ( KPartySystem::IsPartyMaster() )
    //if (1)
    {
        SetShowBtn(BTN_START, true);
        SetShowBtn(BTN_SECESSION, false);
        SetShowBtn(BTN_READY_CANCEL, false);
        SetShowBtn(BTN_BANISH, true);

        // 테스트용
        // 처음 출발 버튼을 비 활성화 시킨다.
        SetBtn(BTN_START, true);
    }
    else
    {
        SetShowBtn(BTN_START, false);
        SetShowBtn(BTN_BREAKUP, false);
        SetShowBtn(BTN_SECESSION, true);
        SetShowBtn(BTN_READY_CANCEL, false);
        SetShowBtn(BTN_BANISH, false);
    }

    // 최초 등급을 설정 한다.
    //SetGrade( GetGrade(GetPartyLevel()), true );
    m_nDefaultGrade = -1;
    m_nState = STATE_DEFAULT;

    // 테스트용
    //SetDefaultGrade(2);
    
    // 최초 소생부 나눔을 끈다.
    SetChkBtn(CHKBTN_LIFT_DEVIDE, false);

    // 위치를 고정 시킨다.
    POINT pos;
    pos.x = KWindowCollector::GetViewWidth() - m_sizeWindow.cx -70;
    pos.y = KWindowCollector::GetViewHeight() - m_sizeWindow.cy -70;
    OnMove( pos);

    UpdataPartyInfo();
}

//-------------------------------------------------------------------------
// 도전 등급 관련
//-------------------------------------------------------------------------

void View_Hell_Lobby::SetGrade(int nGrade, bool bOnOff)
{
    // 체크 버튼과 등급은 동일하다.
    SetChkBtn(nGrade, bOnOff);
}

int View_Hell_Lobby::GetGrade(int nLevel)
{
    // 평균 레벨이 21 ~ 27 이면 1등급
    // 평균 레벨이 28 ~ 34 이면 2등급
    // 평균 레벨이 35 ~ 40 이면 3등급
    if (nLevel >= 21 && nLevel <= 27)
        return CHKBTN_GRADE1;
    else if (nLevel >= 28 && nLevel <= 34)
        return CHKBTN_GRADE2;
    else if (nLevel >= 35 && nLevel <= 40)
        return CHKBTN_GRADE3;

    return 0;
}

int View_Hell_Lobby::GetPartyLevel()
{
    int nLevel = 0;

    if ( !KPartySystem::m_vParty.empty() )
    {
        KPartySystem::t_party::iterator it = KPartySystem::m_vParty.begin();

        for ( ; it < m_vParty.end(); ++it)
        {
            nLevel += it->level;
        }
    }

    return nLevel == 0 ? 0 : nLevel / KPartySystem::m_vParty.size();
}

int View_Hell_Lobby::GetFocusGrade()
{
    for (int i = CHKBTN_GRADE1; i <= CHKBTN_GRADE3; ++i)
    {
        if ( m_pChkBtn[i] )
        {
            if ( ((HyperElement::CCheckButton*)m_pChkBtn[i])->m_bCheck )
                return i;
        }
    }

    return -1;
}

void View_Hell_Lobby::SetDefaultGrade(int nDefaultGrade)
{
    m_nDefaultGrade = nDefaultGrade;
    SetGrade(GetChkBtnGrade(m_nDefaultGrade), true);
}

int View_Hell_Lobby::GetChkBtnGrade(int nGrade)
{
    switch (nGrade)
    {
    case 1:
        return CHKBTN_GRADE1;
    case 2:
        return CHKBTN_GRADE2;
    case 3:
        return CHKBTN_GRADE3;
    }

    return -1;
}

//-------------------------------------------------------------------------
// 파티원 리스트 관련
//-------------------------------------------------------------------------

void View_Hell_Lobby::DrawPartyInfo()
{
    char num[10] = {0};
    std::string temp;

    // 모든 리스트 초기화
    InitPartyList();

    // 리스트 삽입
    if ( !m_vInfo.empty() )
    {
        std::vector<HELL_LOBBY_INFO>::iterator it = m_vInfo.begin();

        for ( ; it != m_vInfo.end(); ++it)
        {
            AddString( LIST_NAME, it->strName.c_str() );
            AddString( LIST_LEVEL, itoa(it->nLevel, num, 10) );
            AddString( LIST_CLASS, GetJob(it->nJob) );

            temp = itoa(it->nSuccess, num, 10);
            temp += "/";
            temp += itoa(it->nSuccess, num, 10);;
            AddString( LIST_SCORE, temp.c_str() );

            memset( num, 0, sizeof(num) );
            temp.clear();
        }
    }
}

void View_Hell_Lobby::InitPartyList()
{
    for (int i = 0; i < LIST_QUANTITY; ++i)
    {
        if (m_pList[i])
            ( (HyperElement::CList*)m_pList[i] )->AllClear();
    }
}

void View_Hell_Lobby::InsertPartyInfo(HELL_LOBBY_INFO& rhinfo)
{
    m_vInfo.push_back(rhinfo);
}

void View_Hell_Lobby::DeletePartyInfo(int nID)
{
    if ( m_vInfo.empty() )
        return;

    std::vector<HELL_LOBBY_INFO>::iterator it = m_vInfo.begin();

    for ( ; it != m_vInfo.end(); ++it)
    {
        if (it->nID == nID)
        {
            m_vInfo.erase(it);
            return;
        }
    }
}

View_Hell_Lobby::HELL_LOBBY_INFO* View_Hell_Lobby::GetPartyInfo(int nID)
{
    if ( m_vInfo.empty() )
        return NULL;

    std::vector<HELL_LOBBY_INFO>::iterator it = m_vInfo.begin();

    for ( ; it != m_vInfo.end(); ++it)
    {
        if (it->nID == nID)
            return &(*it);
    }

    return NULL;
}

View_Hell_Lobby::HELL_LOBBY_INFO* View_Hell_Lobby::GetPartyInfo()
{
    // 현재 선택된 것을 얻는다.
    HyperElement::CList* pList = (HyperElement::CList*)m_pList[LIST_NAME];

    if (pList)
    {
        int nSel = pList->GetCurSel();

        if (nSel != -1 && m_vInfo.size() > (size_t)nSel)
        {
            return &m_vInfo[nSel];
        }
    }

    return NULL;
}

LPCTSTR View_Hell_Lobby::GetJob(int nJob)
{
    switch (nJob)
    {
    case PC_KNIGHT:
        return KMsg::Get(23);
    case PC_MAGE:
        return KMsg::Get(24);
    case PC_ARCHER:
        return KMsg::Get(25);
    case PC_THIEF:
        return KMsg::Get(2000);
    }

    return "";
}

void View_Hell_Lobby::UpdataPartyInfo()
{
    // 현재 파티원을 싹 지우고
    // 새로이 파티원 정보를 입력한다.
    // 현재 전적 정보가 없으므로.. 패스. 향후 필요시 한다.

    //% 파티 정보 테스트 코드 시작
    //HELL_LOBBY_INFO test;
    //test.nID = 10;
    //test.nJob = PC_KNIGHT;
    //test.nLevel = 99;
    //test.nTotal = 1;
    //test.nSuccess = 1;
    //test.strName = "내가왕이다.";   
    //InsertPartyInfo(test);
    //test.nID = 11;
    //test.strName = "내가왕이다.2";
    //InsertPartyInfo(test);
    //DeletePartyInfo(10);
    //% 파티 정보 테스트 코드 끝

    // 파티에 없는 사람은 삭제 한다.
    for (std::vector<HELL_LOBBY_INFO>::iterator it = m_vInfo.begin(); it != m_vInfo.end(); )
    {
        if (KPartySystem::GetPartyMemberInfo(it->nID) == NULL)
        {
            it = m_vInfo.erase(it);
        }
        else
            ++it;
    }

    // 다시 그려 준다.
    DrawPartyInfo();
}

//-------------------------------------------------------------------------
// Element ( 요소 ) 관련
//-------------------------------------------------------------------------

void View_Hell_Lobby::InitGradeChkBtn()
{
    for (int i = CHKBTN_GRADE1; i <= CHKBTN_GRADE3; ++i)
    {
        SetChkBtn(i, false);
    }
}

int View_Hell_Lobby::GetFocusChkBtn(CControl* pFrom)
{
    for (int i = CHKBTN_LIFT_DEVIDE; i <= CHKBTN_GRADE3; ++i)
    {
        if ( m_pChkBtn[i] && (void*)pFrom == m_pChkBtn[i] )
            return i;
    }

    return -1;
}

int View_Hell_Lobby::GetFocusGradeBtn(CControl* pFrom)
{
    for (int i = BTN_START; i < BTN_QUANTITY; ++i)
    {
        if ( m_pBtn[i] && (void*)pFrom == m_pChkBtn[i] )
            return i;
    }

    return -1;
}


int View_Hell_Lobby::GetBackFocusGradeChkBtn(CControl* pFrom)
{
    int nNowFocus = GetFocusChkBtn(pFrom);

    for (int i = CHKBTN_GRADE1; i <= CHKBTN_GRADE3; ++i)
    {
        if ( m_pChkBtn[i] && nNowFocus != i)
        {
            if ( ((HyperElement::CCheckButton*)m_pChkBtn[i])->m_bCheck != 0 )
                return i;
        }
    }

    return -1;
}

void View_Hell_Lobby::SetChkBtn(int nChkBtn, bool bCheck)
{
    if (nChkBtn >= CHKBTN_QUANTITY || m_pChkBtn[nChkBtn] == NULL)
        return;

    ( (HyperElement::CCheckButton*)m_pChkBtn[nChkBtn] )->m_bCheck = bCheck;
    ( (HyperElement::CCheckButton*)m_pChkBtn[nChkBtn] )->m_pView->InvalidateRect();
}

bool View_Hell_Lobby::GetChkBtn(int nChkBtn)
{
    if (nChkBtn >= CHKBTN_QUANTITY || m_pChkBtn[nChkBtn] == NULL)
        return false;

    return ((HyperElement::CCheckButton*)m_pChkBtn[nChkBtn])->m_bCheck != 0;    
}

void View_Hell_Lobby::SetBtn(int nBtn, bool bEnable)
{
    if (nBtn >= BTN_QUANTITY || m_pBtn[nBtn] == NULL)
        return;

    ( (HyperElement::CButton*)m_pBtn[nBtn] )->OnMouseLeave();
    ( (HyperElement::CButton*)m_pBtn[nBtn] )->m_bDisabled = !bEnable;
    ( (HyperElement::CButton*)m_pBtn[nBtn] )->m_pView->InvalidateRect();    
}

void View_Hell_Lobby::SetShowBtn(int nBtn, bool bEnable)
{
    if (nBtn >= BTN_QUANTITY || m_pBtn[nBtn] == NULL)
        return;

    ( (HyperElement::CButton*)m_pBtn[nBtn] )->m_bShow = bEnable;
    ( (HyperElement::CButton*)m_pBtn[nBtn] )->m_bDisabled = !bEnable;    
}

bool View_Hell_Lobby::GetBtn(int nBtn)
{
    if (nBtn >= BTN_QUANTITY || m_pBtn[nBtn] == NULL)
        return false;

    return !( (HyperElement::CButton*)m_pBtn[nBtn] )->m_bDisabled;
}

void View_Hell_Lobby::AddString(int nList, LPCTSTR pStr)
{
    if (nList >= LIST_QUANTITY || m_pList[nList] == NULL)
        return;

    ( (HyperElement::CList*)m_pList[nList] )->AddString(pStr, KGameSys::TEXTCOLOR_GENERAL, false, true);
}

//-------------------------------------------------------------------------
// 메시지 관련
//-------------------------------------------------------------------------

void View_Hell_Lobby::OnMessage(int nType, CControl* pFrom)
{
    switch (nType)
    {
    case CM_LIST_SELCHANGE:
        {
            int nFocus = ( (CControlEx::CListBox*)pFrom )->GetCurSel();

            for (int i = 0; i < LIST_QUANTITY; ++i)
            {
                HyperElement::CList* pList = (HyperElement::CList*)m_pList[i];

                if (pList)
                    pList->SetCurSel(nFocus);
            }
        }
        break;

    case CM_LIST_DBCLICK:
        break;

    case CM_CHECKBUTTON_CLICK_EX:
        {
            // 테스트용
            // 파티장이 아닐 경우 현재 상태를 변경 할 수 없다.
            if (KPartySystem::IsPartyMaster() == false)
            //if (0)
            {
                int nFocus = GetFocusChkBtn(pFrom);
                SetChkBtn( nFocus, !GetChkBtn(nFocus) );
                break;
            }

            // 준비 상태 일때에는 기능을 막는다.
            if (m_nState == STATE_READY)
                break;

            // 소생부 공유 클릭시
            if ( (void*)pFrom == m_pChkBtn[CHKBTN_LIFT_DEVIDE] )
            {
                if (GetChkBtn(CHKBTN_LIFT_DEVIDE) == true)
                {
                    // 일딴 체크를 해제 하고
                    SetChkBtn(CHKBTN_LIFT_DEVIDE, false);
                    // 메시지를 뿌린다.
                    KWindowCollector::MBoxEx(   std::string( KMsg::Get(MSG_LIFT_DEVIDE) ), CHKBTN_LIFT_DEVIDE, 
                                                (KWindowCollector::MBOXEX_CALLBACK)MBoxExCallBack, (char*)this,
                                                KWindowCollector::MBOXEX_BOX_TYPE_YESNO | KWindowCollector::MBOXEX_BOX_TYPE_MODALLESS );
                }              
                else
                {
                    // Off 처리
                    OnClickDevideLife();
                }
            }
            // 도전 등급 클릭 시
            else
            {
                // 파티의 기본 등급을 체크 하여 기본 등급으로 옮긴 다면 메시지를 뿌리지 않고 
                // 그렇지 않다면 메시지를 출력
                //int nDefaultGrade = GetGrade( GetPartyLevel() );
                int nDefaultGrade = GetChkBtnGrade(m_nDefaultGrade);

                // 현재 On 되어 있는 포커스를 찾는다.
                int nNowFocus = GetFocusChkBtn(pFrom);
                // 이전 포커스를 끄고 현재 포커스를 켠다.
                int nBackFocus = GetBackFocusGradeChkBtn(pFrom);
                // 이전 포커스가 없다면 현재와 같다.
                nBackFocus = (nBackFocus == -1 ? nNowFocus : nBackFocus);

                // 현재 선택 된 것이 디폴트 등급이 아니라면 응답을 요청 한다.
                if (nNowFocus != nBackFocus && nDefaultGrade != nNowFocus)
                {
                    // 일딴 현재 체크를 해제 하고
                    SetChkBtn(nNowFocus, false);
                    // 메시지를 뿌린다.
                    KWindowCollector::MBoxEx(   std::string( KMsg::Get(MSG_GRADE) ), nNowFocus, 
                                                (KWindowCollector::MBOXEX_CALLBACK)MBoxExCallBack, (char*)this,
                                                KWindowCollector::MBOXEX_BOX_TYPE_YESNO | KWindowCollector::MBOXEX_BOX_TYPE_MODALLESS );
                }
                else
                {
                    // 이전과 현재가 다르다면 이전꺼를 끈다
                    if (nNowFocus != nBackFocus)
                    {
                        SetChkBtn(nBackFocus, false);
                        OnClickGrade();
                    }

                    // 무조건 켠다.
                    SetChkBtn(nNowFocus, true);
                }
            }
        }
        break;
    }   
}

void View_Hell_Lobby::OnLink(LPCSTR szName, lisp::var varParameter)
{
    if (stricmp(szName, "btn1") == 0)
    {
        OnClickStart();
    }
    else if (stricmp(szName, "btn2") == 0)
    {
        OnClickBreakUp();
    }
    else if (stricmp(szName, "btn3") == 0)
    {
        OnClickSecession();
    }
    else if (stricmp(szName, "btn4") == 0)
    {
        OnClickReadyCancel();
    }
    else if (stricmp(szName, "btn5") == 0)
    {
        OnClickBanish();
    }
    else
    {
        KHyperView::OnLink(szName, varParameter);
    }
}

void View_Hell_Lobby::OnClickStart()
{
    // 레디 처리
    OnSendReady();

    // 테스트용
    //OnRecvReady(NULL);

    //Close();
}

void View_Hell_Lobby::OnClickBreakUp()
{
    // 해산 클릭 처리
    OnSendBreakUp();
    Close();
}

void View_Hell_Lobby::OnClickSecession()
{    
    // 탈퇴 클릭 처리
    OnSendSecession();
    Close();
}

void View_Hell_Lobby::OnClickReadyCancel()
{
    // 레디 처리
    OnSendReadyCancel();

    // 테스트용
    //OnRecvReadyCancel(NULL);

    // 레디 취소 클릭 처리
    //Close();
}

void View_Hell_Lobby::MBoxExCallBack(int nActType, bool nResult, char* pCaller)
{
    if (pCaller == NULL)
        return;
    
    switch (nActType)
    {
    case CHKBTN_LIFT_DEVIDE:
        ( (View_Hell_Lobby*)pCaller )->SetChkBtn(CHKBTN_LIFT_DEVIDE, nResult);

        // On 처리
        if (nResult)
            ( (View_Hell_Lobby*)pCaller )->OnClickDevideLife();
        break;

    case CHKBTN_GRADE1:
    case CHKBTN_GRADE2:
    case CHKBTN_GRADE3:
        if (nResult)
            ( (View_Hell_Lobby*)pCaller )->InitGradeChkBtn();

        ( (View_Hell_Lobby*)pCaller )->SetGrade(nActType, nResult);

        // On 처리
        if (nResult)
            ( (View_Hell_Lobby*)pCaller )->OnClickGrade();
        break;
    }
}

void View_Hell_Lobby::OnClickGrade()
{
    OnSendConfig();
}

void View_Hell_Lobby::OnClickDevideLife()
{
    OnSendConfig();
}

void View_Hell_Lobby::OnClickBanish()
{
    HELL_LOBBY_INFO* pInfo = GetPartyInfo();

    if (pInfo)
    {
        OnSendBanish(pInfo->nID);
    }
}

//-------------------------------------------------------------------------
// 패킷 관련
//-------------------------------------------------------------------------

char* View_Hell_Lobby::ProcessPacket(char* p)
{
    int msgtype = 0;
    p = ReadPacket(p, "b", &msgtype);

    //-------------------------------------------------------------------------
    // 메시지 설명
    //
    //  MSG_HI_BASE_CONFIG      - 초기 일행 정보
    //  MSG_HI_CHANGE_CONFIG    - 설정 정보 변경
    //  MSG_HI_READY            - 준비
    //  MSG_HI_READY_CANCEL     - 준비 취소
    //-------------------------------------------------------------------------

    // 테스트용
    switch (msgtype)
    {     
    case 0: // MSG_HI_BASE_CONFIG
        p = OnRecvInfo(p);
        break;
    case 1: // MSG_HI_CHANGE_CONFIG
        p = OnRecvConfig(p);
        break;
    case 2: // MSG_HI_READY
        p = OnRecvReady(p);
        break;
    case 3: // MSG_HI_READY_CANCEL
        p = OnRecvReadyCancel(p);
        break;
    }

    return p;
}

char* View_Hell_Lobby::OnRecvInfo(char* p)
{
    int nGrade = 0;
    int nCount = 0;

    p = ReadPacket(p, "bb", &nGrade, &nCount);

    if (nCount > 0)
    {
        int nID = 0, nC = 0, nD = 0;
        HELL_LOBBY_INFO info;

        for (int i = 0; i < nCount; ++i)
        {
            // 해당 일행 정보 입력
            p = ReadPacket(p, "www", &info.nID, &info.nSuccess, &info.nTotal);
            // 나머지는 파티에서 정보를 추출
            PartyMember* pMember = KPartySystem::GetPartyMemberInfo(info.nID);

            if (pMember == NULL)
                continue;
            else
            {
                info.nJob = pMember->job;
                info.nLevel = pMember->level;
                info.strName = pMember->name;
            }

            InsertPartyInfo(info);
        }

        // 초기 등급과 파티 정보를 갱신 한다.    
        SetDefaultGrade(nGrade);
        UpdataPartyInfo();
    }

    return p;
}

void View_Hell_Lobby::OnSendConfig()
{
    //KSocket::WritePacketAutoCrc(C2S_HELL_ISLAND, "bbb", MSG_HI_CHANGE_CONFIG, GetFocusGrade(), GetChkBtn(CHKBTN_LIFT_DEVIDE) ? 1 : 0);    
}

char* View_Hell_Lobby::OnRecvConfig(char* p)
{
    int nGrade = 0;
    int nLife = 0;

    p = ReadPacket(p, "bb", &nGrade, &nLife);

    SetGrade(GetChkBtnGrade(nGrade), true);
    SetChkBtn(CHKBTN_LIFT_DEVIDE, nLife == 1 ? true : false);
    return p;
}

void View_Hell_Lobby::OnSendReady()
{    
    // 레디 버튼 비활성화
    SetBtn(BTN_START, false);

    //KSocket::WritePacketAutoCrc(C2S_HELL_ISLAND, "b", MSG_HI_READY);    
}

char* View_Hell_Lobby::OnRecvReady(char* p)
{
    // 테스트용
    // 파티장일 경우 준비 버튼이 취소로 변경 된다.
    if ( KPartySystem::IsPartyMaster() )
    //if (1)
    {
        SetBtn(BTN_START, true);
        SetShowBtn(BTN_START, false);
        SetShowBtn(BTN_READY_CANCEL, true);

        // 해산 을 비활성화 시킨다.
        SetBtn(BTN_BREAKUP, false);
        // 추방 을 비활성화 시킨다.
        SetBtn(BTN_BANISH, false);
    }
    else
        SetBtn(BTN_SECESSION, false);


    m_nState = STATE_READY;
    InvalidateRect();
    return p;
}

void View_Hell_Lobby::OnSendReadyCancel()
{
    //KSocket::WritePacketAutoCrc(C2S_HELL_ISLAND, "b", MSG_HI_READY_CANCEL);    
}

char* View_Hell_Lobby::OnRecvReadyCancel(char* p)
{
    // 테스트용
    // 파티장일 경우 취소 버튼이 준비로 변경 된다.
    if ( KPartySystem::IsPartyMaster() )
    //if (1)
    {
        SetShowBtn(BTN_START, true);
        SetShowBtn(BTN_READY_CANCEL, false);

        // 해산 을 활성화 시킨다.
        SetBtn(BTN_BREAKUP, true);
        // 추방 을 활성화 시킨다.
        SetBtn(BTN_BANISH, true);
    }
    else
        SetBtn(BTN_SECESSION, true);


    m_nState = STATE_DEFAULT;
    InvalidateRect();
    return p;
}

void View_Hell_Lobby::OnSendBreakUp()
{
    //KSocket::WritePacketAutoCrc(C2S_HELL_ISLAND, "b", MSG_HI_READY_BREAKUP);   
}

void View_Hell_Lobby::OnSendSecession()
{
    //KSocket::WritePacketAutoCrc(C2S_HELL_ISLAND, "b", MSG_HI_READY_SECESSITION);
}

void View_Hell_Lobby::OnSendBanish(int nID)
{
    //KSocket::WritePacketAutoCrc(C2S_HELL_ISLAND, "b", MSG_HI_READY_SECESSITION);
}

//-------------------------------------------------------------------------
// 지옥도 결과 보상 UI 스크립트 클래스 (hell_result.txt)
//-------------------------------------------------------------------------

void View_Hell_Result::OnInit()
{
    char num[10] = {0};
    std::string ListName = "list";  

    memset( m_pList, 0, sizeof(m_pList) );

    for (int i = 0; i < LIST_QUANTITY; ++i)
    {
        *(HyperElement::CList**)&m_pList[i] = (HyperElement::CList*) FindElement( std::string( ListName + itoa(i + 1, num, 10) ).c_str() );
    }

    // 위치를 중앙으로 고정 시킨다.
    POINT pos;
    pos.x = ( KWindowCollector::GetViewWidth() - m_sizeWindow.cx ) / 2;
    pos.y = ( KWindowCollector::GetViewHeight() - m_sizeWindow.cy ) / 2;
    OnMove( pos);

    UpdataPartyInfo();
}

//-------------------------------------------------------------------------
// 파티원 리스트 관련
//-------------------------------------------------------------------------

void View_Hell_Result::DrawPartyInfo()
{
    char num[10] = {0};
    std::string temp;

    // 모든 리스트 초기화
    InitPartyList();

    // 리스트 삽입
    if ( !m_vInfo.empty() )
    {
        std::vector<RESULT_INFO>::iterator it = m_vInfo.begin();

        for ( ; it != m_vInfo.end(); ++it)
        {
            AddString( LIST_NAME, it->strName.c_str() );
            AddString( LIST_TIME, GetTime(it->nMin, it->nSec, num) );
            AddString( LIST_GRADE, GetGrade(it->nGrade) );
            AddString( LIST_LIFE, itoa(it->nLife, num, 10) );
            AddString( LIST_EXP, itoa(it->nExp, num, 10) );
            AddString( LIST_MONEY, itoa(it->nMoney, num, 10) );

            memset( num, 0, sizeof(num) );
            temp.clear();
        }
    }
}

LPCTSTR View_Hell_Result::GetGrade(int nGrade)
{
    switch (nGrade)
    {
    case 0:
        return KMsg::Get(2248);
    case 1:
        return KMsg::Get(2249);
    case 2:
        return KMsg::Get(2250);
    }

    return "";
}

LPCTSTR View_Hell_Result::GetTime(int nMin, int nSec, char* pOutStr)
{
    _snprintf(pOutStr, 10, "%02d:%02d", nMin, nSec);
    return pOutStr;
}

void View_Hell_Result::InitPartyList()
{
    for (int i = 0; i < LIST_QUANTITY; ++i)
    {
        if (m_pList[i])
            ( (HyperElement::CList*)m_pList[i] )->AllClear();
    }
}

void View_Hell_Result::InsertPartyInfo(RESULT_INFO& rhinfo)
{
    m_vInfo.push_back(rhinfo);
}

void View_Hell_Result::DeletePartyInfo(int nID)
{
    if ( m_vInfo.empty() )
        return;

    std::vector<RESULT_INFO>::iterator it = m_vInfo.begin();

    for ( ; it != m_vInfo.end(); ++it)
    {
        if (it->nID == nID)
        {
            m_vInfo.erase(it);
            return;
        }
    }
}

View_Hell_Result::RESULT_INFO* View_Hell_Result::GetPartyInfo(int nID)
{
    if ( m_vInfo.empty() )
        return NULL;

    std::vector<RESULT_INFO>::iterator it = m_vInfo.begin();

    for ( ; it != m_vInfo.end(); ++it)
    {
        if (it->nID == nID)
            return &(*it);
    }

    return NULL;
}

void View_Hell_Result::UpdataPartyInfo()
{
    // 현재 파티원을 싹 지우고
    // 새로이 파티원 정보를 입력한다.
    // 현재 전적 정보가 없으므로.. 패스. 향후 필요시 한다.

    //% 파티 정보 테스트 코드 시작
    //RESULT_INFO test;
    //test.nID = 10;
    //test.nGrade = 0;
    //test.nExp = 99;
    //test.nLife = 99999999;
    //test.nMin = 99;
    //test.nSec = 99;
    //test.nMoney = 99999999;
    //test.strName = "내가왕이다.";
    //InsertPartyInfo(test);
    //test.nID = 11;
    //test.nGrade = 1;
    //test.strName = "내가왕이다.2";
    //InsertPartyInfo(test);
    //DeletePartyInfo(10);
    //% 파티 정보 테스트 코드 끝

    // 다시 그려 준다.
    DrawPartyInfo();
}

//-------------------------------------------------------------------------
// Element ( 요소 ) 관련
//-------------------------------------------------------------------------

void View_Hell_Result::AddString(int nList, LPCTSTR pStr)
{
    if (nList >= LIST_QUANTITY || m_pList[nList] == NULL)
        return;

    ( (HyperElement::CList*)m_pList[nList] )->AddString(pStr, KGameSys::TEXTCOLOR_GENERAL, false, true);
}

//-------------------------------------------------------------------------
// 패킷 관련
//-------------------------------------------------------------------------

char* View_Hell_Result::ProcessPacket(char* p)
{
    int msgtype = 0;

    p = ReadPacket(p, "b", &msgtype);

    //-------------------------------------------------------------------------
    // 메시지 설명
    //
    //  MSG_HI_RESULT           - 도전 결과
    //-------------------------------------------------------------------------

    switch (msgtype)
    {
    // case MSG_HI_RESULT:
    case 0:
        {
            int nCount = 0;
            int nTime = 0;
            RESULT_INFO info;
            p = ReadPacket(p, "b", &nCount);

            for (int i = 0; i < nCount; ++i)
            {
                p = ReadPacket(p, "wwbbdd", &info.nID, &nTime, &info.nGrade, &info.nLife, &info.nExp, &info.nMoney);

                if (nTime > 0)
                {
                    info.nMin = nTime / 60;
                    info.nSec = nTime % 60;
                }
            }

            if (nCount > 0)
                UpdataPartyInfo();
        }
        break;
    }

    return p;
}


//-------------------------------------------------------------------------
// 지옥도 시간 UI 스크립트 클래스 (hell_time.txt)
//-------------------------------------------------------------------------

void View_Hell_Time::OnInit()
{
    // 위치를 고정 시킨다.
    OnPosition();

    // 현재 시간 초기화
    m_nTime = m_nStartClientTime = -1;

    // 시작한 게임 클라이언트 시간!
    // 30분으로 설정 한다.
    SetTime(1800);
}

//-------------------------------------------------------------------------
// 제어 관련
//-------------------------------------------------------------------------

void View_Hell_Time::SetTime(int nTimeSec)
{
    m_nTime = nTimeSec;
    m_nStartClientTime = (int)g_fCurrentTime;
}

void View_Hell_Time::OnPosition()
{    
    POINT pos;
    pos.x = ( (KWindowCollector::GetViewWidth() / 2) - m_sizeWindow.cx ) / 2;
    pos.y = 0;
    OnMove( pos);
}

void View_Hell_Time::OnPaint()
{
    // client time flow 
    // (클라이언트 자체적으로 시간을 흐르게 한다. 주석 처리시 시간 안 흐름)
    // 0 이하는 처리 하지 않는다.
    if (m_nTime >= 0)
    {
        m_nTime -= ((int)g_fCurrentTime - m_nStartClientTime);
        m_nStartClientTime = (int)( g_fCurrentTime );

        if (m_nTime < 0) 
            m_nTime = 0;

        // 초단위를 60으로 나눈 몫을 분으로 나머지를 초로 대입
        SetChangedText("time", m_nTime / 60, m_nTime % 60);
        refresh();
    }

    // 초기화도 되기 전에 호출되므로
    CHyperView::OnPaint();
}

//-------------------------------------------------------------------------
// 패킷 관련
//-------------------------------------------------------------------------

char* View_Hell_Time::ProcessPacket(char* p)
{
    int msgtype = 0;

    p = ReadPacket(p, "b", &msgtype);

    //-------------------------------------------------------------------------
    // 메시지 설명
    //
    //  MSG_HI_STAGE_START      - 시작
    //-------------------------------------------------------------------------

    switch (msgtype)
    {
    // case MSG_HI_STAGE_START:
    case 0:
        {
            // 스테이지 모양 정보를 받는다. ?
            int nShape = 0;
            p = ReadPacket(p, "b", &nShape);
            
        }
        break;
    }

    return p;
}

//-------------------------------------------------------------------------
// 지옥도 생명 UI 스크립트 클래스 (hell_life.txt)
//-------------------------------------------------------------------------

void View_Hell_Life::OnInit()
{
    OnPosition();

    // 테스트용
    SetLife(1, 2, 3);
}


//-------------------------------------------------------------------------
// 제어 관련
//-------------------------------------------------------------------------

void View_Hell_Life::SetLife(int nDevide, int nID, int nRemain)
{
    // 상태를 갱신 한다.
    SetChangedText("life", nRemain);
    refresh();
}

void View_Hell_Life::OnPosition()
{
    POINT pos;
    pos.x = KWindowCollector::GetViewWidth() - m_sizeWindow.cx;
    pos.y = m_sizeWindow.cy;
    OnMove( pos);
}

char* View_Hell_Life::ProcessPacket(char* p)
{
    int msgtype = 0;

    p = ReadPacket(p, "b", &msgtype);

    //-------------------------------------------------------------------------
    // 메시지 설명
    //
    //  MSG_HI_USE_REBIRTH      - 소생부 사용
    //-------------------------------------------------------------------------

    switch (msgtype)
    {
    // case MSG_HI_USE_REBIRTH:
    case 0:
        {
            int nDevide = 0, nID = 0, nRemain = 0;
            p = ReadPacket(p, "bwb", &nDevide, &nID, &nRemain);
            SetLife(nDevide, nID, nRemain);
        }
        break;
    }

    return p;
}
