// SocketClient.h: interface for the CSocketClient class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_SOCKETCLIENT_H__F0B3A414_5BE7_49DD_A42E_CC48C6AE2441__INCLUDED_)
#define AFX_SOCKETCLIENT_H__F0B3A414_5BE7_49DD_A42E_CC48C6AE2441__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <queue>	//	STL.
#include "WinSock.h"

#define	WM_SOCKETMSG	( WM_USER + 1)

LRESULT CALLBACK WindowSocketProc(HWND, UINT, WPARAM, LPARAM);
HWND MakeWorkerWindow(void);

class CSocketClient  
{
public:
	CSocketClient();
	virtual ~CSocketClient();


    BOOL    Create( const struct sockaddr* lpServerAddr);		//	멤버 변수를 초기화한다.
    BOOL    Create( LPCTSTR lpServerAddr, unsigned short snPort);	//	클라이언트를 시작.
	void	Destroy( void);

	BOOL	Connect( void);	//	연결.
	void	DisConnect( void);	//	끊기.

	BOOL	IsConnected( void);
	BOOL	OnRecv( void);
	void	OnWrite();

	BOOL	SendPacket( LPBYTE lpPacket, int nSize);

	BOOL	SendPacketAll();
#ifdef	RECV
	int		GetPacketNum()	{	return	m_cRecvQueue.GetCount();	}
	LPBYTE	RecvPacket( void);
#endif
protected:

private:

public:

protected:
//	queue<LPPACKET>*	m_lpRecvQueue;	//	받는 큐.
#ifdef	RECV
	CQueue	m_cRecvQueue;
#endif

	int		m_nTotalSendBytes;
	BYTE	m_lpSendBuffer[16384];
	BYTE	m_lpRecvBuffer[MAX_PACKET_LENGTH];
	int		m_nTotalRecv;
	int		m_nBytesBuffer;
	int		m_nPacketSize;
private:
	CWinSock*	m_lpSocket;
	BOOL	m_bConnected;

	// address of peer and mine.
	SOCKADDR_IN		m_Peer_sin;				// save server address.
	unsigned short	m_nPort;

	HWND	m_hWnd;
};

#endif // !defined(AFX_SOCKETCLIENT_H__F0B3A414_5BE7_49DD_A42E_CC48C6AE2441__INCLUDED_)
