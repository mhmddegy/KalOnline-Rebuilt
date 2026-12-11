// SocketClient.cpp: implementation of the CSocketClient class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"

#include "resource.h"

#include "SocketClient.h"

#include "utility.h"
#include "ksocket.h"

#include "KGameSys.h"
#include "KGameSysex.h"

CHAR *ProviderClass = "AsyncSelect";
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////


CSocketClient::CSocketClient()
{
	m_lpSocket = NULL;
	m_bConnected = FALSE;
	m_nTotalRecv = 0;
	m_nBytesBuffer = 0;
	m_nPacketSize = 0;
//	m_lpRecvQueue = NULL;

	m_hWnd = MakeWorkerWindow();
	m_lpSocket = new CWinSock;

	m_nTotalSendBytes = 0;
	memset( m_lpSendBuffer, 0, MAX_PACKET_LENGTH);
	memset( m_lpRecvBuffer, 0, MAX_PACKET_LENGTH);
}

CSocketClient::~CSocketClient()
{
	Destroy();
	DestroyWindow(m_hWnd);

	if( m_hWnd)
		UnregisterClass( ProviderClass, NULL);
}

BOOL CSocketClient::IsConnected( void)
{
	return	m_bConnected;
}

BOOL CSocketClient::Create( LPCTSTR lpServerAddr, unsigned short snPort)
{
	memset( &m_Peer_sin, 0, sizeof( m_Peer_sin));

	//	소켓 구조체 설정.
	m_Peer_sin.sin_family = AF_INET;
	m_Peer_sin.sin_addr.s_addr = inet_addr( lpServerAddr);

	if( m_Peer_sin.sin_addr.s_addr == INADDR_NONE)
	{
		LPHOSTENT lphost;
		lphost = ::gethostbyname( lpServerAddr);
		if( lphost != NULL)
			m_Peer_sin.sin_addr.s_addr = ( ( LPIN_ADDR) lphost->h_addr)->s_addr;
		else
		{
			TRACE( "서버 주소 알수 없음!\n");
			return	FALSE;				
		}
	}
	m_Peer_sin.sin_port = htons( ( u_short) snPort);

	//	소켓을 생성한다.
	return	m_lpSocket->Create( SOCKET_TCP);
}

BOOL CSocketClient::Create( const struct sockaddr* lpServerAddr)
{
	m_Peer_sin = *( SOCKADDR_IN*)lpServerAddr;

	//	소켓을 생성한다.
	return	m_lpSocket->Create( SOCKET_TCP);
}

void CSocketClient::Destroy( void)
{
	if( m_bConnected)
		DisConnect();

	SAFE_DELETE( m_lpSocket);
}

BOOL CSocketClient::Connect( void)
{
	//	서버와 연결을 시도한다.
	if( !m_lpSocket->Connect( ( struct sockaddr*) &m_Peer_sin, sizeof( SOCKADDR)))
		return	FALSE;

    // 싱크를 맞추는 역할을 한다.
	if( !m_lpSocket->AsyncSelect( m_hWnd, WM_SOCKETMSG, FD_CONNECT | FD_READ | FD_WRITE | FD_CLOSE))
		return	FALSE;
/*
	int	nZero = 0;
	if( !m_lpSocket->SetSockOpt( SO_SNDBUF, (char*)&nZero, sizeof( nZero)))
		return	FALSE;
*/
	m_nTotalRecv = 0;
	m_nBytesBuffer = 0;
	m_nPacketSize = 0;
	m_nTotalSendBytes = 0;

	m_bConnected = TRUE;

//	받는 큐 할당.
//	m_lpRecvQueue = new queue<LPPACKET>;
//	NULL_RETURN( m_lpRecvQueue, FALSE);

	return	TRUE;
}

void CSocketClient::DisConnect( void)
{
    // #0012
    if (m_lpSocket != NULL)
    {
    	m_lpSocket->Destroy();
    }
	m_bConnected = FALSE;

#ifdef	RECV
	int nSize = m_cRecvQueue.GetCount();
	while( nSize)
	{
		LPPACKET lpPacket = (LPPACKET)m_cRecvQueue.Pop();
		SAFE_DELETE( lpPacket);
		--nSize;
	}
#endif

	m_nTotalRecv = 0;
	m_nBytesBuffer = 0;
	m_nPacketSize = 0;
	m_nTotalSendBytes = 0;
}

BOOL CSocketClient::OnRecv( void)
{
	for ( ; ; ) {
		int nRecv;
		if (m_nTotalRecv < sizeof(WORD)) {
			nRecv = m_lpSocket->Receive( (char*)&m_lpRecvBuffer[m_nTotalRecv], sizeof(WORD) - m_nTotalRecv);	//	우선 패킷 크기를 얻는다.
			if (nRecv <= 0)
				return TRUE;
			m_nTotalRecv += nRecv;
			if (m_nTotalRecv < sizeof(WORD))
				return TRUE;
			m_nPacketSize = *(WORD *)m_lpRecvBuffer;
		}

		ASSERT( m_nPacketSize <= MAX_PACKET_LENGTH);

		nRecv = m_lpSocket->Receive( (char*)&m_lpRecvBuffer[m_nTotalRecv], m_nPacketSize - m_nTotalRecv);	//	우선 패킷 크기를 얻는다.
		if (nRecv <= 0)
			return TRUE;
		m_nTotalRecv += nRecv;

		if( m_nTotalRecv == m_nPacketSize)
		{
	#ifndef	RECV
			if (!KSocket::OnRecv((LPPACKETBUFFER) m_lpRecvBuffer))
				return FALSE;
	#else
			LPPACKET lpCntBuffer = (LPPACKETBUFFER) new BYTE[m_nPacketSize+1];
			memcpy( lpCntBuffer, m_lpRecvBuffer, m_nPacketSize);

			m_cRecvQueue.Push( ( void*) lpCntBuffer);
	#endif
			m_nTotalRecv = 0;
		}
//	#ifdef	_DEBUG
//		else
//			ASSERT(0);
//	#endif
	}
}

BOOL CSocketClient::SendPacket( LPBYTE lpPacket, int nSize)
{
	if (NULL == m_lpSocket || NULL == lpPacket || 0 >= nSize)
		return	FALSE;

	if (sizeof(m_lpSendBuffer) <= (m_nTotalSendBytes + nSize))
		SendPacketAll();

	memcpy( &m_lpSendBuffer[m_nTotalSendBytes], lpPacket, nSize);
	m_nTotalSendBytes += nSize;
    
	OnWrite();

	return	TRUE;
}

BOOL CSocketClient::SendPacketAll()
{
	if (0 >= m_nTotalSendBytes)
		return	TRUE;

	int	nTotalSend = 0;
	int	nBytesSend = 0;

	while (nTotalSend < m_nTotalSendBytes)  
	{
		int nBytes;

		if ((nBytes = m_lpSocket->Send( (void*)&m_lpSendBuffer[nTotalSend], m_nTotalSendBytes - nTotalSend,0)) == SOCKET_ERROR)
		{
			if (GetLastError() == WSAEWOULDBLOCK) 
			{
				TRACE("Blocking\n");
				Sleep(100);
				break;
			}
			else
			{
				DisConnect();				
				return	FALSE;
			}
		}
		else
		{
			nTotalSend += nBytes;
		}
	}
	
	m_nTotalSendBytes = 0;
	memset( m_lpSendBuffer, 0, MAX_PACKET_LENGTH);

	return	TRUE;
}

void CSocketClient::OnWrite()
{
	if (0 >= m_nTotalSendBytes)
		return;

	int nBytes;
    
	if ((nBytes = m_lpSocket->Send( m_lpSendBuffer, m_nTotalSendBytes,0)) == SOCKET_ERROR)
    //if ((nBytes = m_lpSocket->Send( m_lpSendBuffer, m_nTotalSendBytes,0)) != m_nTotalSendBytes)
	{
        //ASSERT("send error");
		if (GetLastError() == WSAEWOULDBLOCK) 
		{
			return;
		}
		else
		{
			DisConnect();				
			return;
		}
	}
	
	m_nTotalSendBytes -= nBytes;
	memmove( m_lpSendBuffer, m_lpSendBuffer + m_nTotalSendBytes, nBytes);
}

#ifdef	RECV
LPBYTE CSocketClient::RecvPacket( void)
{
/*
	//	받는 큐 검사.(받은 패킷이 있나?)
	if( NULL == m_lpRecvQueue || m_lpRecvQueue->empty())
		return	NULL;

	LPBYTE	lpPacket = ( LPBYTE) m_lpRecvQueue->front();	//	큐 처음을 얻는다.
	m_lpRecvQueue->pop();	//	큐에서 지운다.

	return	lpPacket;	//	패킷 포인터 리턴.
*/
	return	( LPBYTE) m_cRecvQueue.Pop();
}
#endif

HWND MakeWorkerWindow(void)
{
   WNDCLASS wndclass;
   // CHAR *ProviderClass = "AsyncSelect";
   HWND Window;

   wndclass.style = CS_HREDRAW | CS_VREDRAW;
   wndclass.lpfnWndProc = (WNDPROC)WindowSocketProc;
   wndclass.cbClsExtra = 0;
   wndclass.cbWndExtra = 0;
   wndclass.hInstance = NULL;
   wndclass.hIcon = LoadIcon(NULL, IDI_APPLICATION);
   wndclass.hCursor = LoadCursor(NULL, IDC_ARROW);
   wndclass.hbrBackground = (HBRUSH) GetStockObject(WHITE_BRUSH);
   wndclass.lpszMenuName = NULL;
   wndclass.lpszClassName = ProviderClass;

   if( RegisterClass( &wndclass) == 0)
   {
	   KWindowCollector::MBox( 19, MB_ICONERROR);
		return NULL;
   }

   // Create a window.
   if( ( Window = CreateWindow(
      ProviderClass,
      "",
      WS_OVERLAPPEDWINDOW,
      CW_USEDEFAULT,
      CW_USEDEFAULT,
      CW_USEDEFAULT,
      CW_USEDEFAULT,
      NULL,
      NULL,
      NULL,
      NULL)) == NULL)
   {
//	  KMessageBox( IDS_SOCKETWINCREATEFAIL, MB_ICONERROR);
      return NULL;
   }

   return Window;
}

LRESULT CALLBACK WindowSocketProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	if( uMsg == WM_SOCKETMSG)
	{
		switch( WSAGETSELECTEVENT(lParam))
		{
		case FD_CONNECT:
			{
				//SendPacket( COM_CONNECT);
				return 0;
			}
		case FD_READ:
			{
				if( !KSocket::g_lpClient->OnRecv()) {

					KSocket::DisConnect();
					KSocket::DestroySocket();

				}

				return 0;
			}
		case FD_WRITE: 
			{                
				KSocket::g_lpClient->OnWrite();
				return 0;
			}
		case FD_CLOSE:
			{
                // #0012
                // FD_CLOSE는 소켓연결이 종료되었을 때 발생된다.
                // 하지만 서버에서 강제로 끊었을시도 발생되므로 주의
                // 연결이 끊어지게 되면 강제로 서버 선택화면으로 전환!!! 
                // 서버는 소켓을 끊을 필요가 없다.!!! 매우 중요
                // 클라이언트에서 끊으면 자동으로 서버에서는 끊는다.
				KWindowCollector::MBox( 107, MB_OK, KWindowCollector::ACTION_SELSERVER);

				return 0;
			}
		}
	}

	return DefWindowProc(hwnd, uMsg, wParam, lParam);
}
