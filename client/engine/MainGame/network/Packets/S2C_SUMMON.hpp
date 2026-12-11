
//---------------------------------------------------------------------------------------------------------------------------------------
// S2C_PLAYER_SUMMON
// 소환 주문서 패킷 처리
//---------------------------------------------------------------------------------------------------------------------------------------

void MSG_S2C_PLAYER_SUMMON::run(char startPoint_...)
{
    //////////////////////////////////////////////////////////////////////////

    va_list	vaList;
    va_start(vaList, startPoint_);

    // read argv
    char* p = 0;
    _argvProcess("p", (char*)&p, vaList);    // packet data

    va_end(vaList);

    //////////////////////////////////////////////////////////////////////////

    char* ptr = p;
    int msgtype = 0;
    KHyperView* view = 0;
    std::string str;

    p = ReadPacket(p, "b", &msgtype);

    int error = 0;

    switch(msgtype)
    {
        // 친구 리스트
    case PSPT_FRIEND_LIST_ACK:
        {
            // 주문서를 찾아 패킷을 전달한다.
            KHyperView* pView = (KHyperView*) KWindowCollector::Find("summon");
            if (pView) p = pView->ProcessPacket( p);
        }
        break;
        // 소환 응답 요청 패킷
    case PSPT_SUMMON_ASK:
        {
            // 서머너
            p = ReadPacket(p, "s", &ptr);

            // 박스 처리
            str = KMsg::Make(KMsg::Get(View_Summon::MSG_TYPE_SUMMON_RESPONSE), ptr);

            // 이미 있는 놈일 경우 그놈 id 사용
            int id = View_Summon::GetIDFromName(ptr);

            // 없을 경우 새로 발부
            if (id == -1)
            {
                id = View_Summon::GetID();
                View_Summon::InsertMap(ptr, id);
            }

            // 1분 후에는 자동으로 닫는다.
            KWindowCollector::MBoxEx(str, View_Summon::SUMMON_TYPE_RESPONSE,
                (KWindowCollector::MBOXEX_CALLBACK)View_Summon::SummonMBoxExCallBack, 
                (char*)id, KWindowCollector::MBOXEX_BOX_TYPE_YESNO, NULL, NULL, NULL, std::string(),
                250, 130, 4, KWindowCollector::MBOXEX_BOX_WINDOW_ALIGN_TYPE_CENTER, 1000 * 60, true);
        }
        break;

        //---------------------------------------------------------------------------------------------------------------------------------------
        // 기타 에러 처리
        //---------------------------------------------------------------------------------------------------------------------------------------

        // 유저가 로그해 있지 않다.
    case PSPT_SUMMON_FAIL_NO_LOGIN:
        error = View_Summon::ERROR_MSG_TYPE_SUMMON_NOT_LOGIN;
        break;

        // 일행이 없다.
    case PSPT_SUMMON_FAIL_NO_PARTY: 
        error = View_Summon::ERROR_MSG_TYPE_SUMMON_NOT_PARTY;
        break;

        // 부가 없다.
    case PSPT_SUMMON_FAIL_NO_GUILD:
        error = View_Summon::ERROR_MSG_TYPE_SUMMON_NOT_GUILD;
        break;

        // 상대방이 소환 할 수 있는 상태가 아니다.
    case PSPT_SUMMON_FAIL_INVALID_STATE:
        error = View_Summon::ERROR_MSG_TYPE_SUMMON_INVALID_STATE;
        break;

        // 길마 부길마가 아니다.
    case PSPT_SUMMON_FAIL_NO_LEADER:
        error = View_Summon::ERROR_MSG_TYPE_SUMMON_NOT_LEADER;
        break;

        // 대상이 소환에 응답하지 않았다.
    case PSPT_SUMMON_FAIL_NO_ACCEPT:
        error = View_Summon::ERROR_MSG_TYPE_SUMMON_NOT_ACCEPT;
        break;

        // 현재 다른 소환 대기 중이다.
    case PSPT_SUMMON_FAIL_SUMMONNING:
        error = View_Summon::ERROR_MSG_TYPE_SUMMON_ALREADY_SUMMONED;
        break;
    }

    // 에러 코드가 존재시 에러 메시지 출력
    if (error != 0)
    {        
        // 로그온, 상태 실패시 해당 상태 소환자 명을 알려준다.
        if (error == View_Summon::ERROR_MSG_TYPE_SUMMON_NOT_LOGIN)
        {
            std::string name;
            KHyperView* pView = (KHyperView*) KWindowCollector::Find("summon");

            if (pView)
            {
                name = ((View_Summon*)pView)->GetSummonName();
                ((View_Summon*)pView)->SetSummonName("");
            }

            str = KMsg::Make(KMsg::Get(error), name.c_str());
        }
        else
            str = KMsg::Get(error);

        // 박스 처리
        KWindowCollector::MBoxEx(str, 0, 0, 0, KWindowCollector::MBOXEX_BOX_TYPE_OK | KWindowCollector::MBOXEX_BOX_TYPE_MODALLESS);
    }
}