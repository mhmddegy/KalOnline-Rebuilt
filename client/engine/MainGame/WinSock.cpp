// WinSock.cpp: implementation of the CWinSock class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "WinSock.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CWinSock::CWinSock()
{
	m_hSocket = INVALID_SOCKET;
	m_chIPAddr = NULL;
	m_chName = NULL;
	m_SocketType = SOCKET_NOTTHING;
	Startup();
}

BOOL CWinSock::FormSocket( SOCKET hSocket)
{
	m_hSocket = hSocket;
	SOCKADDR_IN	addr;
	int nLen = sizeof( SOCKADDR_IN);
	GetSockName( ( struct sockaddr*) &addr, &nLen);

	m_chIPAddr = inet_ntoa( addr.sin_addr);
	m_chName = NULL;

	return TRUE;
}

CWinSock::~CWinSock()
{
	//	초기화된 ws2_32.dll를 해제한다.
	Cleanup();
}

//---------------------------------------------------------------------------------------
//	Startup()
//
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::Startup( WORD wVersion)
{
	WSADATA	wsaData;

	TRACE( "WSAStartup() 초기화....\n");

	//	WSAStartup()을 이용해 ws2_32.dll을 초기화한다.
	if( ::WSAStartup( wVersion, &wsaData) == SOCKET_ERROR)
	{
		//	초기화에 실패하면 디버그 메시지를 출력한다.
		TRACE( "WSAStartup() falied.\n");
		::WSACleanup();
		return	FALSE;
	}

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	Cleanup()
//
//---------------------------------------------------------------------------------------
//
void CWinSock::Cleanup( void)
{
TRACE( "WSACleanup()....\n");
	//	초기화된 ws2_32.dll를 해제한다.
	::WSACleanup();
}

//---------------------------------------------------------------------------------------
//	Close()
//	소켓을 닫는다.
//---------------------------------------------------------------------------------------
//
void CWinSock::Destroy( void)
{
	if( m_hSocket != INVALID_SOCKET)
	{
		TRACE( "closesocket()....\n");

		::closesocket( m_hSocket);
	}

	m_hSocket = INVALID_SOCKET;
}

//---------------------------------------------------------------------------------------
//	Create()
//	소켓을 생성한다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::Create( int nSocketType, BOOL bOverlapped, int nAddressFormat)
{
	TRACE( "WSASocket()....\n");
//	소켓을 생성한다. 	
	if( bOverlapped)
		m_hSocket = ::WSASocket( nAddressFormat, nSocketType, 0, NULL, 0, WSA_FLAG_OVERLAPPED);
	else
		m_hSocket = ::socket( nAddressFormat, nSocketType, 0);

    if( m_hSocket == INVALID_SOCKET)
    {
		TRACE( "WSASocket() failed.\n");
		return	FALSE;
    }

  	TRACE( "gethostname()....\n");
	//	시스템 이름을 얻는다.
    char chName[256];
    if( ::gethostname( chName, 256) )
	{
		TRACE( "gethostname() failed.\n");
		return	FALSE;
	}
    
 	TRACE( "gethostbyname()....\n");
	//	시스템 이름에서 IP 주소를 얻는다.
    LPHOSTENT lpHost = ::gethostbyname( chName);
    if( !lpHost )
    {
		TRACE( "gethostbyname() failed.\n");
		return	FALSE;
	}

    sockaddr_in addr;
    memset( &addr, 0, sizeof( sockaddr_in));
    memcpy( &( addr.sin_addr ), lpHost->h_addr_list[0], lpHost->h_length);

	//	얻은 IP주소를 저장한다.
    m_chIPAddr	= ::inet_ntoa( addr.sin_addr );
    m_chName	= lpHost->h_name;

	TRACE( "Host Name : %s\n", m_chName);
	TRACE( "Host IP Address : %s\n", m_chIPAddr);

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	Bind()
//	소켓을 시스템의 주소와 연결한다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::Bind( const sockaddr* lpSockAddr, int nSockAddrLen)
{
	TRACE( "bind()....\n");
	//	bind
    if( ::bind( m_hSocket, lpSockAddr, nSockAddrLen) == SOCKET_ERROR)
	{
		TRACE( "bin() failed.\n");
		return	FALSE;
	}

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	Bind()
//	소켓을 시스템의 주소와 연결한다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::Bind( UINT nSocketPort, LPCTSTR lpszSocketAddr)
{
	SOCKADDR_IN sockAddr;
	memset( &sockAddr,0,sizeof(sockAddr));

	sockAddr.sin_family = AF_INET;		//	주소군 설정.

	if( lpszSocketAddr == NULL)
		sockAddr.sin_addr.s_addr = htonl( INADDR_ANY);	//	시스템에 할당된 임의의 IP주소를 사용.
	else
	{
		DWORD lResult = inet_addr( lpszSocketAddr);	//	문자열을 32Bit의 IP 주소로 변환.
		if( lResult == INADDR_NONE)
		{
			TRACE( "소켓 연결 실패! - ( 주소 알수 없음.)\n");
			return FALSE;
		}
		sockAddr.sin_addr.s_addr = lResult;
	}

	sockAddr.sin_port = htons( ( u_short) nSocketPort);	//	포트 설정.

	return	Bind( ( SOCKADDR*) &sockAddr, sizeof( sockAddr));
}

//---------------------------------------------------------------------------------------
//	Listen()
//	Client 접속을 기다린다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::Listen( int nConnectionBacklog)
{
	TRACE( "listen()....\n");
	if( ::listen( m_hSocket, nConnectionBacklog) == SOCKET_ERROR)
	{
		TRACE( "listen() failed.\n");
		return	FALSE;
	}

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	Accept()
//	Client 접속 요청을 승인한다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::Accept( SOCKET* lpConnectedSocket, struct sockaddr* lpSockAddr, int* lpSockAddrLen)
{
	TRACE( "accept()....\n");
	*lpConnectedSocket = ::WSAAccept( m_hSocket, lpSockAddr, lpSockAddrLen, NULL, 0);
	if( INVALID_SOCKET == *lpConnectedSocket)
	{
		TRACE( "accept() failed.\n");
		return	FALSE;		
	}

#if	_DEBUG
	SOCKADDR_IN sockAddr;
	int addrLen = sizeof( SOCKADDR_IN);
	memset( &sockAddr, 0, sizeof( sockAddr));

	memcpy( &sockAddr, lpSockAddr, addrLen);

	TRACE( " - 클라이언트 IP : %s\n - 포트 : %d\n", inet_ntoa( sockAddr.sin_addr), ntohs( sockAddr.sin_port));
#endif

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	Connect()
//	Server에 접속을 요청한다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::Connect( const sockaddr* lpSockAddr, int nSockAddrLen)
{
//	connect( m_hSocket, lpSockAddr, nSockAddrLen);
	TRACE( "connect()....\n");
	if( ::WSAConnect( m_hSocket, lpSockAddr, nSockAddrLen, NULL, NULL, NULL, NULL) == SOCKET_ERROR)
	{
		TRACE( "connect() failed.\n");

#if	_DEBUG
		SOCKADDR_IN sockAddr = *( SOCKADDR_IN*)lpSockAddr;
		TRACE( " - 서버 IP : %s\n - 포트 : %d\n", inet_ntoa( sockAddr.sin_addr), ntohs( sockAddr.sin_port));
#endif

		return	FALSE;
	}

#if	_DEBUG
	SOCKADDR_IN sockAddr = *( SOCKADDR_IN*)lpSockAddr;
	TRACE( " - 서버 IP : %s\n - 포트 : %d\n", inet_ntoa( sockAddr.sin_addr), ntohs( sockAddr.sin_port));
#endif

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	Connect()
//	Server에 접속을 요청한다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::Connect( LPCTSTR lpszHostAddr, UINT nHostPort)
{
	if( lpszHostAddr == NULL)
	{
		TRACE( "서버 주소 알수 없음!\n");
		return	FALSE;				
	}

	SOCKADDR_IN sockAddr;
	memset( &sockAddr, 0, sizeof( sockAddr));

	sockAddr.sin_family = AF_INET;
	sockAddr.sin_addr.s_addr = inet_addr( lpszHostAddr);

	if( sockAddr.sin_addr.s_addr == INADDR_NONE)
	{
		LPHOSTENT lphost;
		lphost = ::gethostbyname( lpszHostAddr);
		if( lphost != NULL)
			sockAddr.sin_addr.s_addr = ( ( LPIN_ADDR) lphost->h_addr)->s_addr;
		else
		{
			TRACE( "서버 주소 알수 없음!\n");
			return	FALSE;				
		}
	}
	sockAddr.sin_port = htons( ( u_short) nHostPort);

	return Connect( ( SOCKADDR*) &sockAddr, sizeof( sockAddr));
}

//---------------------------------------------------------------------------------------
//	Receive()
//	데이터를 받는다.
//---------------------------------------------------------------------------------------
//
int CWinSock::Receive( SOCKET hSocket, void* lpBuf, int nBufLen, int nFlags)
{
#ifdef	_DEBUG
//	TRACE( "Information : Packet Size = %d\n", nBufLen);
#endif

	int nRetValue = ::recv( hSocket, ( LPSTR) lpBuf, nBufLen, nFlags);
	if( nRetValue == SOCKET_ERROR && GetLastError() != WSAEWOULDBLOCK)
	{
		TRACE( "recv() failed.\n");
	}

	return	nRetValue;
}

//---------------------------------------------------------------------------------------
//	ReceiveFrom()
//	데이터를 직접 목적지에서 받는다.
//---------------------------------------------------------------------------------------
//	
int CWinSock::ReceiveFrom( void* lpBuf, int nBufLen, struct sockaddr* lpSockAddr, int* lpSockAddrLen, int nFlags)
{
#ifdef	_DEBUG
//	SOCKADDR_IN	 ca = *( SOCKADDR_IN*) lpSockAddr;
//	TRACE( "Information : Source IP Addr = %s, Port = %d, Packet Size = %d\n", inet_ntoa( ca.sin_addr), ntohs( ca.sin_port), nBufLen);
#endif

	int nRetValue = ::recvfrom( m_hSocket, ( LPSTR) lpBuf, nBufLen, nFlags, lpSockAddr, lpSockAddrLen);
	if( nRetValue == SOCKET_ERROR)
		TRACE( "recvfrom() failed.\n");

	return	nRetValue;
}

//---------------------------------------------------------------------------------------
//	ReceiveFrom()
//	데이터를 직접 목적지에서 받는다.
//---------------------------------------------------------------------------------------
//	
int CWinSock::ReceiveFrom( void* lpBuf, int nBufLen, char* lpSockAddr, int& nSockPort, int nFlags)
{
	SOCKADDR_IN sockAddr;

	memset( &sockAddr, 0, sizeof( sockAddr));

	int nSockAddrLen = sizeof( sockAddr);
	int nResult = 0;

	nResult = ReceiveFrom( lpBuf, nBufLen, (SOCKADDR*) &sockAddr, &nSockAddrLen, nFlags);

	nSockPort = ntohs( sockAddr.sin_port);		//	포트를 저장.
	lpSockAddr = inet_ntoa( sockAddr.sin_addr);		//	32bit IP주소를 문자열로 변환하여 저장한다.

	return nResult;
}

//---------------------------------------------------------------------------------------
//	Send()
//	데이터를 보낸다.
//---------------------------------------------------------------------------------------
//
int CWinSock::Send( SOCKET hSocket, const void* lpBuf, int nBufLen, int nFlags)
{
#ifdef	_DEBUG
//	TRACE( "Information : Packet Size = %d\n", nBufLen);
#endif

	int nRetValue = ::send( hSocket, ( LPSTR) lpBuf, nBufLen, nFlags);
	if( nRetValue == SOCKET_ERROR)
		TRACE( "send() failed.\n");

	return	nRetValue;
}

//---------------------------------------------------------------------------------------
//	SendTo()
//	데이터를 직접 목적지에 전송한다.
//---------------------------------------------------------------------------------------
//
int CWinSock::SendTo( const void* lpBuf, int nBufLen, struct sockaddr* lpSockAddr, int nSockAddrLen, int nFlags)
{
#ifdef	_DEBUG
//	SOCKADDR_IN	 ca = *( SOCKADDR_IN*) lpSockAddr;
//	TRACE( "Information : Target IP Addr = %s, Port = %d, Packet Size = %d\n", inet_ntoa( ca.sin_addr), ntohs( ca.sin_port), nBufLen);
#endif

	int nRetValue = ::sendto( m_hSocket, ( LPSTR) lpBuf, nBufLen, nFlags, lpSockAddr, nSockAddrLen);
	if( nRetValue == SOCKET_ERROR)
		TRACE( "sendto() failed.\n");

	return	nRetValue;
}

//---------------------------------------------------------------------------------------
//	SendTo()
//	데이터를 직접 목적지에 전송한다.
//---------------------------------------------------------------------------------------
//
int CWinSock::SendToBroadcast( const void* lpBuf, int nBufLen, LPCTSTR lpszHostAddr, UINT nHostPort, int nFlags)
{
	SOCKADDR_IN sockAddr;

	memset( &sockAddr,0,sizeof(sockAddr));

	sockAddr.sin_family = AF_INET;

	if( lpszHostAddr == NULL)
	{
		int nFlags = 1;
		sockAddr.sin_addr.s_addr = htonl( INADDR_BROADCAST);	//	브로드캐스트.
		SetSockOpt( SO_BROADCAST, ( void*) &nFlags, sizeof( nFlags));	//	소켓을 메시지 브로드캐스팅 허용.
	}
	else
	{
		sockAddr.sin_addr.s_addr = inet_addr( lpszHostAddr);
		if( sockAddr.sin_addr.s_addr == INADDR_NONE)
		{
			LPHOSTENT lphost;
			lphost = ::gethostbyname( lpszHostAddr);
			if( lphost != NULL)
				sockAddr.sin_addr.s_addr = ( ( LPIN_ADDR) lphost->h_addr)->s_addr;
			else
			{
				return SOCKET_ERROR;
			}
		}
	}

	sockAddr.sin_port = htons( ( u_short) nHostPort);

	int nRetValue = 0;
	nRetValue = SendTo( lpBuf, nBufLen, ( SOCKADDR*) &sockAddr, sizeof( sockAddr), nFlags);

	return	nRetValue;
}

//---------------------------------------------------------------------------------------
//	AsyncSelect()
//	이벤트 발생시 원도우에 메시지를 보내도록 설정한다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::AsyncSelect( HWND hWnd, UINT nMsg, long lEvent)
{
//	TRACE( "WSAAsyncSelect()...\n");
	if( ::WSAAsyncSelect( m_hSocket, hWnd, nMsg, lEvent) == SOCKET_ERROR)
	{
		TRACE( "WSAAsyncSelect() failed.\n");
		return	FALSE;
	}

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	EventSelect()
//	이벤트 발생시 이벤트 신호를 발생한다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::EventSelect( WSAEVENT hEvent, long lEvents)
{
//	TRACE( "WSAEventSelect()...\n");
	if( ::WSAEventSelect( m_hSocket, hEvent, lEvents) == SOCKET_ERROR)
	{
		TRACE( "WSAEventSelect() failed\n");
		return	FALSE;
	}

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	EnumNetworkEvents()
//	네트워크상에서 이벤트가 발생한 원인을 얻는다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::EnumNetworkEvents( WSAEVENT hEvent, LPWSANETWORKEVENTS lpNetworkEvents)
{
//	TRACE( "WSAEnumNetworkEvents()...\n");
	if( ::WSAEnumNetworkEvents( m_hSocket, hEvent, lpNetworkEvents) == SOCKET_ERROR)
	{
		TRACE( "WSAEnumNetworkEvents() failed\n");
		return	FALSE;
	}

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	GetPeerName()
//	원격 호스트로부터 어드레스와 포트 정보를 얻는다.
//---------------------------------------------------------------------------------------
//	
BOOL CWinSock::GetPeerName( struct sockaddr* lpSockAddr, int* lpSockAddrLen)
{
	return	GetPeerName( m_hSocket, lpSockAddr, lpSockAddrLen);
}
	
//---------------------------------------------------------------------------------------
//	GetPeerName()
//	원격 호스트로부터 어드레스와 포트 정보를 얻는다.
//---------------------------------------------------------------------------------------
//	
BOOL CWinSock::GetPeerName( SOCKET hSocket, struct sockaddr* lpSockAddr, int* lpSockAddrLen)
{
//	TRACE( "getpeername()...\n");
	if( ::getpeername( hSocket, lpSockAddr, lpSockAddrLen) == SOCKET_ERROR)
	{
		TRACE( "getpeername() failed\n");
		return	FALSE;
	}

#ifdef	_DEBUG
	SOCKADDR_IN	 ca = *( SOCKADDR_IN*) lpSockAddr;

	TRACE( "GetPeername() 정보\n");
	TRACE( " - 서버 IP : %s\n - 서버 포트 : %d\n", inet_ntoa( ca.sin_addr), ntohs( ca.sin_port));
#endif

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	GetSockName()
//	소켓의 어드레스와 포트를 얻는다. 소켓이 열려 있지 않으면 소켓을 연다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::GetSockName( struct sockaddr* lpSockAddr, int* lpSockAddrLen)
{
	return	GetSockName( m_hSocket, lpSockAddr, lpSockAddrLen);
}

//---------------------------------------------------------------------------------------
//	GetSockName()
//	소켓의 어드레스와 포트를 얻는다. 소켓이 열려 있지 않으면 소켓을 연다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::GetSockName( SOCKET hSocket, struct sockaddr* lpSockAddr, int* lpSockAddrLen)
{
//	TRACE( "getsockname()...\n");
	if( ::getsockname( hSocket, lpSockAddr, lpSockAddrLen) == SOCKET_ERROR)
	{
		TRACE( "getsockname() failed\n");
		return	FALSE;
	}

#ifdef	_DEBUG
	SOCKADDR_IN	 ca = *( SOCKADDR_IN*) lpSockAddr;

	TRACE( "GetSockName() 정보\n");
	TRACE( " - 서버 IP : %s\n - 서버 포트 : %d\n", inet_ntoa( ca.sin_addr), ntohs( ca.sin_port));
#endif

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	GetSockOpt()
//	현재 소켓 옵션의 값을 얻는다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::GetSockOpt( int nOptionName, void* lpOptionValue, int* lpOptionLen, int nLevel)
{
	return	GetSockOpt( m_hSocket, nOptionName, ( LPSTR) lpOptionValue, lpOptionLen, nLevel);
}

//---------------------------------------------------------------------------------------
//	GetSockOpt()
//	현재 소켓 옵션의 값을 얻는다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::GetSockOpt( SOCKET hSocket, int nOptionName, void* lpOptionValue, int* lpOptionLen, int nLevel)
{
//	TRACE( "getsockopt()...\n");
	if( ::getsockopt( hSocket, nLevel, nOptionName, ( LPSTR) lpOptionValue, lpOptionLen) == SOCKET_ERROR)
	{
		TRACE( "getsockopt() failed\n");
		return	FALSE;
	}

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	SetSockOpt()
//	현재 소켓 옵션을 설정한다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::SetSockOpt( int nOptionName, void* lpOptionValue, int lpOptionLen, int nLevel)
{
	return	SetSockOpt( m_hSocket, nOptionName, ( LPSTR) lpOptionValue, lpOptionLen, nLevel);
}

//---------------------------------------------------------------------------------------
//	SetSockOpt()
//	현재 소켓 옵션을 설정한다.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::SetSockOpt( SOCKET hSocket, int nOptionName, void* lpOptionValue, int lpOptionLen, int nLevel)
{
//	TRACE( "setsockopt()...\n");
	if( ::setsockopt( hSocket, nLevel, nOptionName, ( LPSTR) lpOptionValue, lpOptionLen) == SOCKET_ERROR)
	{
		TRACE( "setsockopt() failed\n");
		return	FALSE;
	}

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	IOCtl()
//	입출력 장치의 상태를 조절.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::IOCtl( long lCommand, DWORD* lpArgument)
{
//	TRACE( "ioctlsocket()...\n");
	if( ::ioctlsocket( m_hSocket, lCommand, lpArgument) == SOCKET_ERROR)
	{
		TRACE( "ioctlsocket() failed\n");
		return	FALSE;
	}

	return	TRUE;
}

//---------------------------------------------------------------------------------------
//	IOCtl()
//	입출력 장치의 상태를 조절.
//---------------------------------------------------------------------------------------
//
BOOL CWinSock::IOCtl( SOCKET hSocket, long lCommand, DWORD* lpArgument)
{
//	TRACE( "ioctlsocket()...\n");
	if( ::ioctlsocket( hSocket, lCommand, lpArgument) == SOCKET_ERROR)
	{
		TRACE( "ioctlsocket() failed\n");
		return	FALSE;
	}

	return	TRUE;
}
