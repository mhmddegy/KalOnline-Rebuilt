
#include "stdafx.h"
#include "S2C_MESSAGEVEX.h"

using namespace KGameSys;
using namespace KSocket;

//---------------------------------------------------------------------------------------------------------------------------------------
// MSG_S2C_MESSAGEV_EX
// S2C_MESSAGEV 패킷 포화로 추가된 메시지 처리 패킷
//---------------------------------------------------------------------------------------------------------------------------------------

void MSG_S2C_MESSAGEV_EX::run(char startPoint_...)
{
	//////////////////////////////////////////////////////////////////////////

	va_list	vaList;
	va_start(vaList, startPoint_);

	// read argv
	char* p = 0;
	_argvProcess("p", (char*)&p, vaList);    // packet data

	va_end(vaList);

	//////////////////////////////////////////////////////////////////////////

    BYTE byIndex;
    p = ReadPacket( p, "b", &byIndex);

    switch (byIndex)
    {
#ifdef MSG_USE_NOT_PORTAL
        case MSG_USE_NOT_PORTAL:
            piece(p);
        break;
#endif
    }


} // end fun

void MSG_S2C_MESSAGEV_EX::piece(char* p)
{    
    BYTE byIndex = 0;
    // 아이템 종류, 아이템 제한 갯수
    int nItemIndex = 0, nItemLimite = 0;
    p = ReadPacket(p, "bdd", &byIndex, &nItemIndex, &nItemLimite);

    // 해당 메시지를 뛰운다.
    CHyperView* pHView = KWindowCollector::LoadAndFind("portalmbok");

    if (pHView)
    {
        /// 현재 층은 갯수에 따라 하드코딩
        switch (nItemLimite)
        {
        // 영문 버전은 서수로 표시 하는 것에 주의
        case 200:
            pHView->SetChangedText( "floor", KMsg::Get(2217) );
            break;
        case 300:
            pHView->SetChangedText( "floor", KMsg::Get(2218) );
            break;
        case 500:
            pHView->SetChangedText( "floor", KMsg::Get(2219) );
            break;
        default:
            pHView->SetChangedText( "floor", KMsg::Get(2216) );
            break;
        }

        pHView->SetChangedText("count", nItemLimite);
        pHView->SetChangedText( "item", KMsg::GetItemNameFromItemIndex(nItemIndex) );
        pHView->refresh();
    }
}
