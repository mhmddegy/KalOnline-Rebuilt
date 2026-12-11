
std::string View_Return_Register::m_strName;

void View_Return_Register::OnInit()
{
    KGameSys::MoveLock();

    SetText( "count", "");
    UpdateData();		
}

void View_Return_Register::OnDelete()
{
    KGameSys::ReleaseMoveLock();	
}

void View_Return_Register::OnOK()
{
    char buf[ MAX_PATH];
    GetText( "count", buf, MAX_PATH);

    // 추천 이름을 얻어와서 출력한다.
    // 최소 1글짜를 가진 캐릭터 명도 가능하므로 1개 이상은 무조건 한다.
    // 다만 특수 문자는 사용할 수 없으므로 걸러 준다.
    if (strlen( buf) <= LEN_PLAYERNAME && strlen( buf) > 0)
    {
        //if( KMainCharInfo::m_byLevel > 15)
        //KGameSys::AddInfoMessage( KMsg::Make( 673, 15).c_str(), KGameSys::TEXTCOLOR_FAILED);            

        // 잘못된 문자가 있을 시
        if (!IsValidNameEx(buf))
        {
            KWindowCollector::MBox(KMsg::Make(KMsg::Get(1801)).c_str(), MB_OK);
        }
        else
        {
            m_strName = buf;
            KSocket::WritePacketAutoCrc(C2S_NPC , "dbs", View_Script::m_nNpcID, 0, buf);
            Close();
        }
    }
}

void View_Return_Register::UpdateData()
{
    InvalidateRect();
}

void View_Return_Register::MBoxExCallBack(int nActType, bool nResult, char* pCaller)
{
    switch (nActType)
    {
    case KWindowCollector::MBOXEX_ACTION_NONE:
        if (nResult)
        {
            // 게임 종료
            KWindowCollector::GameExit(10);
        }
        break;
    case KWindowCollector::MBOXEX_ACTION_1:
        break;
    }
}

