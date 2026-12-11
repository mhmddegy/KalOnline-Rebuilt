
POINT View_Summon::m_pt = {-1, -1};
std::hash_map<std::string, int> View_Summon::m_hashmapName;

void View_Summon::OnCreate()
{
    m_nItemID = m_nItemIndex = 0;
    m_sel = -1;
    SetDisplsy(true);
}

void View_Summon::OnInit()
{
    // 친구 리스트 확보
    m_pFriendList = (CList*) FindElement("friend");

    // 에디트 확보
    m_pEdit = (CEdit*) FindElement("0");

    // 친구 목록 요청
    KSocket::WritePacketAutoCrc(C2S_PLAYER_SUMMON, "b", PSPT_FRIEND_LIST_REQ);

    // 기본 위치 설정
    if(m_pt.x == -1 && m_pt.y == -1)
    {
        m_pt.x = (KWindowCollector::GetViewWidth() - m_sizeWindow.cx) - 80;
        m_pt.y = (KWindowCollector::GetViewHeight() - m_sizeWindow.cy) / 2;
    }

    OnMove(m_pt);

    // 에디트 킬 포커스
    ((HyperElement::CEdit*)m_pEdit)->m_editor.OnKillFocus();
    // 포커스 변경
    Control::CContext::SetFocus(this);
}

void View_Summon::OnDelete()
{
    // 이전 위치 저장
    m_pt = m_ptWindow;
}

void View_Summon::OnCancel()
{
    Close();
}

void View_Summon::OnOK()
{
    // 엔터 처리
    if (!OnEdit())
    {
        // 채팅 포커스로 이동
        KGameSys::OnChattingFocus();
    }
}

void View_Summon::OnItemID(int nItemID, int nItemIndex)
{
    m_nItemID = nItemID;
    m_nItemIndex = nItemIndex;
}

void View_Summon::OnPaint()
{
    if (m_bDisplay)
    {
        CHyperView::OnPaint();

        // 리스트에서 선택하면 바로바로 에디트에 갱신 시킨다.
        if (m_pFriendList && m_pEdit && (m_sel != ((HyperElement::CList*)m_pFriendList)->GetCurSel()))
        {
            // 선택된 사항이 있다면
            if (GetSelFriendName() != NULL)
            {
                SetSummonName(GetSelFriendName());
                SetEditName(GetSelFriendName());
            }

            m_sel = ((HyperElement::CList*)m_pFriendList)->GetCurSel();
        }

        // 소환 주문서가 없다면 닫는다.
        if (KMainCharInfo::FindItemNumFromItemIID(m_nItemID) == 0)
        {
            Close();
        }
    }
}

void View_Summon::GetEditName(std::string& text)
{
    if (m_pEdit)
        ((HyperElement::CEdit*)m_pEdit)->GetText(&text);
}

void View_Summon::SetEditName(char* text)
{
    if (m_pEdit)
        ((HyperElement::CEdit*)m_pEdit)->SetText(text);
}

void View_Summon::InsertList(char* pName)
{
    if (m_pFriendList)
    {
        ((HyperElement::CList*)m_pFriendList)->AddString(pName, KGameSys::TEXTCOLOR_GENERAL);
    }
}

void View_Summon::InsertMap(char* pName, int nID)
{
    m_hashmapName.insert(std::make_pair(pName, nID));
}

int View_Summon::GetID()
{
    static UINT count = 1;
    if (count > 65536) count = 1;
    return count++;
}

int View_Summon::GetIDFromName(char* pName)
{
    for (std::hash_map<std::string, int>::iterator it = m_hashmapName.begin(); it != m_hashmapName.end(); it++)
    {
        if (it->first == pName)
            return it->second;
    }

    return -1;
}

char* View_Summon::GetNameFromID(int nID)
{
    std::hash_map<std::string, int>::iterator it = m_hashmapName.begin();

    for (; it != m_hashmapName.end(); it++)
    {
        if (it->second == nID)
            return (char*)it->first.c_str();
    }

    return NULL;
}

bool View_Summon::DeleteMapFromName(char* pName)
{
    std::hash_map<std::string, int>::iterator it = m_hashmapName.find(std::string(pName));

    if (it != m_hashmapName.end())
    {
        m_hashmapName.erase(it);
        return true;
    }

    return false;
}

char* View_Summon::GetSelFriendName()
{
    return (char*)((HyperElement::CList*)m_pFriendList)->GetSelText();
}

void View_Summon::OnComfirm()
{
    char* pName = GetSummonName();
    std::string str = KMsg::Make(KMsg::Get(View_Summon::MSG_TYPE_SUMMON_COMFIRM), pName);

    // 모달로 한다.
    KWindowCollector::MBoxEx(str, View_Summon::SUMMON_TYPE_PERSON,
                             (KWindowCollector::MBOXEX_CALLBACK)View_Summon::SummonMBoxExCallBack, 
                             (char*)this, KWindowCollector::MBOXEX_BOX_TYPE_YESNO | KWindowCollector::MBOXEX_BOX_TYPE_MODALLESS);
}

bool View_Summon::OnEdit()
{
    std::string str;

    // 에디트 박스가 우선시 된다.
    GetEditName(str);

    if (str != "")
    {
        bool bTrue = false;
        char* ptr = (char*)str.c_str();
        // 공백만 있는지 점검
        while (*ptr) { if (!iswspace(*ptr++)) {bTrue = true; break;} }

        if (bTrue)
        { 
            SetSummonName((char*)str.c_str());

            // 확실한 의향을 물어본다. 유료템이니;
            OnComfirm();
            return true;
        }
    }

    return false;
}

bool View_Summon::OnList()
{
    // 선택된 사항이 있다면
    if (GetSelFriendName() != NULL)
    {
        SetSummonName(GetSelFriendName());

        // 확실한 의향을 물어본다. 유료템이니;
        OnComfirm();
        return true;
    }

    return false;
}

void View_Summon::OnLink(LPCTSTR szName, lisp::var var)
{
    if (stricmp(szName, "cancel") == 0)
    {
        OnCancel();
    }
    else if (stricmp(szName, "summon") == 0)
    {
        OnEdit();
    }
}

void View_Summon::OnMessage( int nType, CControl* pFrom)
{	
    switch( nType)
    {        
    case CM_LIST_DBCLICK:
        {		
            OnList();
        }
        break;
    }
}


char* View_Summon::ProcessPacket( char* p )
{
    // 친구 리스트 상태 갱신
    p = KFriendSystem::RefreshList_Friend(p);
    ListUpdate();

    return p;
}

void View_Summon::ListUpdate()
{
    DWORD dwColor = 0;

    // 리스트 표시
    if(m_pFriendList)
    {
        ((HyperElement::CList*)m_pFriendList)->SetCurSel(-1);
        ((HyperElement::CList*)m_pFriendList)->AllClear();

        KFriendSystem::t_FriendInfo::iterator it;

        for( it = KFriendSystem::m_FriendList.begin(); it != KFriendSystem::m_FriendList.end(); ++it)
        {
            switch( (*it).m_byState)
            {
            case 0: // 비접속
                dwColor = RGB( 150,150,150);
                break;
            case 1: // 접속
                dwColor = KGameSys::TEXTCOLOR_GENERAL;
                break;
            }

            ((HyperElement::CList*)m_pFriendList)->AddString((*it).m_strName.c_str(), dwColor);
        }
    }
}

void View_Summon::SummonMBoxExCallBack(int nActionType, bool bYesNo, char* pCalled)
{
    View_Summon* pViewSummon = (View_Summon*)pCalled;

    switch (nActionType)
    {
    // 개인 소환 주문서 사용시 처리
    case SUMMON_TYPE_PERSON:
        {
            // YES 시 처리
            if (bYesNo == true && pViewSummon)
            {
                char* pSummonName = (char*)pViewSummon->GetSummonName();

                if (pViewSummon && pSummonName != NULL)
                {
                    KSocket::WritePacketAutoCrc(C2S_PLAYER_SUMMON, "bds", PSPT_SUMMON_PLAYER, pViewSummon->m_nItemID, pSummonName);                    
                }
            }
        }
        break;
    // 일행 소환 주문서 사용시 처리
    case SUMMON_TYPE_GUILD:
        {
            // YES 시 처리
            if (bYesNo == true && pCalled)
            {
                KSocket::WritePacketAutoCrc(C2S_PLAYER_SUMMON, "bd", PSPT_SUMMON_PARTY, pCalled);
            }
        }
        break;
    // 부 소환 주문서 사용시 처리
    case SUMMON_TYPE_GROUP:
        {
            // YES 시 처리
            if (bYesNo == true && pCalled)
            {
                KSocket::WritePacketAutoCrc(C2S_PLAYER_SUMMON, "bd", PSPT_SUMMON_GUILD, pCalled);
            }
        }
        break;
    // 소환 응답 처리
    case SUMMON_TYPE_RESPONSE:
        {
            BYTE bResult = 0;

            if (bYesNo == true)
                bResult = PSPT_SUMMON_OK;
            else
                bResult = PSPT_SUMMON_NO;

            if (CGame_Character::m_Master && pCalled)
            {
                char* pName = GetNameFromID((int)pCalled);

                if (pName)
                {
                    KSocket::WritePacketAutoCrc(C2S_PLAYER_SUMMON, "bs", bResult, pName);

                    // 맵에서 삭제
                    DeleteMapFromName(pName);
                }
            }
        }
        break;
    }
}