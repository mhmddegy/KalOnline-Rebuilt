#pragma once

#include "lisp.h"


#pragma warning (disable:4200)
#include "../Common/MainProtocol.h"

class CSocketClient;

namespace KSocket
{

	BOOL CreateSocket( void);
	void DestroySocket( void);

	BOOL ConnectServer( LPCTSTR lpszIP, int nPort);
	void DisConnect( void);
	BOOL OnRecv( LPPACKETBUFFER packet);

	BOOL Connect( void);

	BOOL WritePacket(BYTE byType, ...);

	BOOL WritePacket2(BYTE byType, ...);
    BOOL WritePacketAutoCrc(BYTE byType, ...);

	BOOL IsConnected();

	extern char	g_chEncodeNum;
	extern char	g_chDecodeNum;
	extern CSocketClient* g_lpClient;
	extern float m_fRecvTime;
	extern float m_fWriteTime;

}
