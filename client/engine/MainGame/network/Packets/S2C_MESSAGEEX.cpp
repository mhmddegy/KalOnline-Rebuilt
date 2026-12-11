
#include "stdafx.h"
#include "S2C_MESSAGEEX.h"

using namespace KGameSys;
using namespace KSocket;

//---------------------------------------------------------------------------------------------------------------------------------------
// MSG_S2C_MESSAGE_EX
// S2C_MESSAGE 패킷 포화로 추가된 메시지 처리 패킷
//---------------------------------------------------------------------------------------------------------------------------------------

void MSG_S2C_MESSAGE_EX::run(char startPoint_...)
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



} // end fun
