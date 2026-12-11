
//---------------------------------------------------------------------------------------------------------------------------------------
// S2C_X
// 환인 서버 이전 처리 패킷
//---------------------------------------------------------------------------------------------------------------------------------------

void MSG_S2C_SVR_COMBINE::run(char startPoint_...)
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

    if (msgtype == SMRPT_CHECK_REGISTED)
    {
        p = ReadPacket(p, "b", &msgtype);
        KWindowCollector::MBox(KMsg::Make( KMsg::Get(2024) ).c_str(), MB_OK);
    }
    else if (msgtype == SMRPT_REGIST)
    {
        p = ReadPacket(p, "b", &msgtype);
        switch (msgtype)
        {
        // 성공
        case SMRPT_REGISTE_COMPLETE:
            KWindowCollector::MBox(KMsg::Make( KMsg::Get(2023) ).c_str(), MB_OK);
            break;
        // 나이 제한
        case SMRPT_AGE_NO:
            KWindowCollector::MBox(KMsg::Make( KMsg::Get(2025) ).c_str(), MB_OK);
            break;
        // 실패
        case SMRPT_REGISTE_FAIL:
            KWindowCollector::MBox(KMsg::Make( KMsg::Get(1802) ).c_str(), MB_OK);
            break;
        }
    }
}