#include "stdafx.h"
#include "CSocketMsg.h"
#include "CSocketMsgs.h"

mapSocketMsgs g_mapSocketMsgs;

//---------------------------------------------------------------------------------------
// 패킷 생성
//---------------------------------------------------------------------------------------

void RegisterSocketMsg()
{
    if (!g_mapSocketMsgs.empty()) return;

    DECLARE_SOCKET_MSG(MSG_S2C_CREATENPC, S2C_CREATENPC);
    DECLARE_SOCKET_MSG(MSG_S2C_CREATEPLAYER, S2C_CREATEPLAYER);















}

void DeleteSocketMsg()
{
	mapSocketMsgs::iterator it = g_mapSocketMsgs.begin();

	for (; it != g_mapSocketMsgs.end(); it++)
	{
		delete it->second;
	}
}

bool ProcessSocketMsg(int nMsgId_, char* p, int payloadSize)
{
	mapSocketMsgs::iterator it = g_mapSocketMsgs.find(nMsgId_);
	CSocketMsg* pMsg = NULL;

	if (it != g_mapSocketMsgs.end())
	{
		CSocketMsg* pMsg = it->second;
		if ( pMsg != NULL )
		{
			pMsg->run(NULL, p, payloadSize);
			return true;
		}

		return false;
	}

	return false;
}