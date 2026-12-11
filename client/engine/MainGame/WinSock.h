// WinSock.h: interface for the CWinSock class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_WINSOCK_H__E0F128D1_2113_4697_B5D7_49383BAE24D2__INCLUDED_)
#define AFX_WINSOCK_H__E0F128D1_2113_4697_B5D7_49383BAE24D2__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

//	프로토콜 타입 정의.
//
enum	SOCKET_TYPE	{
	SOCKET_NOTTHING = -1,
	SOCKET_TCP = SOCK_STREAM,
	SOCKET_UDP = SOCK_DGRAM,
};

//	WinSock의 버전을 정의. Ver 2.2
#define	SOCKET_VER	MAKEWORD( 2, 2)

//---------------------------------------------------------------------------------------
//	WinSock2 API 함수들을 클래스화한다.
//---------------------------------------------------------------------------------------
//
class CWinSock
{
public:
	CWinSock();
	virtual ~CWinSock();

protected:
	SOCKET	m_hSocket;		//	소켓 핸들.
	char*	m_chIPAddr;		//	소켓에 연결된 IP 주소.
	char*	m_chName;		//	시스템 이름.
	SOCKET_TYPE	m_SocketType;	//	소켓의 타입. ( TCP/IP, UDP)

public:
	BOOL	Startup( WORD wVersion = SOCKET_VER);
	void	Cleanup( void);	//	WSACleanup()...

	BOOL	FormSocket( SOCKET hSocket);
	//	소켓을 생성.
	BOOL	Create( int nSocketType, BOOL bOverlapped = FALSE, int nAddressFormat = AF_INET);
	//	소켓을 닫는다.
	void	Destroy( void);

	//	소켓을 시스템에 연결한다.
	BOOL	Bind( UINT nSocketPort, LPCTSTR lpszSocketAddr = NULL);
	BOOL	Bind( const struct sockaddr* lpSockAddr, int nSockeAddrLen);
	//	Client의 접속을 기다린다.
	BOOL	Listen( int nConnectionBacklog = SOMAXCONN);
	//	Client의 접속 요청을 승인한다.
	BOOL	Accept( SOCKET* lpConnectedSocket, struct sockaddr* lpSockAddr, int* lpSockAddrLen);

	//	Server에 연결을 시도한다.
	BOOL	Connect( LPCTSTR lpszHostAddr, UINT nHostPort);
	BOOL	Connect( const struct sockaddr* lpSockAddr, int nSockAddrLen);

	//	데이터를 받는다.
	int	Receive( void* lpBuf, int nBufLen, int nFlags = 0)	{	return	Receive( m_hSocket, lpBuf, nBufLen, nFlags);	}
	int Receive( SOCKET hSocket, void* lpBuf, int nBufLen, int nFlags = 0);	
	int ReceiveFrom( void* lpBuf, int nBufLen, struct sockaddr* lpSockAddr, int* lpSockAddrLen, int nFlags = 0);
	int ReceiveFrom( void* lpBuf, int nBufLen, char* lpSockAddr, int& nSockPort, int nFlags = 0);

	//	데이터를 보낸다.
	int Send( const void* lpBuf, int nBufLen, int nFlags = 0)	{	return	Send( m_hSocket, lpBuf, nBufLen, nFlags);	}
	int Send( SOCKET hSocket, const void* lpBuf, int nBufLen, int nFlags = 0);
	int SendTo( const void* lpBuf, int nBufLen, struct sockaddr* lpSockAddr, int lpSockAddrLen, int nFlags = 0);
	int SendToBroadcast( const void* lpBuf, int nBufLen, LPCTSTR lpszHostAddr, UINT nHostPort, int nFlags);

	//	이벤트 발생시 원도우에 메시지를 보내도록 설정한다.
	BOOL	AsyncSelect( HWND hWnd, UINT nMsg, long lEvent = FD_ALL_EVENTS);
	//	이벤트 발생시 이벤트 신호를 발생한다.
	BOOL	EventSelect( WSAEVENT hEvent, long lEvents);

	//	네트워크상에서 이벤트가 발생한 원인을 얻는다.
	BOOL	EnumNetworkEvents( WSAEVENT hEvent, LPWSANETWORKEVENTS lpNetworkEvents);

	char*	GetIPAddress( void)	const	{	return	m_chIPAddr;	}
	char*	GetName( void)	const	{	return	m_chName;	}
	SOCKET	GetSocket( void)	const	{	return	m_hSocket;	}
	SOCKET_TYPE	GetSocketType( void)	const	{	return	m_SocketType;	}

	//	원격 호스트로부터 어드레스와 포트 정보를 얻는다.
	BOOL	GetPeerName( struct sockaddr* lpSockAddr, int* lpSockAddrLen);
	BOOL	GetPeerName( SOCKET hSocket, struct sockaddr* lpSockAddr, int* lpSockAddrLen);
	//	소켓의 어드레스와 포트를 얻는다. 소켓이 열려 있지 않으면 소켓을 연다.
	BOOL	GetSockName( struct sockaddr* lpSockAddr, int* lpSockAddrLen);
	BOOL	GetSockName( SOCKET hSocket, struct sockaddr* lpSockAddr, int* lpSockAddrLen);

	//	현재 소켓 옵션의 값을 얻는다.
	BOOL	GetSockOpt( int nOptionName, void* lpOptionValue, int* lpOptionLen, int nLevel = SOL_SOCKET);
	BOOL	GetSockOpt( SOCKET hSocket, int nOptionName, void* lpOptionValue, int* lpOptionLen, int nLevel = SOL_SOCKET);
	//	현재 소켓 옵션을 설정한다.
	BOOL	SetSockOpt( int nOptionName, void* lpOptionValue, int lpOptionLen, int nLevel = SOL_SOCKET);
	BOOL	SetSockOpt( SOCKET hSocket, int nOptionName, void* lpOptionValue, int lpOptionLen, int nLevel = SOL_SOCKET);

	//	입출력 장치의 상태를 조절.
	int	IOCtl( long lCommand, DWORD* lpArgument);
	int IOCtl( SOCKET hSocket, long lCommand, DWORD* lpArgument);
};

#endif // !defined(AFX_WINSOCK_H__E0F128D1_2113_4697_B5D7_49383BAE24D2__INCLUDED_)
