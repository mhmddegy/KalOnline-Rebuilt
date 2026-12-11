#include "StdAfx.h"
#include "ksocket.h"
#include "SocketClient.h"
#include "utility.h"
#include "HyperElement.h"

#include "GameData/GameCharacter.h"
#include "GameData/GameUser.h"
#include "GameData/GameMonster.h"
#include "GameData/GameItem.h"
#include "GameData/GameEffect.h"
#include "GameData/GameEnv.h"
#include "KGameSys.h"
#include "KGameSysex.h"
#include "roam.h"
#include "mmap.h"
#include "SunLight.h"
#include "../common/common.h"
#include "KControl.h"	// g_cEvent
#include "XSound.h"
#include <time.h>
#include "XMacro.h"
#include "gamedata/GameNpc.h"


#include "CControlEX.h"

#include "network/CSocketMsg.h"


#define CANNON_ZOOM 120.0f


using namespace KGameSys;

namespace KSocket
{
	char	g_chEncodeNum = 0;	//	통신 보안 코드 번호.
	char	g_chDecodeNum = 0;	//	통신 보안 코드 번호.


	CSocketClient*	g_lpClient = NULL;	//	소켓 클래스 할당.
	int	g_nServer = -1;
	int	g_nTimeStart;
	float m_fRecvTime=0;
	float m_fWriteTime=0;



}

int	g_nVersion;

BOOL KSocket::CreateSocket( void)
{
	if( NULL != g_lpClient)	//	소켓 클래스가 없어야 한다.
		DestroySocket();

	g_lpClient = new CSocketClient;	//	소켓 클래스 할당.
	if( NULL == g_lpClient)
		return FALSE;


	return	TRUE;
}

void KSocket::DestroySocket( void)
{
	KMailSystem::ResetMailSession();

	g_chEncodeNum = 0;	//	코드표 번호 초기화.
	g_chDecodeNum = 0;	//	코드표 번호 초기화.

	if( g_lpClient)
		g_lpClient->Destroy();

	SAFE_DELETE( g_lpClient);	//	소켓 해제. ( ClientShutdown())
}

BOOL KSocket::Connect( void)
{
	if( NULL == g_lpClient)
		return	FALSE;

	g_chEncodeNum = 0;	//	코드표 번호 초기화.
	g_chDecodeNum = 0;	//	코드표 번호 초기화.
	return	g_lpClient->Connect();	//	서버 연결.
}

void KSocket::DisConnect( void)
{
	g_chEncodeNum = 0;	//	코드표 번호 초기화.
	g_chDecodeNum = 0;	//	코드표 번호 초기화.

	if( NULL == g_lpClient)
		return;

	g_lpClient->DisConnect();	//	연결 해제.
}

BOOL KSocket::ConnectServer( LPCTSTR lpszIP, int nPort)
{
	if( NULL == g_lpClient)
		return	FALSE;

	//	IP,PORT 검사.
	if( NULL == *lpszIP || 0 == nPort)
		return	FALSE;

	//	시작.
	if( !g_lpClient->Create( lpszIP, ( unsigned short) nPort))
	{
		// KMessageBox( "서버 접속 초기화에 실패했습니다.\n재 접속 하세요", ...);
		TRACE( "서버 접속 초기화에 실패했습니다\n");
		return	FALSE;
	}

	HCURSOR hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
	//	DWORD	dwStartTime = GetTickCount();
	if( !Connect())	//	접속.
	{
		//#ifdef _DEBUG
		TRACE( "서버 접속하지 못했습니다.\n");
		SetCursor(hCursor);
		return FALSE;
		//#endif
		//	5초가 넘으면...
		//		if( GetTickCount() - dwStartTime > 5000)
		//		{
		// KMessageBox( "서버 접속 제한 시간을 초과했습니다.\n재 접속 하세요.", ...);
		//			TRACE( "서버 접속 제한 시간을 초과했습니다\n");

		//			return	FALSE;	//	연결 실패.
		//		}
	}

	SetCursor(hCursor);
	return	TRUE;	//	연결 성공.
}


BOOL KSocket::WritePacket(BYTE byType, ...)
{
    if( KMainCharInfo::m_bReStart)
	    return FALSE;

	// LPPACKET	lpstPacket = new PACKET;
	static PACKETBUFFER packet;

	// 패킷의 타입. 타입이라기 보다 패킷의 ID가 더어울릴듯한데!!!

    packet.nType = byType;			//	TYPE.

	// 가변인자 사용 문법
	// va_list변수 선언, va_start로 초기화, va_arg로 변수 얻어 사용 va_end로 끝
	// byType는 뒤에 사용할 가변인자들의 포멧!!!(type보다 format가 더 나았을 듯!!!)
	va_list	vaList;
	va_start( vaList, byType);	//	시작.	
	char *end = WritePacketV( ( char*) packet.data, vaList);
	    
    va_end( vaList);



	// 패킷을 사용한 사이즈 계산, 기발한 아이디어이다!!!
	int nSize = packet.nSize = end - (char *) &packet;


	// Encode( g_chEncodeNum++ & 63, packet.sStr, nSize - PACKET_RESERVED_LENGTH);	//	ENCODE. 
	Encode( g_chEncodeNum++ & 63, &(packet.nType), 1 + nSize - PACKET_RESERVED_LENGTH);	//	ENCODE. // 패킷타입암호화

	BOOL bRet = FALSE;
	if( NULL != g_lpClient)
		bRet = g_lpClient->SendPacket( ( LPBYTE)&packet, nSize);

	m_fWriteTime = g_fCurrentTime;

	return	bRet;
}


// 핵쉴드 코드 정리용 
// 기존의 코드는 지저분하게 밖에서 CRC유무를 체크하였거나 
// 아래에서 누가 만든건지 몰라도 지저분하게 만든것을 사용하였으나
// 이를 정리하였다.
// WritePacket2의 비효율적인 부분을 수정하였으며 주석을 추가하였다.

BOOL KSocket::WritePacketAutoCrc(BYTE byType, ...)
{
    if( KMainCharInfo::m_bReStart)
        return FALSE;
    
    static PACKETBUFFER packet;

    // 패킷의 타입. 타입이라기 보다 패킷의 ID가 더어울릴듯한데!!!
    packet.nType = byType;


    // 가변인자 사용 문법
    // va_list변수 선언, va_start로 초기화, va_arg로 변수 얻어 사용 va_end로 끝
    // byType는 뒤에 사용할 가변인자들의 포멧!!!(type보다 format가 더 나았을 듯!!!)
    va_list	vaList;
    va_start( vaList, byType);	//	시작.   

    char* end = NULL;

    end = WritePacketV( ( char*) packet.data, vaList);

    va_end( vaList);



    // 패킷을 사용한 사이즈 계산, 기발한 아이디어이다!!!
    int nSize = packet.nSize = end - (char *) &packet;

    // 최종적으로 만들어진 패킷에 U를 추가한다.
    // 하는법은 사이즈 + u만큼 추가하여 ALLOCLK를 호출하여 메모리 할당
    // 추가 메모리를 할당하고 이전 상태에서 타입부분 다음에 U를 추가하고


    // Encode( g_chEncodeNum++ & 63, packet.sStr, nSize - PACKET_RESERVED_LENGTH);	//	ENCODE. 
    Encode( g_chEncodeNum++ & 63, &(packet.nType), 1 + nSize - PACKET_RESERVED_LENGTH);	//	ENCODE. // 패킷타입암호화

    BOOL bRet = FALSE;
    if( NULL != g_lpClient)
        bRet = g_lpClient->SendPacket( ( LPBYTE)&packet, nSize);

    m_fWriteTime = g_fCurrentTime;

    return	bRet;
}


BOOL KSocket::WritePacket2(BYTE byType, ...)
{
	if( KMainCharInfo::m_bReStart)
		return FALSE;

	// LPPACKET	lpstPacket = new PACKET;
	static PACKETBUFFER packet;

	PACKETBUFFER buffer;
	char* pBegin = ( char*) &buffer;
	char* p = pBegin;


	packet.nType = byType;			//	TYPE.


	va_list	vaList;
	char *end ;

	va_start( vaList, byType);	//	시작.

	end = WritePacketV( ( char*) packet.data, vaList);
	va_end( vaList);

	int nSize = packet.nSize = end - (char *) &packet;


	// Encode( g_chEncodeNum++ & 63, packet.sStr, nSize - PACKET_RESERVED_LENGTH);	//	ENCODE. 
	Encode( g_chEncodeNum++ & 63, &(packet.nType), 1 + nSize - PACKET_RESERVED_LENGTH);	//	ENCODE. // 패킷타입암호화

	BOOL bRet = FALSE;
	if( NULL != g_lpClient)
		bRet = g_lpClient->SendPacket( ( LPBYTE)&packet, nSize);

	m_fWriteTime = g_fCurrentTime;

	return	bRet;
}


BOOL KSocket::OnRecv( LPPACKETBUFFER packet)
{
#ifdef _SOCKET_TEST
	m_fRecvTime = g_fCurrentTime;

	//	암호를 푼다.( CheckSum)
	//Decode( g_chDecodeNum, packet->sStr, packet->nSize - PACKET_RESERVED_LENGTH);	//	DECODE.
	Decode( g_chDecodeNum, &(packet->nType), 1 + packet->nSize - PACKET_RESERVED_LENGTH);	//	DECODE.// 패킷타입암호화

	char* p = packet->data;




    // process msg
    ProcessSocketMsg(packet->nType, p, packet->nSize - PACKET_RESERVED_LENGTH);

    switch( packet->nType)
	{

//////////////////////////////////////////////////////////////////////////
// 고급 낚시 이벤트 결과 패킷
//////////////////////////////////////////////////////////////////////////
// Result Packet
//////////////////////////////////////////////////////////////////////////
// 가계 정보
	case S2C_STORAGEINFO:
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "putoutstorage");
			if( pView)
				p=pView->ProcessPacket( p);
		}
		break;


	case S2C_QUESTINFO:
		{
			BYTE byCount;
			p = ReadPacket( p, "b", &byCount);
			KMainCharInfo::m_vQuestInfo.clear();
			std::vector< KMainCharInfo::QuestInfo>().swap( KMainCharInfo::m_vQuestInfo);

			for( unsigned int i = 0; i < byCount; ++i)
				p = KMainCharInfo::InsertOrChangeQuestInfo( p);
		}
		break;

	case S2C_SAVEQUEST:
		{
			p = KMainCharInfo::InsertOrChangeQuestInfo( p);
		}
		break;

	case S2C_UPDATEPARTY:
		{
			p = KPartySystem::UpdatePartyMemberInfo( p);
			KPartySystem::OnChangeCount();
		}
		break;

	case S2C_PARTYMEMPOS:
		{
			BYTE byCount;
			p = ReadPacket( p, "b", &byCount);
			for( int i = 0 ; i < byCount; ++i)
				p = KPartySystem::UpdatePartyMemberPosition( p);

			KPartySystem::OnChangeCount();
		}
		break;

	case S2C_PARTYINFO:
		{
			BYTE byCount;
			p = ReadPacket( p, "b", &byCount);
			KPartySystem::m_vParty.clear();
			std::vector< KPartySystem::PartyMember>().swap( KPartySystem::m_vParty);

			for( int i = 0 ; i < byCount; ++i)
				p = KPartySystem::UpdatePartyMember( p);

			KPartySystem::OnChangeCount();			
		}
		break;

	case S2C_ASKPARTY:
		{
			int id;
			p = ReadPacket( p, "d", &id);
			if( !KWindowCollector::Find( "bazaa"))
			{
				CGameTarget* pTarget = CGame_Character::FindCharacter( id);
				if( pTarget) {
					if ( !KUset_bMsgAccept[1] )
                    {
                        KSocket::WritePacketAutoCrc(C2S_ANS_ASKPARTY, "bd", 0, id);
						break;
					}
					else
					{
						std::string msg = KMsg::Make( 252, pTarget->m_pCharaterName);
						KWindowCollector::MBox( msg.c_str(), MB_YESNO, KWindowCollector::ACTION_PARTY, id);
						break;
					}
				}
				ASSERT( pTarget);				
			}
			else
			{
                KSocket::WritePacketAutoCrc(C2S_ANS_ASKPARTY, "bd", 0, id);
			}
		}
		break;

	case S2C_SKILLUP:
		KMainCharInfo::UpdateSkillInfo( p);
		break;

	case S2C_SKILLINFO:
		KMainCharInfo::SetSkillInfo( p);
		break;

	case S2C_SHOWOFFITEM:
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "trade");
			if( pView)
				p=pView->ProcessPacket( p);
		}
		break;

	case S2C_CLOSETRADE:
		{
			BYTE byAns;
			p = ReadPacket( p, "b", &byAns);
			switch( byAns)
			{
			case 0:
				KGameSys::AddInfoMessage( KMsg::Get( 172));
				break;
			case 1:
				KGameSys::AddInfoMessage( KMsg::Get( 174));
				KWindowCollector::CloseReservation( "trade");
				break;
			case 2:
				KGameSys::AddInfoMessage( KMsg::Get( 175));
				KWindowCollector::CloseReservation( "trade");
				break;
			case 3:
				// KWindowCollector::MBox( 178, MB_OK);
				KGameSys::AddInfoMessage( KMsg::Get( 178));
				KWindowCollector::CloseReservation( "trade");
				break;
			default:
				// KWindowCollector::MBox( 179, MB_OK);
				KGameSys::AddInfoMessage( KMsg::Get( 179));
				break;
			}
		}
		break;

	case S2C_OPENTRADE:
		{
			BYTE byAns;
			int id;
			p = ReadPacket( p, "bd", &byAns, &id);
			if( byAns == 0 ) {
				KGameSys::AddInfoMessage( KMsg::Get( 169));
			} else {
				KWindowCollector::Trade( id);
			}
		}
		break;

	case S2C_ASKTRADE:
		{
			int id;
			p = ReadPacket( p, "d", &id);

			if( !KWindowCollector::Find( "bazaa"))
			{
				CGameTarget* pTarget = CGame_Character::FindCharacter( id);
				if( pTarget) {
					if ( !KUset_bMsgAccept[0] )
					{
                        KSocket::WritePacketAutoCrc(C2S_ANS_ASKTRADE, "bd", 0, id);
						break;
					}
					else
					{

						std::string msg;
						if( pTarget->m_dwGState & CGS_ONPK)
							msg = KMsg::Make( 167, KMsg::Get( 548));
						else
							msg = KMsg::Make( 167, pTarget->m_pCharaterName);
						KWindowCollector::MBox( msg.c_str(), MB_YESNO, KWindowCollector::ACTION_TRADE, id);
						break;
					}
				}
#ifdef _DEBUG
				else
				{
					TRACE("Error S2C_ASKTRADE ID(%d), time(%8.3f)\n", id, g_fCurrentTime);
					ASSERT(pTarget);
				}			
#endif
			}
			else
			{            
                KSocket::WritePacketAutoCrc(C2S_ANS_ASKTRADE, "bd", 0, id);
			}
		}
		break;

	case S2C_ASKPVP:
		{
			int id;
			p = ReadPacket( p, "d", &id);
			if( !KWindowCollector::Find( "bazaa"))
			{
				if( !KUset_bMsgAccept[2])
				{
                    KSocket::WritePacketAutoCrc(C2S_ANS_ASKPVP, "bd", 0, id);
					break;
				}
				else
				{
					CGameTarget* pTarget = CGame_Character::FindCharacter( id);
					if( pTarget) {
						std::string msg = KMsg::Make( 539, pTarget->m_pCharaterName);
						KWindowCollector::MBox( msg.c_str(), MB_YESNO, KWindowCollector::ACTION_PVP, id);
					}
				}
			}
			else
			{
                KSocket::WritePacketAutoCrc(C2S_ANS_ASKPVP, "bd", 0, id);
			}

		}
		break;
	case S2C_MLM:
		{
			BYTE byType;			
			p = ReadPacket( p, "b", &byType);

			switch( byType)
			{
			case MLM_C_ASK1:
				{
					int id;
					char* szName=NULL;
					p = ReadPacket( p, "ds", &id, &szName);

					std::string msg = KMsg::Make( 662, szName);
					KWindowCollector::MBox( msg.c_str(), MB_YESNO, KWindowCollector::ACTION_MLM, id );
				} break;
			case MLM_C_INFO:
				{
					KHyperView* pView = (KHyperView*)( KWindowCollector::Find( "masterpeople" ) );
					if ( pView )
					{
						pView->ProcessPacket( p);
					}
				} break;
			case MLM_C_ASK2:
				{
					int id;
					char* szName=NULL;
					p = ReadPacket( p, "ds", &id, &szName);

					std::string msg = KMsg::Make( 714, szName, KMainCharInfo::m_szName.c_str(), szName);
					KWindowCollector::MBox( msg.c_str(), MB_YESNO, KWindowCollector::ACTION_MLM, id);
				} break;
			case MLM_C_MSG:
				{
					p = KMasterSystem::SetMasterNotice( p);
				}
				break;
			}
		}
		break;
	case S2C_FRD:
		{
			BYTE byType;			
			p = ReadPacket( p, "b", &byType);
			switch( byType)
			{
			case FRD_C_INSERT:
				p = KFriendSystem::Add_Friend( p);
				break;
			case FRD_C_DELETE:
				p = KFriendSystem::Del_Friend( p);
				break;
			case FRD_C_LIST:
				p = KFriendSystem::Insert_Friend( p);
				break;
			case FRD_C_REFRESH:
				{
					KHyperView* pView = (KHyperView*) KWindowCollector::Find("friend_post");
					if( pView)
						p = pView->ProcessPacket( p);

				}break;
			}
		}
		break;
	case S2C_MAIL:
		{
			const int payloadSize = packet->nSize - PACKET_RESERVED_LENGTH;
			if (payloadSize < 1)
				break;
			BYTE byType;			
			p = ReadPacket( p, "b", &byType);
			switch( byType)
			{
			case MAIL_C_SEND_RESULT:
				{
					BYTE byResult;			
					p = ReadPacket( p, "b", &byResult);
					switch( byResult)
					{
					case MAIL_SR_SUCCESS:
						p = KGameSys::SuccessSendMailMessage( p);								
						break;
					case MAIL_SR_LIMITMAX:
						KGameSys::AddInfoMessage( KMsg::Get( 965), TEXTCOLOR_FAILED);
						break;
					case MAIL_SR_NOTEXISTPLAYER:
						KGameSys::AddInfoMessage( KMsg::Get( 405), TEXTCOLOR_FAILED);
						break;
					case MAIL_SR_NOTENOUGHMONEY:
						KGameSys::AddInfoMessage( KMsg::Get( 974), TEXTCOLOR_FAILED);
						break;
					case MAIL_SR_NOTEXISTITEM:
						KGameSys::AddInfoMessage( KMsg::Get( 975), TEXTCOLOR_FAILED);
						break;
					}
				} break;
			case MAIL_C_LIST:
				{
					KMailSystem::SetMailList(p, payloadSize - 1);
				} break;
			case MAIL_C_MSG:
				{
					KHyperView* pView = (KHyperView*) KWindowCollector::Find( "friend_post_read");
					if( pView)
						p = pView->ProcessPacket( p);
				} break;
			case MAIL_C_UPDATEINFO:
				{
					p = KMailSystem::UpdateInfo_Mail( p);
				} break;
			}
		}
		break;

    //////////////////////////////////////////////////////////////////////////
    // NPC 스크립트
	case S2C_SENDHTML:
		{
			/*
			WORD wHyperText;
			p = ReadPacket( p, "w", &wHyperText);
			char buf[ MAX_PATH];
			sprintf( buf, "s%06d", wHyperText);
			KWindowCollector::Load( buf, TRUE);
			*/
			int nHtml;

			p = ReadPacket( p, "d", &nHtml);

			if ( nHtml > 700000 && nHtml < 800000 )
			{
				if( !g_cEvent.IsActive())
					g_cEvent.Begin(nHtml);
			}
			else
			{
                CHyperView* pChyperview = NULL;
				char buf[ MAX_PATH];
				sprintf( buf, "s%06d", nHtml);


                if (!(pChyperview = KWindowCollector::Find(buf)))
                    pChyperview = KWindowCollector::Load( buf, TRUE);



//#ifdef DEF_2007_CRISMAS_OEN_071112

			}
		}
		break;





	case S2C_UPDATEMPROPERTY:
		{
			int nID;
			BYTE byType;
			p = ReadPacket( p, "db", &nID, &byType);

			CGameTarget* pTarget = CGame_Character::FindCharacter(nID);
			if ( pTarget )
			{
				switch( byType)
				{
				case P_HP:
					{
						int nMaxHP;
						p = ReadPacket( p, "d", &nMaxHP);
						KGameSys::ChangeTargetMaxHp( nID, nMaxHP);
					} break;
				case P_CURHP:
					{
						int nHP;
						p = ReadPacket( p, "d", &nHP);
						KGameSys::OnDamage( nID, nHP, 0, 0, 0);
					} break;
				case P_MSPEED:
					{
						short speed;
						p = ReadPacket( p, "w", &speed);
						pTarget->m_speedValue = speed;
					} break;
				case P_ASPEED:
					{
						short Aspeed;
						p = ReadPacket( p, "w", &Aspeed);
						pTarget->m_nAddAttackSpeed = Aspeed;
					} break;
				}
			}
#ifdef _DEBUG
			else
			{
				TRACE("Error S2C_UPDATEMPROPERTY ID(%d) Type(%d), time(%8.3f)\n", nID, byType, g_fCurrentTime);
				ASSERT(pTarget);
			}
#endif
		}
		break;

	case S2C_ALIVE:
		{
			//KSocket::WritePacket( C2S_ALIVE, "d", GetTickCount());

			int nAppTime = (int)(DXUtil_Timer( TIMER_GETAPPTIME ) * 1000.0f);

            KSocket::WritePacketAutoCrc(C2S_ALIVE, "d", nAppTime);
		}
		break;

	case S2C_NOTICE:
		{
			char* pInfoStr;
			p = ReadPacket( p, "s", &pInfoStr);

			BOOL bFlag = FALSE;
			BOOL bFirstLine = TRUE;
			unsigned int i=0;
			char szTemp[MAX_PATH]={0,};
			char szEnter[10]={0,};

			// 새로운 방식을 공지인가 확인하자.
			for( i=0; i<strlen( pInfoStr); i++)
			{			
				sprintf( szTemp, "%d", pInfoStr[i]);
				if( !strcmp( szTemp, "13"))
				{
					bFlag = TRUE;
					break;
				}
			}

			// 새로운 방식을 공지이다. 흠...
			if( bFlag)
			{
				sprintf( szTemp, "");
				for( i=0; i<strlen( pInfoStr); i++)
				{						
					sprintf( szEnter, "%d", pInfoStr[i]);
					if( strcmp( szEnter, "13"))					
						strncat( szTemp, &pInfoStr[i], 1);
					else
					{						
						if( bFirstLine)
						{							
							std::strstream s;
							s << KMsg::Get( 113) << " " << szTemp << std::ends;	

							KGameSys::AddNoticeString( s.str(), TEXTCOLOR_INFOMSG);	

							bFirstLine = FALSE;
						}
						else								
							KGameSys::AddNoticeString( szTemp, TEXTCOLOR_INFOMSG);

						sprintf( szTemp, "");
						i+=1;
					}
				}
				if( strlen( szTemp) > 0)
					KGameSys::AddNoticeString( szTemp, TEXTCOLOR_INFOMSG);
			}
			else
			{
				std::strstream s;
				s << KMsg::Get( 113) << " " << pInfoStr << std::ends;

				KGameSys::AddNoticeString( s.str(), TEXTCOLOR_INFOMSG);						
			}		
		}
		break;
	case S2C_NOTICE_2: //diob= 비무공지: 화면 위쪽 중앙에 나타난다.
		{
			char* pInfoStr;
			p = ReadPacket( p, "s", &pInfoStr);

			BOOL bFlag = FALSE;
			BOOL bFirstLine = TRUE;
			unsigned int i=0;
			char szTemp[MAX_PATH]={0,};
			char szEnter[10]={0,};

			// 새로운 방식을 공지인가 확인하자.
			for( i=0; i<strlen( pInfoStr); i++)
			{			
				sprintf( szTemp, "%d", pInfoStr[i]);
				if( !strcmp( szTemp, "13"))
				{
					bFlag = TRUE;
					break;
				}
			}

			// 새로운 방식을 공지이다. 흠...
			if( bFlag)
			{				
				sprintf( szTemp, "");
				for( i=0; i<strlen( pInfoStr); i++)
				{						
					sprintf( szEnter, "%d", pInfoStr[i]);
					if( strcmp( szEnter, "13"))					
						strncat( szTemp, &pInfoStr[i], 1);
					else
					{						
						if( bFirstLine)
						{							
							std::strstream s;
							s << KMsg::Get( 113) << " " << szTemp << std::ends;	

							//							KGameSys::AddNoticeString( s.str(), TEXTCOLOR_INFOMSG);	
							KGameSys::SetScreeninfo(5, s.str());

							bFirstLine = FALSE;
						}
						else								
							//							KGameSys::AddNoticeString( szTemp, TEXTCOLOR_INFOMSG);
							KGameSys::SetScreeninfo(5, szTemp);

						sprintf( szTemp, "");
						i+=1;
					}
				}
				if( strlen( szTemp) > 0)
					KGameSys::SetScreeninfo(5, szTemp);
				//					KGameSys::AddNoticeString( szTemp, TEXTCOLOR_INFOMSG);
			}
			else
			{
				std::strstream s;
				s << KMsg::Get( 113) << " " << pInfoStr << std::ends;

				KGameSys::SetScreeninfo(5, s.str());

				//				KGameSys::AddNoticeString( s.str(), TEXTCOLOR_INFOMSG);						
			}		
		}
		break;
	case S2C_TRASHITEM:
		{
			if ( VERSION( 4, 5, 6, 0 ) )
			{
				int nIID;
				BYTE byType;

				ReadPacket( p, "db", &nIID, &byType );

				if ( byType == TL_TRADEBYSTALL)
				{
					CItemInfo* pInfo = KMainCharInfo::FindItemFromIID( nIID);
					if( pInfo)
					{
						KMacro::CItem* pItem = KMacro::FindItem( pInfo->wIndex);
						if( pItem && pItem->m_nBigClass != IC_MONEY)
						{
							KGameSys::AddInfoMessage( KMsg::Make( 365, pItem->GetItemName()).c_str());
						}
					}	
				}
			}

			KMainCharInfo::BeginMoneyChange();

			KMainCharInfo::DeleteItem( p);
			KMainCharInfo::OnChangeItemList();

			KMainCharInfo::EndMoneyChange(0);
		}
		break;

	case S2C_PUTONITEM:
	case S2C_PUTOFFITEM:
		{
			int nPID;
			int nIID;
			WORD wItemIndex;
			CItemInfo* pInfo ;
			p = ReadPacket( p, "ddw", &nPID, &nIID, &wItemIndex);

			if( CGame_Character::m_Master && nPID == CGame_Character::m_Master->m_CharaterID) 
            {
				pInfo= KMainCharInfo::FindItemFromIID( nIID);
				if( pInfo) {
					if( packet->nType == S2C_PUTONITEM)
						pInfo->PutOn();
					else 
						pInfo->PutOff();

					KMainCharInfo::OnChangeItemList();
				}
			}

			CGameTarget * pTarget =  CGame_Character::FindCharacter(nPID);
			pTarget->m_dwGState;
			if( pTarget && pTarget->m_byKind == CK_PLAYER ) {
				KMacro::CItem* pItem= KMacro::FindItem( wItemIndex);
				if( pItem)
				{
					// 상태가 PK이면 투구 대신 직업에 맞는 '탈' 아이템을 착용한다.
					if( pItem->m_nSmallClass == ISC_HELMET)
					{
						if( !(pTarget->m_dwGState & CGS_ONPK) )
						{

								pItem->WearItem( (CGameUser*)pTarget, S2C_PUTONITEM == packet->nType);	// 기본 코드...할로윈 이벤트 후에도 유지							
						}
					}
					/*#ifndef _SDW_DEBUG	// 새로운 자객 시스템
					else if( pItem->m_nSmallClass == ISC_MASK)
					{
					KMacro::CItem* pItemHelmet = KMacro::FindItem( pTarget->m_nHelmetItemIndex);
					if( S2C_PUTONITEM == packet->nType)
					{						
					if( pItemHelmet)
					pItemHelmet->WearItem( (CGameUser*)pTarget, 0);					

					pItem->WearItem( (CGameUser*)pTarget, S2C_PUTONITEM == packet->nType);
					}
					else
					{
					pItem->WearItem( (CGameUser*)pTarget, S2C_PUTONITEM == packet->nType);

					if( pItemHelmet)
					pItemHelmet->WearItem( (CGameUser*)pTarget, 1);	
					}
					}
					#endif*/
					else
						pItem->WearItem((CGameUser*)pTarget, S2C_PUTONITEM == packet->nType);

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
					if( S2C_PUTONITEM == packet->nType)
					{						
						if( pItem->m_nSmallClass == ISC_HELMET)
						{
							pTarget->SetHelmetItemIndex( wItemIndex);							
						}
						else if( pItem->m_nSmallClass == ISC_BOOTS)
							pTarget->SetBootsItemIndex( wItemIndex);
						else if( pItem->IsWeapon())
						{
							pTarget->SetWeaponItemIndex( wItemIndex);
							//if( CGame_Character::m_Master && nPID == CGame_Character::m_Master->m_CharaterID) 
							//	pTarget->SetWeaponItemInfo(*pInfo);
						}
					}
					else
					{						
						if( pItem->m_nSmallClass == ISC_HELMET)
							pTarget->SetHelmetItemIndex( 0);
						else if( pItem->m_nSmallClass == ISC_BOOTS)
							pTarget->SetBootsItemIndex( 0);
						else if( pItem->IsWeapon())
						{
							pTarget->SetWeaponItemIndex( 0);
							//if( CGame_Character::m_Master && nPID == CGame_Character::m_Master->m_CharaterID) 
							//	pTarget->SetWeaponItemInfo(0);
						}
					}
#else
					if( S2C_PUTONITEM == packet->nType)
					{						
						if( pItem->m_nSmallClass == ISC_HELMET)
							pTarget->SetHelmetItemIndex( wItemIndex);
						else if( pItem->m_nSmallClass == ISC_BOOTS)
							pTarget->SetBootsItemIndex( wItemIndex);
						else if( pItem->IsWeapon())
							pTarget->SetWeaponItemIndex( wItemIndex);
					}
					else
					{						
						if( pItem->m_nSmallClass == ISC_HELMET)
							pTarget->SetHelmetItemIndex( 0);
						else if( pItem->m_nSmallClass == ISC_BOOTS)
							pTarget->SetBootsItemIndex( 0);
						else if( pItem->IsWeapon())
							pTarget->SetWeaponItemIndex( 0);
					}
#endif 					

				}
			}
#ifdef _DEBUG
			else
			{
				TRACE("Error S2C_PUTONITEM ID(%d), time(%8.3f)\n", nIID, g_fCurrentTime);
				ASSERT(pTarget);
			}
#endif
		}
		break;
	case S2C_REMOVEITEM:
		{
			int nPID;
			p = ReadPacket( p, "d", &nPID);

			CGame_Item::DeleteItem(nPID);

		}
		break;

	case S2C_INSERTITEM:
	case S2C_INSERT_SITEM: //diob=아이템 생성 0
		{
			BYTE nType = (packet->nType==S2C_INSERTITEM?0:1);
			KMainCharInfo::BeginMoneyChange();
			if (KMainCharInfo::InsertItem(p, nType, packet->nSize - PACKET_RESERVED_LENGTH))
				KMainCharInfo::OnChangeItemList();
			KMainCharInfo::EndMoneyChange(nType);
		}
		break;

	case S2C_UPDATEITEMINFO: // 아이템 인챈트 정보 업데이트 //diob=아이템 정보 업데이트 2
		if (KMainCharInfo::InsertItem(p, 2, packet->nSize - PACKET_RESERVED_LENGTH))
			KMainCharInfo::OnChangeItemList( 2);
		break;

	case S2C_UPDATEITEMNUM: // 아이템 개수 추가 메시지
	case S2C_UPDATE_SITEMNUM: //diob=아이템 업데이트 1
		{
			int nIID;
			int nNum;
			BYTE byType;

			// 받은 패킷은 아이템 인덱스, 개수, 타입?
			ReadPacket( p, "ddb", &nIID, &nNum, &byType );

			BYTE nType = ( packet->nType==S2C_UPDATEITEMNUM ? 0 : 1 );

			KMainCharInfo::BeginMoneyChange();

			// 회복 아이템 사용시 CoolTime 적용
			if ( byType == TL_USE || byType == TL_USEPAYITEM)
            {
				CItemInfo* pInfo = KMainCharInfo::FindItemFromIID( nIID);

				if ( pInfo ) 
                {
					KMacro::CItem* pItem = KMacro::FindItem( pInfo->wIndex);

					if ( pItem && ( pItem->m_nCoolTime > 0 || (pItem->m_nSmallClass == ISC_REFRESH && pItem->m_byLimitLevel))) 
                    {
						KGameSys::AddInfoMessage( KMsg::Make( 677, pItem->GetItemName()).c_str(), KGameSys::TEXTCOLOR_BLUE, KGameSys::MSG_ITEMUSE);	

						for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i) 
                        {						
							CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];

							KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);

							if ( !pItemDB )
								continue;

							if ( pItemDB->IsUseable() && pItem->m_nSmallClass == pItemDB->m_nSmallClass )
							{	
								if ( r.wIndex == pInfo->wIndex )
								{
									pItemDB->SetCoolTime( pItem->m_nCoolTime );
									pItemDB->BeginDelayTimer(); // DIOB 쿨타임 회복제
								}
							}
						}// end for
					}
				}
			}
            // 상점을 통해 아이템 구매시
			else if( byType == TL_TRADEBYSTALL && ( KMainCharInfo::m_dwGState & CGS_ONSTALL ) )
			{
				// 다 팔렸음
				if( nNum == 0) 
                {
					CItemInfo* pInfo = KMainCharInfo::FindItemFromIID( nIID);
					if( pInfo) 
                    {
						KMacro::CItem* pItem = KMacro::FindItem( pInfo->wIndex);
						if( pItem && pItem->m_nBigClass != IC_MONEY)
							KGameSys::AddInfoMessage( KMsg::Make( 364, pItem->GetItemName(), pInfo->nNum).c_str());
					}					
				}
                // 아이템 추가 메시지를 출력한다
				else 
                {
					CItemInfo* pInfo = KMainCharInfo::FindItemFromIID( nIID);
					if( pInfo) 
                    {
						KMacro::CItem* pItem = KMacro::FindItem( pInfo->wIndex);
						if( pItem && pItem->m_nBigClass != IC_MONEY)
						{
							KGameSys::AddInfoMessage( KMsg::Make( 364, pItem->GetItemName(), (pInfo->nNum - nNum)).c_str() );
						}
					}
				}
			}//end else if
            // 소포로 아이템이 왔을 때
			else if( byType == TL_MAIL_ITEMSEND)
			{
				CItemInfo* pInfo = KMainCharInfo::FindItemFromIID( nIID);
				KGameSys::SetSendMailItemName( pInfo, nNum);
			}

            // 아이템을 사용하거나 등등 아이템 상태 갱신
			if( nNum == 0) 
            {	
				CItemInfo* pInfo = KMainCharInfo::FindItemFromIID( nIID);
				if( pInfo) 
					pInfo->nNum = nNum;		// 금전이 0 인것을 업데이트 하기 위해서 sea 20051109
				KMainCharInfo::DeleteItem( p);
			}
            // 아이템이 0이아니라면 메시지를 추가하기 위한 부분
			else 
            {
				CItemInfo* pInfo = KMainCharInfo::FindItemFromIID( nIID);
				if( pInfo) {
					if( pInfo->nNum < nNum) {
						KMacro::CItem* pItem = KMacro::FindItem( pInfo->wIndex);
						if( pItem && pItem->m_nBigClass != IC_MONEY) 
                        {
							std::string s;
							if (pItem->m_nSmallClass == ISC_CHARM   && 
                                pItem->m_byCode[0] == 3             && 
                                pItem->m_byCode[1] == 5             &&
								(pInfo->wIndex !=942)               &&
								(pInfo->wIndex != 1029)             &&
								(pInfo->wIndex != 1165))
    						{				
								s = KMsg::Make( 985,
									            pItem->GetItemName(), 
									            KMsg::Get( KMsg::T_PREFIX, pItem->m_nChangeprefixName[0]),
									            KMsg::Get( KMsg::T_PREFIX, pItem->m_nChangeprefixName[1]));	
							}
							else
							{
								s = KMsg::Make((packet->nType==S2C_UPDATEITEMNUM?194:270),
									            pItem->GetItemName(), nNum - pInfo->nNum);
							}
							KGameSys::AddInfoMessage( s.c_str(), TEXTCOLOR_GREEN, MSG_ITEMGET);
						}
					}// end if( pInfo->nNum < nNum)

                    // 아이템 개수 변경
					pInfo->nNum = nNum;
				}// end if( pInfo)
			}// end else

			CItemInfo* pInfo = KMainCharInfo::FindItemFromIID( nIID);
			if( pInfo)
			{
				KMacro::CItem* pItem = KMacro::FindItem( pInfo->wIndex);
				if( pItem && pItem->m_nBigClass == IC_MONEY)				
					KMainCharInfo::OnChangeItemList( 3);
			}
			else
				KMainCharInfo::OnChangeItemList();

			KMainCharInfo::EndMoneyChange(nType);
		}
		break;
	case S2C_UPDATEITEMEND:
		{
			int nIID;
			BYTE bCurEnd;
			int nType;	// sea 20061011 내구도 감소시에 원인을 파악하기 위해서 
			ReadPacket( p, "dbd", &nIID, &bCurEnd, &nType);
			CItemInfo* pInfo = KMainCharInfo::FindItemFromIID( nIID);
			if (pInfo)
			{
				// 0 이면 파괴
				if (!bCurEnd)
				{
					KMacro::CItem* pItem = KMacro::FindItem( pInfo->wIndex);
					if (pItem)
					{
						std::string s = KMsg::Make(	290, pItem->GetItemName());
						KGameSys::AddInfoMessage( s.c_str(), TEXTCOLOR_RED);

						KMainCharInfo::m_vItemInfo.erase(remove(KMainCharInfo::m_vItemInfo.begin(),
							KMainCharInfo::m_vItemInfo.end(),nIID),KMainCharInfo::m_vItemInfo.end());
						KMainCharInfo::OnChangeItemList();

						if( nType  != E_OTUIA_USE_REPAIR_ITEM)						
						{
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13


							if( KGameSys::bItemMixing == TRUE)
							{
								g_screenOverlay.Set(ITEM_MIXING_FAILED,3.f,D3DCOLOR_RGBA(255,255,255,255));
								KGameSys::bItemMixing = FALSE;
							}
							else
								g_screenOverlay.Set(SO_ENCHANT_FAILED,3.f,D3DCOLOR_RGBA(255,255,255,255));
#else
							g_screenOverlay.Set(SO_ENCHANT_FAILED,3.f,D3DCOLOR_RGBA(255,255,255,255));
#endif
						}
					}
				}
				else
				{
					int amount = pInfo->byCurEnd - bCurEnd;
					if (amount > 0) // 내구도 감소
					{
						pInfo->byCurEnd = bCurEnd;

						KMacro::CItem* pItem = KMacro::FindItem( pInfo->wIndex);
						if (pItem)
						{

							if( nType  == E_OTUIA_USE_REPAIR_ITEM)						
							{
								std::string s = KMsg::Make(	1351, pItem->GetItemName(), amount);
								KGameSys::AddInfoMessage( s.c_str(), TEXTCOLOR_RED);
							}
							else
							{
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
								if( KGameSys::bItemMixing == TRUE)
								{
									std::string s = KMsg::Make(	1274, amount);
									KGameSys::AddInfoMessage( s.c_str(), TEXTCOLOR_RED);
									g_screenOverlay.Set(ITEM_MIXING_FAILED,3.f,D3DCOLOR_RGBA(255,255,255,255));
									KGameSys::bItemMixing = FALSE;
								}
								else
								{
									std::string s = KMsg::Make(	288, pItem->GetItemName(), amount);
									KGameSys::AddInfoMessage( s.c_str(), TEXTCOLOR_RED);
									g_screenOverlay.Set(SO_ENCHANT_FAILED,3.f,D3DCOLOR_RGBA(255,255,255,255));
								}
#else
								g_screenOverlay.Set(SO_ENCHANT_FAILED,3.f,D3DCOLOR_RGBA(255,255,255,255));
#endif 						
							}		
						}
					}
					else // 내구도 수리
					{
						pInfo->byCurEnd = bCurEnd;

						KMacro::CItem* pItem = KMacro::FindItem( pInfo->wIndex);
						if (pItem)
						{
							std::string s = KMsg::Make(	296, -amount);
							KGameSys::AddInfoMessage( s.c_str());
						}
					}
				}
			}
		}
		break;
	case S2C_ITEMINFO: //diob=로그인 아이템 정보
		{
			if (!KMainCharInfo::SetItemInfo(p, packet->nSize - PACKET_RESERVED_LENGTH))
			{
				KWindowCollector::MBox(107, MB_OK, KWindowCollector::ACTION_SELSERVER);
				return FALSE;
			}
		}
		break;
	case  S2C_CREATEITEM:
		{
			int nPID, nX, nY, nNum=0;			
			WORD wItemIndex;
			D3DXVECTOR3	vPosi;

			p = ReadPacket(p, "wdddd", &wItemIndex, &nPID, &nX, &nY, &nNum);
			vPosi.x = ToClient(nX, XSystem::m_originPatchX);
			vPosi.z = ToClient(nY, XSystem::m_originPatchY);
			vPosi.y = XEngine::GetFloor( vPosi.x, vPosi.z);
			CGame_Item::AddItem(wItemIndex, nPID, vPosi, nNum);
		}
		break;
	case S2C_TELEPORT:
		{
			ASSERT(CGame_Character::m_Master);

			if (!CGame_Character::m_Master)
				return TRUE;

			KMacro::MapInfo *mapInfo;
			BYTE byMap;
			BYTE cheat;
			int x, z, nZ;

			p = ReadPacket(p, "bdddb", &byMap, &x, &z, &nZ, &cheat);

			if(CGame_Character::m_nCannonID -1 && (CGame_Character::m_Master->m_n64MState & CMS_HIDE_CANNON))
			{
				break;
			}
			//			int nPatchX = (int)(ToClient(x) + (MAP_SIZE * CELL_SIZE * PATCH_SIZE / 2)) / (MAP_SIZE * CELL_SIZE);
			//			int nPatchZ = (int)(ToClient(z) + (MAP_SIZE * CELL_SIZE * PATCH_SIZE / 2)) / (MAP_SIZE * CELL_SIZE);

            // x, y 좌표값을 통해 패치 영역 구함
			int nPatchX = ((int)x / (MAP_SIZE * CELL_SIZE));
			int nPatchZ = ((int)z / (MAP_SIZE * CELL_SIZE));			

			if (!(mapInfo = KMacro::FindMapInfo(nPatchX, nPatchZ)))
			{          
                KSocket::WritePacketAutoCrc(C2S_TELEPORT, "bd", 0, 0);
				break;
			}

			ASSERT(mapInfo->index == (int)byMap);

			HCURSOR hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
			D3DXVECTOR3 v;

			// 맵의 초기 시작 위치를 설정(패치로 설정?)
			XSystem::m_originPatchX = mapInfo->orgPatch.x;
			XSystem::m_originPatchY = mapInfo->orgPatch.y;

			// 전체 맵내의 임의의 필드로 로드
			if (mapInfo->index == 0)
			{
                // 던전맵 제거
				if (MMap::IsLoaded())
					MMap::Unload();

				// 필드 맵 로드
				if (!Terrain::IsLoaded())
					Terrain::LoadMap("DATA\\MAPS\\n");

				ChangeEnv(ENV_RESUME);

			}
			// 전체 맵과 관계없이 새로운 패치내의 맵 로드
			else
			{
                // 필드맵 제거
                if (Terrain::IsLoaded())
				    Terrain::UnloadMap();

				// 던전 맵 로드
				MMap::Load(va("Map\\%s", mapInfo->mapname.c_str()), mapInfo->org.x, mapInfo->org.y);

				ChangeEnv(ENV_STOP);
			}	

			v.x = ToClient(x, XSystem::m_originPatchX);
			v.y = WATER_POS_Y;
			v.z = ToClient(z, XSystem::m_originPatchY);

			XSystem::SetCenter(D3DXVECTOR3(v.x, WATER_POS_Y, v.z));
			XSystem::WaitLoading();
			int nServerY = ( nZ > 0) ? nZ : ToServerY( XEngine::GetFloor( v.x, v.z));

			if ( nServerY == 0 )
			{        
                KSocket::WritePacketAutoCrc(C2S_TELEPORT, "bd", 0, 0);
				break;
			}

			CGameUser* pUser = CGame_Character::m_Master;

			CGame_Item::Destroy();
			CGame_Character::Destroy(true); 
			pUser = CGame_Character::m_Master;


			pUser->m_iDie = 0;

			//ASSERT( byMap == 0);


			pUser->m_vServerPt[ 0] = x;
			pUser->m_vServerPt[ 1] = nServerY;
			pUser->m_vServerPt[ 2] = z;
			pUser->m_vPosi = pUser->m_vAttack = ToClientV( pUser->m_vServerPt, XSystem::m_originPatchX, XSystem::m_originPatchY);

			XSystem::m_fYaw = 21 * D3DX_PI / 180.f;
			XSystem::m_fPitch = -17 * D3DX_PI / 180.f;
			XSystem::m_fZoom = 93;
			pUser->ModelChange(0);
			pUser->ModelPosition();
			XSystem::SetCenter(pUser->m_vPosi);
			XSystem::m_dwFlags |= XSystem::RESET_RENDER | XSystem::SET_TERRAIN;
			//				XSystem::WaitLoading();

			//				SetCursor(hCursor);

			// Teleport시 서버에서 휴식과 달리기를 강제로 뺀다
			// 클라이언트도 여기서 그냥 강제로 빼자.
			pUser->m_bRun = 0;
			pUser->m_bRest = 0; // DEF_THIEF_DIOB_081002 거점이동
                KSocket::WritePacketAutoCrc(C2S_TELEPORT, "bd", 1, nServerY);

			KWindowCollector::CloseReservation( "revive");
			KWindowCollector::CloseReservation( "trade");

			// 미니맵 셋팅				
			KMiniMapSystem::SetMiniMapInfo( mapInfo->mapname.c_str());

			KWorldEffectSystem::ChkStateKey( 0, 0);


		}
		break;


//------------------------------------------------------------------------------------------------
// 주의 !!!!!!!!!!!!!! ( 2008-12-30 )
//
// 제탑 올라가기 전까지만 S2C_MESSAEG 메시지를 사용한다.
// 제탑이 올라가면 S2C_MESSAEG 메시지는 사용되지 않는다.
// 그러므로 제탑이 올라가기 전에 S2C_MESSAGE 추가되는 메시지는 MSG_S2C_MESSAGE 이 클래스에 동시에 추가해 주어야 한다!!!
//------------------------------------------------------------------------------------------------

	case S2C_MESSAGE:
		{
			BYTE byIndex;
			ReadPacket( p, "b", &byIndex);
			if( KPartySystem::ProcessPartyMessage( byIndex, p)) { KPartySystem::OnChangeCount(); break; }
			/*
			08/12/05일 은진씨와 이동&소환 주문서 악용 패킷 작업을 하게 된다면

			( sys 387 "최종 전투후 10초가 지나야 접속 종료를 할 수 있습니다.")
			( sys xxxx "최종 전투후 10초가 지나야 이동 할 수 있습니다.") -> 추가

			메시지 추가 후 패킷 받아서 

			KGameSys::AddInfoMessage(KMsg::Get(1792), TEXTCOLOR_FAILED);
			*/
			switch( byIndex)
			{
			case MSG_TOOFARFROMME:
				KGameSys::AddInfoMessage( KMsg::Get( 189));
				break;

			case MSG_THEREISNOPLAYER:
				KGameSys::AddInfoMessage( KMsg::Get( 190));
				break;

			case MSG_PRIORITYOFITEM:
				KGameSys::AddInfoMessage( KMsg::Get( 183));
				break;
			case MSG_TRADEAGREED:
				KGameSys::AddInfoMessage( KMsg::Get(182));
				break;
			case MSG_NOTENOUGHPEERINVENSLOT:
				{
					// KWindowCollector::MBox( 177, MB_OK);
					KGameSys::AddInfoMessage( KMsg::Get( 177));
					char c = 0;
					KHyperView* pView = (KHyperView*) KWindowCollector::Find( "trade");
					if( pView) pView->ProcessPacket( &c);
				}
				break;
			case MSG_INVALID_ITEMLIST:
				{
					// KWindowCollector::MBox( 176, MB_OK);
					KGameSys::AddInfoMessage( KMsg::Get( 176));
					char c = 0;
					KHyperView* pView = (KHyperView*) KWindowCollector::Find( "trade");
					if( pView) pView->ProcessPacket( &c);
				}
				break;
			case MSG_SAMEPLAYERONGAME:
				KWindowCollector::MBox( 131, MB_OK);
				break;
			case MSG_BLOCKEDPLAYER:
				KWindowCollector::MBox( 132, MB_OK);
				break;
			case MSG_FAILLOADPLAYER:
				KWindowCollector::MBox( 133, MB_OK);
				break;
			case MSG_NOTEXISTPLAYER:
				KWindowCollector::MBox( 134, MB_OK);
				break;
			case MSG_ALREADYPUTON:
				KWindowCollector::MBox( 135, MB_OK);
				break;
			case MSG_CANTDELPUTONITEM:
				KWindowCollector::MBox( 136, MB_OK);
				break;
			case MSG_CLASSLIMIT:
				KWindowCollector::MBox( 137, MB_OK);
				break;
			case MSG_CANTDROPPUTONITEM:
				KWindowCollector::MBox( 138, MB_OK);
				break;
				//case MSG_DODGED:
				//	KGameSys::AddInfoMessage( KMsg::Get( 139), TEXTCOLOR_ORANGE);
				//	break;
			case MSG_DESTPLAYERONTRADE:
				KGameSys::AddInfoMessage( KMsg::Get( 168));
				break;
			case MSG_INVALID_NAME:
				KWindowCollector::MBox( 22, MB_OK);
				break;
			case MSG_SHUTDOWN_CANCEL:
				KGameSys::AddInfoMessage( KMsg::Get(115), TEXTCOLOR_SHUTDOWN );
				break;
			case MSG_SHUTDOWN_NOW:
				KGameSys::AddInfoMessage( KMsg::Get(117), TEXTCOLOR_SHUTDOWN );
				break;
			case MSG_SAVEDREVIVALPT:
				KGameSys::AddInfoMessage( KMsg::Get(282), TEXTCOLOR_BLUE );
				break;
			case MSG_FISH_PROGRESS:
				{
					// 읽어들일 값을 담을 변수
					BYTE nParam;
					nParam = 0; // 초기화

					// 스크립트 검색
					KHyperView* pView = (KHyperView*) KWindowCollector::Find( "fishbar");

					// 스크립트 로드
					if( pView == NULL) // 처음 실행시
						pView = (KHyperView*)KWindowCollector::Load( "fishbar");
					//else			   // 연속 실행시
						//pView->UpdateData();

					// 낚시터 타입 설정(기본 : 0, 고급낚시터 : 1...)
					pView->OnSetType(nParam);

				} break;
			case MSG_COOKING_PROGRESS:
				{					
					KGameSys::UpDataProductionbar();				
				} break;
			case MSG_CANTBUY_SITEM:
				KWindowCollector::MBox( 315, MB_OK);
				//				KSocket::WritePacket( C2S_GETSTALLINFO, "bd", 0, CGame_Character::m_Master->m_CharaterID);
				break;
			case MSG_CHANGEDSTALLINFO:
				KWindowCollector::MBox( 315, MB_OK);
				//				KSocket::WritePacket( C2S_GETSTALLINFO, "bd", 0, CGame_Character::m_Master->m_CharaterID);
				break;
			case MSG_ALREADYENDEDSTALL:
				{
					KGameSys::AddInfoMessage( KMsg::Get( 318));
					KHyperView* pView = (KHyperView*) KWindowCollector::Find( "bazaa");
					if( pView)
						pView->OnCancel();
				} break;

			case MSG_CANTPUTONSTALLITEM:
				KGameSys::AddInfoMessage( KMsg::Get( 361), TEXTCOLOR_RED);
				break;
			case MSG_NOTENOUGHSTORSLOT:
				KGameSys::AddInfoMessage( KMsg::Get( 366), TEXTCOLOR_RED);
				break;
			case MSG_NOTENOUGHINVENSLOT:
				KGameSys::AddInfoMessage( KMsg::Get( 367), TEXTCOLOR_RED);
				break;
			case MSG_ENCHANTFAILED:
				g_screenOverlay.Set(SO_ENCHANT_FAILED,3.f,D3DCOLOR_RGBA(255,255,255,255));
				KGameSys::AddInfoMessage( KMsg::Get( 582), TEXTCOLOR_RED);
				break;
			case MSG_ASKREVIVAL:	
				break;
			case MSG_DONEINITSTAT:
				KWindowCollector::MBox( 485, MB_OK);
				break;
			case MSG_OFFLINE_OUTOFPVPRANGE:
				KGameSys::AddInfoMessage( KMsg::Get( 553), TEXTCOLOR_BLUE);
				break;
			case MSG_NOTTRANSFORMAREA:
				KGameSys::AddInfoMessage( KMsg::Get( 683), TEXTCOLOR_FAILED);
				break;
			case MSG_INVALIDTILE:
				{
					// 특정 기술은 사용중일때 이동할 수 없다.(여기서 풀어주자)
					CGame_Character::m_bReturnSkill_DontMove = FALSE;
					KGameSys::AddInfoMessage( KMsg::Get( 705), TEXTCOLOR_FAILED);
				} break;
			case MSG_REVIVAL_FAIL:
				{
					KWindowCollector::MBox( 738, MB_OK);
					KHyperView *pView = (KHyperView*) KWindowCollector::Find( "revive");
					if( pView == NULL)
					{
						pView = (KHyperView*) KWindowCollector::Load( "revive");
						pView->OnSetType( 0);
					}
					else
						pView->OnSetType( 0);

				} break;
			case MSG_CHANT_ALREADYUSE:
				KGameSys::AddInfoMessage( KMsg::Get( 745), TEXTCOLOR_FAILED);
				break;
			case MSG_CANTSAVEREVIVALPT:
				KGameSys::AddInfoMessage( KMsg::Get( 783), TEXTCOLOR_FAILED);
				break;
			case MSG_PUTOFFAFTER10SEC:
				KGameSys::AddInfoMessage( KMsg::Get( 809), TEXTCOLOR_FAILED);
				break;
			case MSG_UPGRADELEVELSUBMONEY:
				KGameSys::AddInfoMessage( KMsg::Get( 873), TEXTCOLOR_FAILED);
				break;
			case MSG_NOTSTALLATCASTLE:
				{
					KWindowCollector::CloseReservation("bazaa");
					KWindowCollector::CloseReservation("bazaatitle");
					KWindowCollector::MBox( 909, MB_OK);
				}				
				break;
			case MSG_ITEMMONSTERUSED:
				{
					KBoxMonsterSystem::Set_UseBox( -1);
					KGameSys::AddInfoMessage( KMsg::Get( 979), TEXTCOLOR_FAILED);
				}
				break;
			case MSG_ITEMMONSTEROPENED:
				{
					KGameSys::EndProductionbar();		
					KBoxMonsterSystem::Set_UseBox( -1);
					KGameSys::AddInfoMessage( KMsg::Get( 981), TEXTCOLOR_BLUE);					
				}
				break;
			case MSG_ITEMMONSTERCANCELED:
				{
					KGameSys::EndProductionbar();
					KBoxMonsterSystem::Set_UseBox( -1);

					if( !(KMainCharInfo::m_dwGState & CGS_KO))
						KGameSys::AddInfoMessage( KMsg::Get( 982), TEXTCOLOR_BLUE);
				}
				break;
				// 2006-01-09 sea 
				// 공성병기 ( Siegegun ) Error  MSG --------------------------------------------------------------------------------
			case MSG_SIEGEGUNSETCANCEL:			//설치가 취소 되었습니다. 
				{					
					KGameSys::EndProductionbar();
					KSiegeGunSystem::Set_UseSiegeGun( -1);
					KWindowCollector::MBox( 1192, MB_OK);
					KGameSys::AddInfoMessage( KMsg::Get( 1192), TEXTCOLOR_FAILED);		
				}				
				break;
			case MSG_SIEGEGUNIMPOSSIBLE:		//지금 설치가 불가능 합니다. 
				{					
					KWindowCollector::MBox( 1193, MB_OK);
				}				
				break;
			case MSG_SIEGEGUNUSED:				//이미 다른 사람이 설치 중입니다. 
				{					
					KWindowCollector::MBox( 1194, MB_OK);
				}
				break;			
				//case MSG_SIEGEGUNSETCLASS:			//부의 1등급만 설치가 가능합니다. 
				//	{					
				//		KWindowCollector::MBox( 1195, MB_OK);
				//	}
				//	break;	
			case MSG_SIEGEGUNUNSETUSED:
				{
					KWindowCollector::MBox( 1195, MB_OK);
				}
				break;
			case MSG_SIEGEGUNCONDITION:			//재료가 부족합니다. 
				{					
					KWindowCollector::MBox( 1196, MB_OK);
				}
				break;		

			case MSG_SIEGEGUNDIFFERNT:			//다른 부의 공성 병기입니다. 
				{					
					KWindowCollector::MBox( 1197, MB_OK);
				}
				break;					
			case MSG_SIEGEGUNREMOVECLASS:		//부의 1등급 만 해체 할수 있습니다. 
				{					
					KWindowCollector::MBox( 1199, MB_OK);
				}
				break;		
			case MSG_SIEGEGUNREMOVEHANDLING:	//다른 사람이 조종 중이라서 해체 할수 없습니다.
				{					
					KWindowCollector::MBox( 1200, MB_OK);
				}
				break;	
			case MSG_SIEGEGUNREMOVECANCEL:		//해체가 취소 되었습니다. 
				{				
					KGameSys::EndProductionbar();		
					KWindowCollector::MBox( 1201, MB_OK);
					KGameSys::AddInfoMessage( KMsg::Get( 1201), TEXTCOLOR_FAILED);
				}
				break;	
			case MSG_SIEGEGUNSET:	//이미 공성 병기가 설치되어 있습니다 1219
				{	// sea 2006-01-24 공성전 2차 패치 추가 부분 					
					KWindowCollector::MBox( 1219, MB_OK);
				}
				break;	
			case MSG_SIEGEGUNNOSKILL:	//공성 병기 조종 스킬이 필요합니다.
				{	// sea 2006-01-24 공성전 2차 패치 추가 부분 				
					KWindowCollector::MBox( 1220, MB_OK);
				}
				break;				
			case MSG_SIEGEGUNUNSETIMPOSSIBLE:	//지금 해체가 불가능 합니다. 
				{	// sea 2006-01-24 공성전 2차 패치 추가 부분 				
					KWindowCollector::MBox( 1222, MB_OK);
				}
				break;	
			case MSG_SIEGEGUNNOTGUILD:	//지금 해체가 불가능 합니다. 
				{	// sea 2006-01-24 공성전 2차 패치 추가 부분 				
					KWindowCollector::MBox( 1224, MB_OK);
				}
				break;	

			case MSG_SIEGEGUNNORELATION:
				{	//공성에 참여하는 부와 그 동맹부만 설치가 가능합니다.
					KWindowCollector::MBox( 1225, MB_OK);
				}
				break;		

			case MSG_LONGRESTUSER:
				{		// sea 2006-04-03 
					POINT pos;					

					KWindowCollector::MBox( 1254, MB_OK);
					KHyperView *pView = (KHyperView*) KWindowCollector::Find( "mbok");
					if( pView != NULL)		// 창의 위치에 버튼이 생성되기 때문에 위치를 가운데 중앙 위쪽으로 배치 하기 위함 
					{						
						pos.x = (KWindowCollector::GetViewWidth() - pView->m_sizeWindow.cx) /2;
						pos.y = (KWindowCollector::GetViewHeight() - pView->m_sizeWindow.cy) /4;

						pView->OnMove(pos);
					}
				}
				break;
			case MSG_ALREADYMIRRORSET:
				KGameSys::AddInfoMessage( KMsg::Get( 1022), TEXTCOLOR_FAILED);				
				break;
			case MSG_ALREADYCHANGEDFACE:
				KWindowCollector::MBox( 1073, MB_OK);				
				break;
			case MSG_FAIL_DELETEGUILDMASTER:
				KWindowCollector::MBox( 1079, MB_OK, KWindowCollector::ACTION_DELETECHAR_FAIL);
				break;
			case MSG_INVENISFULL:
				KWindowCollector::MBox( 1080, MB_OK);
				break;
			case MSG_NOMOREPUTON:
				KWindowCollector::MBox( 1112, MB_OK);
				break;
			case MSG_TOOHONBOSSPOP:
				g_screenOverlay.Set(MONSTER_CREATE_EVENT, 3.f,D3DCOLOR_RGBA(255,255,255,255) );
				break;
			case MSG_EVENT_SNOWFALL:
				{	
					KGameSys::SetScreeninfo( 4,KMsg::Make(1374, KMainCharInfo::m_szName.c_str()).c_str());

					//	KGameSys::SetScreeninfo( 4,KMsg::Make(1374, CGame_Character::m_Master->m_pCharaterName).c_str());
				}
				break;
#ifdef _DEBUG

			case MSG_MOVEHACK:
				ASSERT( 0);
				break;
#endif			
			case MSG_ENDCAST:
				{
					KGameSys::EndProductionbar();			
					KGameSys::AddInfoMessage( KMsg::Get( 1475), TEXTCOLOR_BLUE);					
				}
				break;			
			case MSG_BATTLENOTJOIN:
				KGameSys::AddInfoMessage( KMsg::Get(1477), TEXTCOLOR_RED);
				break;
			case MSG_NOTPLAYINGLOAD:
				KGameSys::AddInfoMessage( KMsg::Get(1476), TEXTCOLOR_ORANGE);
				break;
			case MSG_NOTUSELOAD:	// 기원의 상 적용 상태 권한을 가진 플레이어가 사용 불가능할때
				KGameSys::AddInfoMessage( KMsg::Get(1479), TEXTCOLOR_ORANGE);
				break;
			case MSG_NOTUSE:			// 일반 플레이어가 사용 불가능 할때:
				KGameSys::AddInfoMessage( KMsg::Get(1478), TEXTCOLOR_ORANGE);
				break;
			case MSG_NOTBATTLESTART:			// 일반 플레이어가 사용 불가능 할때:
				KGameSys::AddInfoMessage( KMsg::Get(1480), TEXTCOLOR_ORANGE);
				break;
			case MSG_USENOTAREA:			// 일반 플레이어가 사용 불가능 할때:
				KGameSys::AddInfoMessage( KMsg::Get(1484), TEXTCOLOR_ORANGE);
				break;
			}
		}
		break;

//------------------------------------------------------------------------------------------------
// 주의 !!!!!!!!!!!!!! ( 2008-12-30 )
//
// 제탑 올라가기 전까지만 S2C_MESSAEG 메시지를 사용한다.
// 제탑이 올라가면 S2C_MESSAEG 메시지는 사용되지 않는다.
// 그러므로 제탑이 올라가기 전에 S2C_MESSAGE 추가되는 메시지는 MSG_S2C_MESSAGE 이 클래스에 동시에 추가해 주어야 한다!!!
//------------------------------------------------------------------------------------------------


//------------------------------------------------------------------------------------------------
// 주의 !!!!!!!!!!!!!! ( 2008-12-30 )
//
// 제탑 올라가기 전까지만 S2C_MESSAEGV 메시지를 사용한다.
// 제탑이 올라가면 S2C_MESSAEGV 메시지는 사용되지 않는다.
// 그러므로 제탑이 올라가기 전에 S2C_MESSAGEV 추가되는 메시지는 MSG_S2C_MESSAGEV 이 클래스에 동시에 추가해 주어야 한다!!!
//------------------------------------------------------------------------------------------------
	case S2C_MESSAGEV:
		{
			BYTE byIndex;
			p = ReadPacket( p, "b", &byIndex);

            // 파티 메시지 인지 체크하고 파티 메시지라면 처리하고 case 에서 빠진다.
			if( KPartySystem::ProcessPartyMessageV( byIndex, p))
			{
				KPartySystem::OnChangeCount();
				break;
			}

			switch( byIndex)
			{
/*
#   ifdef DEF_SOUL_WOOD_NPC_DIOB_080812
			case MSG_ITEM_RETURN_COMPLETE:
				{
					KHyperView* pView = ( KHyperView* )KWindowCollector::LoadAndFind( "load_s900671_give" );
					if( pView )
					{
						pView->OnSetType( 0 );
						pView->ProcessPacket( p );
					}
				}
				break;
			case MSG_ITEM_RETURN_INFO:
				{
					KHyperView* pView = ( KHyperView* )KWindowCollector::LoadAndFind( "load_s900671_view" );
					if( pView )
					{
						pView->OnSetType( 1 );
						pView->ProcessPacket( p );
					}
				}
				break;
#       ifdef DEF_CHANGE_ELEMENT_LETSBE_081128
			case MSG_ELEMENT_CHANGE_INFO:
				{
					KHyperView* pView = ( KHyperView* )KWindowCollector::LoadAndFind( "load_s900671_change" );
					if ( pView )
					{
						pView->OnSetType( 2 );
						pView->ProcessPacket( p );
					}
				}
				break;
			case MSG_ELEMENT_CHANGE_RESULT:
				{
					KWindowCollector::CloseReservation( "load_s900671_change" );

					int nTue;
					int nWed;
					int nThu;
					int nFri;
					int nSat;

					p = ReadPacket( p, "ddddd", &nTue, &nWed, &nThu, &nFri, &nSat );

					std::string str;

					if ( nTue != 0 )
					{
						str += "\n";
						char szBuf[ MAX_PATH ] = { 0, };
						itoa( nTue, szBuf, 10 );
						str += KMsg::Make( KMsg::Get( 2030 ), szBuf );
					}
					if ( nWed != 0 )
					{
						str += "\n";
						char szBuf[ MAX_PATH ] = { 0, };
						itoa( nWed, szBuf, 10 );
						str += KMsg::Make( KMsg::Get( 2031 ), szBuf );
					}
					if ( nThu != 0 )
					{
						str += "\n";
						char szBuf[ MAX_PATH ] = { 0, };
						itoa( nThu, szBuf, 10 );
						str += KMsg::Make( KMsg::Get( 2032 ), szBuf );
					}
					if ( nFri != 0 )
					{
						str += "\n";
						char szBuf[ MAX_PATH ] = { 0, };
						itoa( nFri, szBuf, 10 );
						str += KMsg::Make( KMsg::Get( 2033 ), szBuf );
					}
					if ( nSat != 0 )
					{
						str += "\n";
						char szBuf[ MAX_PATH ] = { 0, };
						itoa( nSat, szBuf, 10 );
						str += KMsg::Make( KMsg::Get( 2034 ), szBuf );
					}

					if ( str.empty() )
					{
						KWindowCollector::MBox( KMsg::Get( 2035 ), MB_OK );
					}
					else
					{
						KWindowCollector::MBox( KMsg::Make( KMsg::Get( 2027 ), str.c_str() ).c_str(), MB_OK );
					}
				}
				break;
#       endif // DEF_CHANGE_ELEMENT_LETSBE_081128
#   endif  */
	case MSG_NEEDPUPOINT:
		{
			BYTE byPoint;
			p = ReadPacket( p, "b", &byPoint);
			KGameSys::AddInfoMessage( KMsg::Make( 195, byPoint).c_str());
		}
		break;

	case MSG_SHUTDOWN_SEC:
		{
			BYTE bySec;
			p = ReadPacket( p, "b", &bySec);
			KGameSys::AddInfoMessage( KMsg::Make( 116, bySec).c_str(), TEXTCOLOR_SHUTDOWN );
		}
		break;

	case MSG_SHUTDOWN_MIN:
		{
			BYTE byMin;
			p = ReadPacket( p, "b", &byMin);
			KGameSys::AddInfoMessage( KMsg::Make( 114, byMin).c_str(), TEXTCOLOR_SHUTDOWN );
		}
		break;

	case MSG_USERCOUNT:
		{
			BYTE byServerIndex;
			short snUser, snMax;
			p = ReadPacket( p, "bww", &byServerIndex, &snUser, &snMax);
			std::strstream s;
			s << "#" << (int)byServerIndex << " Server Player : " << (int)snUser << "(" << (int)snMax << ")" << std::ends;
			KGameSys::AddInfoMessage( s.str(), TEXTCOLOR_INFOMSG );
		}
		break;

	case MSG_USERALLCOUNT:
		{
			short snAllUser, snMaxAllUser;
			int nAllAccount;
			p = ReadPacket( p, "wwd", &snAllUser, &snMaxAllUser, &nAllAccount);
			std::strstream s;
			s << "Total Player : " << (int)snAllUser << "(" << (int)snMaxAllUser << "/" << nAllAccount << ")" << std::ends;
			KGameSys::AddInfoMessage( s.str(), TEXTCOLOR_INFOMSG );
		}
		break;

	case MSG_CURRENCY:
		{
			int nCurrency;
			p = ReadPacket( p, "d", &nCurrency);
			std::strstream s;
			s << "Currency : " << nCurrency << std::ends;
			KGameSys::AddInfoMessage( s.str(), TEXTCOLOR_INFOMSG );
		}
		break;

	case MSG_SPECIALTYUP:
		{
           	BYTE m_nValue;
			p = ReadPacket( p, "b", &m_nValue);
			KMacro::CJobSystem* pJobSys = KMacro::CJobSystem::Find( KMainCharInfo::m_byJob);
			if( pJobSys) {
				LPCSTR pGradeName1 = pJobSys->GetGrade(KMainCharInfo::m_byGrade);
				LPCSTR pGradeName2 = pJobSys->GetGrade(m_nValue);
				if( pGradeName1 && pGradeName2 )
					KGameSys::AddInfoMessage( KMsg::Make( 266, pGradeName1, pGradeName2).c_str());
			}
			KMainCharInfo::m_byGrade = m_nValue;
			SAFE_FINDUPDATE( info);
		}
		break;
	case MSG_SAVEDREVIVALPT:
		{
			BYTE byPT;
			p = ReadPacket( p, "b", &byPT);
			KGameSys::AddInfoMessage( KMsg::Make( 283, KMsg::Get( KMsg::T_REVIVAL, byPT)).c_str(), TEXTCOLOR_INFOMSG );
		}
		break;
	case MSG_PARTYMEMGETITEM:
		{
			char* szName=NULL;
			WORD wItemIndex;
			p = ReadPacket( p, "sw", &szName, &wItemIndex);
			KMacro::CItem* pItem= KMacro::FindItem( wItemIndex);
			if( pItem)
			{
				if( pItem->m_nSmallClass == ISC_CHARM && pItem->m_byCode[0] == 3 && pItem->m_byCode[1] == 5)
				{
					KGameSys::AddInfoMessage( KMsg::Make( 986,
						szName,
						pItem->GetItemName(), 
						KMsg::Get( KMsg::T_PREFIX, pItem->m_nChangeprefixName[0]),
						KMsg::Get( KMsg::T_PREFIX, pItem->m_nChangeprefixName[1])).c_str() );
				}
				else
					KGameSys::AddInfoMessage( KMsg::Make( 301, szName, pItem->GetItemName()).c_str(), TEXTCOLOR_DARKGREEN, MSG_ITEMGET);
			}
		}
		break;
	case MSG_TAXRATE:
		{
			KWindowCollector::MBox( 730, MB_OK);

			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "store2");
			if( pView)
				p = pView->ProcessPacket( p);
		}
		break;
	case MSG_MLMLOGIN:
		{
			BYTE byIndex;
			char* szName=NULL;
			p = ReadPacket( p, "bs", &byIndex, &szName);

			int nMsg=721;
			if( byIndex == 2)		nMsg = 746;		// 스승
			else if( byIndex == 3)	nMsg = 720;		// 동문
			else if( byIndex == 4)	nMsg = 721;		// 제자

			KGameSys::AddInfoMessage( KMsg::Make( 747, KMsg::Get( nMsg), szName).c_str(), TEXTCOLOR_INFOMSG);
		}
		break;
	case MSG_INFOSYS:
		{
			DWORD dwSystem;
			DWORD dwEvent;
			BOOL bDoubleEXPOn=FALSE;
			p = ReadPacket( p, "dd", &dwSystem, &dwEvent);

			// Buff설정
			if( !( KGameSys::m_dwEvent & ( 1 << EVENT_DOUBLEEXP ) ) && ( dwEvent & ( 1 << EVENT_DOUBLEEXP ) ) )
				bDoubleEXPOn = TRUE;
			else if( ( KGameSys::m_dwEvent & ( 1 << EVENT_DOUBLEEXP ) ) && !( dwEvent & ( 1 << EVENT_DOUBLEEXP ) ) )
				bDoubleEXPOn = FALSE;
			KGameSys::m_dwSystem = dwSystem;
			KGameSys::m_dwEvent  = dwEvent;
			if( bDoubleEXPOn ) KGameSys::InsertBuff( 0, 0, 0, 0, 0, 4 );
			else               KGameSys::InsertBuff( 0, 0, 0, 0, 0, 5 );
		}
		break;
	case MSG_EVENTRESULT:
		{
			BYTE byFlag, byResult;

			p = ReadPacket( p, "bb", &byFlag, &byResult);
			switch( byFlag)
			{
			case EF_INVALIDCARDID:								
				KGameSys::AddInfoMessage( KMsg::Make( 303).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_USEDCARDID:		
				KGameSys::AddInfoMessage( KMsg::Make( 304).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_NOMORECHANCE:			
				KGameSys::AddInfoMessage( KMsg::Make( 305).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_SUCCESS_CARDEVENT:
				{
					char szTemp[8][MAX_PATH]={ {"500"},{"2,000"},{"5,000"},{"10,000"},{"30,000"},{"50,000"},{"100,000"},{"1,000,000"} };
					KGameSys::AddInfoMessage( KMsg::Make( 306, szTemp[ byResult]).c_str(), TEXTCOLOR_INFOMSG );					
				} break;
			case EF_ALREADYRECOMMAND:
				KGameSys::AddInfoMessage( KMsg::Make( 404).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_INVALIDACCOUNT:
				KGameSys::AddInfoMessage( KMsg::Make( 399).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_INVALIDPLAYER:
				KGameSys::AddInfoMessage( KMsg::Make( 405).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_NOTNEWACCOUNT:
				KGameSys::AddInfoMessage( KMsg::Make( 401).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_SAMEACCOUNT:
				KGameSys::AddInfoMessage( KMsg::Make( 400).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_SUCCESS_SPONSOREVENT:
				KGameSys::AddInfoMessage( KMsg::Make( 402).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_OVERLEVEL10:
				KGameSys::AddInfoMessage( KMsg::Make( 673, 10).c_str(), TEXTCOLOR_FAILED);
				break;
			case EF_UNDERLEVEL16:
				KGameSys::AddInfoMessage( KMsg::Get( 691), TEXTCOLOR_FAILED);
				break;
			case EF_OVERPUPIL20:
				KGameSys::AddInfoMessage( KMsg::Get( 664), TEXTCOLOR_FAILED);
				break;
			case EF_ALREADYGOTMASTER:
				KGameSys::AddInfoMessage( KMsg::Get( 661), TEXTCOLOR_FAILED);
				break;
			case EF_REJECTEDTOBEMASTER:
				KGameSys::AddInfoMessage( KMsg::Get( 690), TEXTCOLOR_FAILED);
				break;
			case EF_PLAYERALREADYGOTMASTER:
				KGameSys::AddInfoMessage( KMsg::Get( 689), TEXTCOLOR_FAILED);
				break;
			case EF_CANTBREAKRELATION:
				KGameSys::AddInfoMessage( KMsg::Get( 686), TEXTCOLOR_FAILED);
				break;
			case EF_GOTPUPIL:
				{
					char* szName=NULL;
					p = ReadPacket( p, "s", &szName);
					KGameSys::AddInfoMessage( KMsg::Make( 663, szName, byResult).c_str(), TEXTCOLOR_INFOMSG );

				} break;
			case EF_GOTMASTER:
				{
					char* szName=NULL;
					p = ReadPacket( p, "s", &szName);
					KGameSys::AddInfoMessage( KMsg::Make( 665, szName).c_str(), TEXTCOLOR_INFOMSG);
				} break;
			case EF_GOT20KMONEYFOR16:								
				{
					if( byResult == 16)
						KGameSys::AddInfoMessage( KMsg::Make( 666, byResult, 2).c_str(), TEXTCOLOR_INFOMSG);
					else if( byResult == 30)
						KGameSys::AddInfoMessage( KMsg::Make( 666, byResult, 5).c_str(), TEXTCOLOR_INFOMSG);
				} break;
			case EF_GOT20KMONEYFORPUPIL16:
				{
					char* szName=NULL;
					p = ReadPacket( p, "s", &szName);
					if( byResult == 16)
						KGameSys::AddInfoMessage( KMsg::Make( 667, szName, byResult, 2).c_str(), TEXTCOLOR_INFOMSG);
					else if( byResult == 30)
						KGameSys::AddInfoMessage( KMsg::Make( 667, szName, byResult, 5).c_str(), TEXTCOLOR_INFOMSG);
				}break;
			case EF_BROKERELATION:
				{
					char* szName=NULL;
					p = ReadPacket( p, "s", &szName);
					KMasterSystem::Delete_MasterMember( szName);
					KGameSys::AddInfoMessage( KMsg::Make( 693, szName).c_str(), TEXTCOLOR_INFOMSG);
				}break;
			case EF_INVALIDMLMMSG:
				{
					KWindowCollector::MBox( 544, MB_OK);
				} break;
			case EF_MLMMSGUPDATED:
				{
					KHyperView* pMasterNotice = (KHyperView*) KWindowCollector::Find( "masternotice");
					if( pMasterNotice)
						pMasterNotice->ProcessPacket( NULL );
				} break;
			case EF_UNDERLEVEL10:
				KGameSys::AddInfoMessage( KMsg::Get( 1059), TEXTCOLOR_FAILED);
				break;
			case EF_DEFICIENT_DICECOIN:
				KGameSys::AddInfoMessage( KMsg::Get( 1058), TEXTCOLOR_FAILED);
				break;
			case EF_SUCCESS_DICEEVENT:
				{
					p=OpenDiceEvent_ResultWindow( p, byResult);
				} break;
			case EF_UNDERLEVEL20:
				KGameSys::AddInfoMessage( KMsg::Make( 403, 20).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_UNDERLEVEL30:
				KGameSys::AddInfoMessage( KMsg::Make( 403, 30).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_UNDERLEVEL40:
				KGameSys::AddInfoMessage( KMsg::Make( 403, 40).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_NOEVENTUSER:	// 이벤트 적용 대상이 아닐때
				KGameSys::AddInfoMessage( KMsg::Make( 1177).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_ITEMRECEIVE:	// 아이템 이미 받음
				KGameSys::AddInfoMessage( KMsg::Make( 1403).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_LIMITCOUNT:		// 선착순 지남
				KGameSys::AddInfoMessage( KMsg::Make( 1404).c_str(), TEXTCOLOR_INFOMSG );
				break;
			case EF_NOTPLAY:		// 추천대상이 접속상태가 아님 
				KGameSys::AddInfoMessage( KMsg::Make( 190).c_str(), TEXTCOLOR_INFOMSG );
				break;
			}
		}

		break;
	case MSG_SOLDOUT_SITEM:
		{
			int nIID;						
			p = ReadPacket( p, "d", &nIID);
			CItemInfo* pInfo = KMainCharInfo::FindTmpItemFromIID( nIID);
			if( pInfo) {
				KMacro::CItem* pItem = KMacro::FindItem( pInfo->wIndex);
				if( pItem)
					KGameSys::AddInfoMessage( KMsg::Make( 313, pItem->GetItemName()).c_str(), TEXTCOLOR_RED);
			}
		}
		break;
	case MSG_NOTENOUGH_SITEM:
		{
			int nIID;						
			p = ReadPacket( p, "d", &nIID);
			CItemInfo* pInfo = KMainCharInfo::FindTmpItemFromIID( nIID);
			if( pInfo) {
				KMacro::CItem* pItem = KMacro::FindItem( pInfo->wIndex);
				if( pItem)
					KGameSys::AddInfoMessage( KMsg::Make( 314, pItem->GetItemName()).c_str(), TEXTCOLOR_RED);
			}		
		}
		break;
	case MSG_ONPVP:
		{
			BYTE byType;
			p=ReadPacket( p, "b", &byType);
			switch( byType)
			{
			case 0:			// 시작 시간 Count
				{
					char* szName=NULL;
					BYTE bySec;
					p=ReadPacket( p, "sb", &szName, &bySec);
					KGameSys::AddInfoMessage( KMsg::Make( 517, szName, bySec).c_str(), TEXTCOLOR_BLUE);
				} break;
			case 1:			// 시작
				{
					int nIID;									
					p=ReadPacket( p, "d", &nIID);
					CGameTarget* pTarget = CGame_Character::FindCharacter( nIID);
					if( pTarget && pTarget->m_byKind == CK_PLAYER) 
						KGameSys::AddInfoMessage( KMsg::Make( 518, pTarget->m_pCharaterName).c_str(), TEXTCOLOR_BLUE);
					if( CGame_Character::m_Master)
					{
						CGame_Character::m_Master->m_nTargetID_PvP = nIID;
						KMainCharInfo::m_bPVPSrart = TRUE;
					}
				} break;
			case 2:			// 승리
				{
					char* szName=NULL;							
					p=ReadPacket( p, "s", &szName);
					g_screenOverlay.Set( PVP_WINNER, 3.f, D3DCOLOR_RGBA(0,128,255,255), TYPE_PVP);
					KGameSys::AddInfoMessage( KMsg::Make( 519, szName).c_str(), TEXTCOLOR_BLUE);
					if( CGame_Character::m_Master)
					{
						CGame_Character::m_Master->m_nTargetID_PvP = 0;
						KMainCharInfo::m_bPVPSrart = FALSE;
					}
				} break;
			case 3:			// 패배
				{
					char* szName=NULL;							
					p=ReadPacket( p, "s", &szName);
					g_screenOverlay.Set( PVP_LOSER, 3.f, D3DCOLOR_RGBA(255,255,255,255), TYPE_PVP);
					KGameSys::AddInfoMessage( KMsg::Make( 520, szName).c_str(), TEXTCOLOR_BLUE);
					if( CGame_Character::m_Master)
					{
						CGame_Character::m_Master->m_nTargetID_PvP = 0;
                        KMainCharInfo::m_bPVPSrart = FALSE;
					}
				} break;										
			case 4:			// 무승부
				{
					char* szName=NULL;
					p=ReadPacket( p, "s", &szName);
					g_screenOverlay.Set( PVP_DRAWN, 3.f, D3DCOLOR_RGBA(255,255,255,255), TYPE_PVP);
					KGameSys::AddInfoMessage( KMsg::Make( 522, szName).c_str(), TEXTCOLOR_BLUE);
					if( CGame_Character::m_Master)
					{
						CGame_Character::m_Master->m_nTargetID_PvP = 0;
						KMainCharInfo::m_bPVPSrart = FALSE;
					}
				} break;
			case 5:			// 범위내 모두에게(승리)
				{
					char* szName_A=NULL;
					char* szName_B=NULL;
					p=ReadPacket( p, "ss", &szName_A, &szName_B);
					KGameSys::AddInfoMessage( KMsg::Make( 524, szName_A, szName_B).c_str(), TEXTCOLOR_BLUE);
				} break;
			case 6:			// 범위내 모두에게(패배)
				{
					char* szName_A=NULL;
					char* szName_B=NULL;
					p=ReadPacket( p, "ss", &szName_A, &szName_B);
					KGameSys::AddInfoMessage( KMsg::Make( 525, szName_A, szName_B, szName_B).c_str(), TEXTCOLOR_BLUE);
				} break;
			case 7:			// 범위내 모두에게(무승부)
				{
					char* szName_A=NULL;
					char* szName_B=NULL;
					p=ReadPacket( p, "ss", &szName_A, &szName_B);
					KGameSys::AddInfoMessage( KMsg::Make( 526, szName_A, szName_B).c_str(), TEXTCOLOR_BLUE);
				} break;
			}
		}
		break;
	case MSG_NOTREADYTOPVP:
		{
			BYTE byType;
			p=ReadPacket( p, "b", &byType);
			if( byType==0)	// 내가 대결을 신청할 수 없는 상태
				KGameSys::AddInfoMessage( KMsg::Get( 551), TEXTCOLOR_BLUE);
			else			// 상대방이 대결 신청을 받을 수 없는 상태
				KGameSys::AddInfoMessage( KMsg::Get( 552), TEXTCOLOR_BLUE);
		}
		break;
	case MSG_REJECTPVP:
		{
			char* szName=NULL;
			p=ReadPacket( p, "s", &szName);
			KGameSys::AddInfoMessage( KMsg::Make( 515, szName).c_str(), TEXTCOLOR_BLUE);
		}
		break;
	case MSG_ADDBSTATE: // DIOB CBS_ 버프 추가
		{
			__int64 n64BState;
			DWORD sec;
			p = ReadPacket( p, "Id", &n64BState, &sec);

            // 버프 상태 삽입
			KBStateSystem::Insert_BState( n64BState, sec);

			KMacro::CSkill* pSkill = NULL;

            // 몇몇 상태는 상태에 맞게 이펙트를 붙여준다!!!!
			switch( n64BState)
			{
			case CBS_DROPUPCHARMARMOR:
			case CBS_DROPUPCHARMORNAMENT:
			case CBS_DROPUPCHARMWEAPON:
                // 눈 이벤트 중일때 그에 맞는 이펙트를 실행한다.
				if( KGameSys::m_dwEvent & ( 1 << EVENT_SNOW)) {
					switch( n64BState) {
					case CBS_DROPUPCHARMARMOR:
						ChangeEnv( ENV_SNOW);
						break;
					case CBS_DROPUPCHARMORNAMENT:
						ChangeEnv( ENV_SNOW_FLAKES);
						break;
					case CBS_DROPUPCHARMWEAPON:
						ChangeEnv( ENV_SNOW_STORM);
						break;
					}
				} break;
			case CBS_CUTEXPHALF:
			case CBS_KILLEDNOCOUNT:
			case CBS_PAY_UPATTACK:
			case CBS_PAY_CUTDAMAGE:
			case CBS_PAY_UPXBLOW3:
			case CBS_PAY_UPXBLOW5:
			case CBS_PAY_AUTOREFRESH:
			case CBS_PAY_UPHIT:
			case CBS_PAY_UPDODGE:
			case CBS_PAY_PERFECTDEF:
			case CBS_PAY_DRAINHP:
			case CBS_BLOW_UP:
				break;
			case CBS_PAY_UPSTR:
			case CBS_PAY_UPHTH:
			case CBS_PAY_UPINT:
			case CBS_PAY_UPWIS:
			case CBS_PAY_UPDEX:
				break;
			case CBS_GUNNERY:
				break;
			case CBS_EXPADD110_1: //- sea 2006-04-03 꽃내리는 이벤트
			case CBS_EXPADD110_2:
			case CBS_EXPADD110_3: {
                    // 눈꽃 이벤트 중일 때 눈 꽃 이펙트를 보여준다.
					if( KGameSys::m_dwEvent & ( 1 << EVENT_SNOW)) {
						switch( n64BState) {
						case CBS_EXPADD110_1:
							ChangeEnv( ENV_SNOW);
							break;
						case CBS_EXPADD110_2:
							ChangeEnv( ENV_SNOW_FLAKES);
							break;
						case CBS_EXPADD110_3:
							ChangeEnv( ENV_SNOW_STORM);
							break;
						}
					}
				} break;

/*kj*/
/*kj*/
			}
		} break;
    case MSG_SUBBSTATE:
		{
			__int64 n64BState;
			p = ReadPacket( p, "I", &n64BState);

			KBStateSystem::Delete_BState( n64BState);

			switch( n64BState)
			{
			case CBS_DROPUPCHARMARMOR:
			case CBS_DROPUPCHARMORNAMENT:
			case CBS_DROPUPCHARMWEAPON:
				ChangeEnv(ENV_CLEAR);
				break;

			case CBS_EXPADD110_1:
			case CBS_EXPADD110_2:
			case CBS_EXPADD110_3:
				ChangeEnv(ENV_CLEAR);
				break;

/*kj*/
/*kj*/
			}
		} 
		break;				
	case MSG_MYTELEPORTERROR:
		{
			BYTE byErrType;
			p=ReadPacket(p, "b", &byErrType);
			switch( byErrType)
			{
			case 0:
				KWindowCollector::MBox( 845, MB_OK);	// 글자 입력 오류
				break;
			case 1:
				KWindowCollector::MBox( 848, MB_OK);	// 저장할 수 없는 지역
				break;
			case 2:
				KWindowCollector::MBox( 833, MB_OK);	// 글자 입력 오류(같은 이름)
				break;
			case 3:
				KWindowCollector::MBox( 849, MB_OK);	// 기타 오류
				break;
			}
		}
		break;
	case MSG_UPGRADELEVELDESTORY:
		{
			int nIID;
			p=ReadPacket( p, "d", &nIID);
			CItemInfo* pInfo = KMainCharInfo::FindItemFromIID( nIID);
			if (pInfo)
			{
				KMacro::CItem* pItem = KMacro::FindItem( pInfo->wIndex);
				if (pItem)
				{						
					KMainCharInfo::m_vItemInfo.erase(remove(KMainCharInfo::m_vItemInfo.begin(),
						KMainCharInfo::m_vItemInfo.end(),nIID),KMainCharInfo::m_vItemInfo.end());
					KMainCharInfo::OnChangeItemList();							
				}
			}
			KGameSys::AddInfoMessage( KMsg::Get( 872), TEXTCOLOR_FAILED);
		} 
		break;
	case MSG_FRD:
		{
			BYTE byType;
			p=ReadPacket( p, "b", &byType);
			switch( byType)
			{
			case FRD_MSG_LIMITMAX:
				{
					char* szName=NULL;
					p=ReadPacket( p, "s", &szName);
					KGameSys::AddInfoMessage( KMsg::Make( 892, szName).c_str(), TEXTCOLOR_FAILED);
				}
				break;
			case FRD_MSG_ALREADYINSERT:
				{
					char* szName=NULL;
					p=ReadPacket( p, "s", &szName);
					KGameSys::AddInfoMessage( KMsg::Make( 891, szName).c_str(), TEXTCOLOR_FAILED);
				}
				break;
			case FRD_MSG_NOTEXISTPLAYER:
				{
					char* szName=NULL;
					p=ReadPacket( p, "s", &szName);
					KGameSys::AddInfoMessage( KMsg::Make( 893, szName).c_str(), TEXTCOLOR_FAILED);
				}
				break;
			}
		}
		break;
	case MSG_MAIL:
		{
			if (packet->nSize - PACKET_RESERVED_LENGTH < 2)
				break;
			BYTE byType;
			int  nIndex;
			p=ReadPacket( p, "b", &byType);
			switch( byType)
			{
			case MAIL_MSG_NEWMAIL:
				if (KGameSys::InGamePlay())
					KMailSystem::RequestMailList();
				break;
			case MAIL_MSG_RETURN:
				{
					p = KMailSystem::Del_Mail( p);
					KGameSys::AddInfoMessage( KMsg::Get( 966), TEXTCOLOR_BLUE);
				} break;
			case MAIL_MSG_DELETE:
				{
					p = KMailSystem::Del_Mail( p);
					KGameSys::AddInfoMessage( KMsg::Get( 967), TEXTCOLOR_BLUE);
				} break;
			case MAIL_MSG_SENDPROC:
				{
					p=ReadPacket( p, "d", &nIndex);
					KGameSys::AddInfoMessage( KMsg::Get( 968), TEXTCOLOR_FAILED);
				} break;
			case MAIL_MSG_ITEMRECVPROC:
				{
					p=ReadPacket( p, "d", &nIndex);
					KGameSys::AddInfoMessage( KMsg::Get( 969), TEXTCOLOR_FAILED);
				} break;
			case MAIL_MSG_ALREADYRETURN:
				{
					p = KMailSystem::Del_Mail( p);
					KGameSys::AddInfoMessage( KMsg::Get( 970), TEXTCOLOR_FAILED);
				} break;
			case MAIL_MSG_NOTENOUGHMONEY:
				{
					p=ReadPacket( p, "d", &nIndex);
					KGameSys::AddInfoMessage( KMsg::Get( 157), TEXTCOLOR_FAILED);
				} break;					
			case MAIL_MSG_ITEMRECVNOSLOT:
				{
					p=ReadPacket( p, "d", &nIndex);
					KGameSys::AddInfoMessage( KMsg::Get( 971), TEXTCOLOR_FAILED);
				} break;
			case MAIL_MSG_ITEMATSTALL:
				{
					p=ReadPacket( p, "d", &nIndex);
					KWindowCollector::MBox( 1032, MB_OK);
				} break;
			}
		}
		break;
	case MSG_LUCKYBLOW:
		{
			BYTE byType;
			p=ReadPacket( p, "b", &byType);

			// 행운의 일격 발동 메세지
			switch( byType)
			{
			case 1:
				g_screenOverlay.Set(LUCKY_A, 3.f, D3DCOLOR_RGBA(255,255,255,255), TYPE_NONE);
				break;
			case 2:
				g_screenOverlay.Set(LUCKY_B, 3.f, D3DCOLOR_RGBA(255,255,255,255), TYPE_NONE);
				break;
			case 3:
				g_screenOverlay.Set(LUCKY_C, 3.f, D3DCOLOR_RGBA(255,255,255,255), TYPE_NONE);
				break;
			case 4:
				g_screenOverlay.Set(LUCKY_D, 3.f, D3DCOLOR_RGBA(255,255,255,255), TYPE_NONE);
				break;
			}
		}
		break;
	case MSG_NOMIRROR:
		{
			WORD wIndex;
			p=ReadPacket( p, "w", &wIndex);
			KMacro::CItem* pItem = KMacro::FindItem( wIndex);
			if( pItem)
				KGameSys::AddInfoMessage( KMsg::Make( 1023, KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName)).c_str(), TEXTCOLOR_FAILED);
		} break;
	case MSG_MIRRORSET:
		{
			WORD wIndex;
			p=ReadPacket( p, "w", &wIndex);
			KMacro::CItem* pItem = KMacro::FindItem( wIndex);
			if( pItem)
				KGameSys::SetScreeninfo( 0, KMsg::Make( 1024, KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName)).c_str());
		} break;
	case MSG_MIRRORBROKEN:
		{
			WORD wIndex;
			p=ReadPacket( p, "w", &wIndex);
			KMacro::CItem* pItem = KMacro::FindItem( wIndex);
			if( pItem)
				KGameSys::SetScreeninfo( 0, KMsg::Make( 1025, KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName)).c_str());
		} break;
	case MSG_CHANGENAME:
		{
			BYTE byType;
			p=ReadPacket( p, "b", &byType);
			switch( byType)
			{
			case 0:
				{
					KGameSys::SetChangeName_MsgBox( KMsg::Get( 1043), FALSE);
				} break;
			case 1:
				{
					char* szName=NULL;
					p=ReadPacket( p, "s", &szName);
					KGameSys::SetChangeName_MsgBox( KMsg::Make( 1044, szName).c_str(), FALSE);
				} break;
			case 2:
				{
					char* szName=NULL;
					p=ReadPacket( p, "s", &szName);
					KGameSys::SetChangeName_MsgBox( KMsg::Make( 1045, szName).c_str(), FALSE);
				} break;
			case 3:
				{
					char* szName=NULL;
					p=ReadPacket( p, "s", &szName);
					KGameSys::SetChangeName_MsgBox( KMsg::Make( 1041, szName).c_str(), TRUE);
				} break;
			case 4:
				{
					KGameSys::SetChangeName_MsgBox( KMsg::Get( 1046), FALSE);
				} break;
			case 5:
				{
					char* szName=NULL;
					p=ReadPacket( p, "s", &szName);
					KGameSys::SetChangeName_MsgBox( KMsg::Make( 1047, szName).c_str(), FALSE);
				} break;
			case 6:
				{
					char* szName=NULL;
					p=ReadPacket( p, "s", &szName);
					KGameSys::SetChangeName_MsgBox( KMsg::Make( 1048, szName).c_str(), FALSE);
				} break;
			case 7:
				{
					char* szName=NULL;
					p=ReadPacket( p, "s", &szName);
					KGameSys::SetChangeName_MsgBox( KMsg::Make( 1042, szName).c_str(), TRUE);
				} break;
			case 8:
				{
					p = KGuildSystem::ChangeGuildName( p);
				} break;
			case 9:
				{
					KGameSys::SetChangeName_MsgBox( KMsg::Get( 1050), FALSE);
				} break;
			}
		} break;

	case MSG_ITEMMONSTEROPEN:
		{
			BYTE byTime;
			p=ReadPacket( p, "b", &byTime);
			KGameSys::BeginProductionbar(KGameSys::ITEMBOX, byTime);
            KGameSys::AddInfoMessage(KMsg::Get( 980), TEXTCOLOR_BLUE);
		} break;
	case MSG_SKILLBUFFALREADYUSE:
		{
			BYTE bySkill;
			p=ReadPacket( p, "b", &bySkill);
			KMacro::CSkill* pSkill = KMacro::FindSkill( bySkill);
			if( pSkill)
			{
				KGameSys::AddInfoMessage( KMsg::Make( 1057, pSkill->GetName()).c_str(), TEXTCOLOR_FAILED);
				CGame_Character::Reset_ComboSkill( 0);
			}
		} break;
	case MSG_INIT_2ND_JOB:		// sea 050923
		{// 전직의 돌, "b" 0 : 완료,  1 : 실패

			/*						BYTE bySuccess;
			p=ReadPacket( p, "b", &bySuccess);	

			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "skill");				

			if( !bySuccess)
			{						
			KWindowCollector::MBox(KMsg::Make( 1110).c_str(), MB_OK);
			if( pView )
			pView->UpdateData();
			}					
			*/					}break;
	case MSG_UPPER_CHANCE_STONE:
		{	//상급 기회의 돌 051013	sea add 
			BYTE bySuccess;
			p=ReadPacket( p, "b", &bySuccess);	

			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "skill");				

			if( !bySuccess)
			{						
				KWindowCollector::MBox(KMsg::Make( 1115).c_str(), MB_OK);
				if( pView )
					pView->UpdateData();
			}	
		}
		break;
	case MSG_EX_GEUMJUN_JAMOJUN:
		{	//자모전 051013	sea add 
			BYTE bySuccess;
			p=ReadPacket( p, "b", &bySuccess);	

			if( bySuccess == 3)
			{						
				KWindowCollector::MBox(KMsg::Make( 1165).c_str(), MB_OK);
				SAFE_FINDUPDATE(inventory);
			}	
			else
			{
				KWindowCollector::MBox(KMsg::Make( 1179).c_str(), MB_OK);
			}
		}
		break;
	case MSG_COOKING_SCARCE_MATERIALS:
		{	// 수정 sea 2006-03-31 추가 비약일때의 메세지가 나오지 않아서 수정  
			BYTE byCookType;
			p=ReadPacket( p, "b", &byCookType);	
			KGameSys::EndProductionbar();
			if( byCookType == KGameSys::COOKING)
				KGameSys::AddInfoMessage( KMsg::Get( 319), TEXTCOLOR_RED);
			else if( byCookType == KGameSys::POTIONS)
				KGameSys::AddInfoMessage( KMsg::Get( 708), TEXTCOLOR_RED);

		} break;
	case MSG_INSUFFICIENTITEM:
		{
			WORD wIndex;
			DWORD dNum;
			p=ReadPacket( p, "wd", &wIndex, &dNum);

			KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, wIndex);
			if( pItemDB)
				KWindowCollector::MBox( KMsg::Make( 1081, pItemDB->GetItemName(), dNum).c_str(), MB_OK);
		} break;
	case MSG_REMAINTIME:
		{
			WORD wSec;
			p=ReadPacket( p, "w", &wSec);
			KWindowCollector::MBox( KMsg::Make( 751, wSec).c_str(), MB_OK);
		} break;
	case MSG_BILLINGEXTENDED:
		{
			DWORD dwSec;
			p=ReadPacket( p, "d", &dwSec);

			int nHour=(dwSec/60)/60;
			int nMin=(dwSec/60)%60;
			int nDay=0;

			if( nHour >= 24)
			{
				nDay = nHour/24;
				nHour = nHour%24;
			}

			if( nDay >= 1)
				KWindowCollector::MBox( KMsg::Make( 1104, nDay, nHour, nMin).c_str(), MB_OK);
			if( nDay <= 0 && nHour >= 1)
				KWindowCollector::MBox( KMsg::Make( 1105, nHour, nMin).c_str(), MB_OK);
			else
				KWindowCollector::MBox( KMsg::Make( 1106, nMin).c_str(), MB_OK);
		} break;
	case MSG_BILLINGTYPECHANGED:
		{
			BYTE byType;
			DWORD nRemain;
			p=ReadPacket( p, "bd", &byType, &nRemain);

			KMyBillingInfo::m_nMin = KMyBillingInfo::m_nHour = KMyBillingInfo::m_nDay = 0;
			KMyBillingInfo::m_byType = byType;
			switch( byType)
			{
			case LT_FLATRATE:
				{
					// 현제 시간
					time_t Now;
					time( &Now);
					struct tm *NTime = localtime( &Now);
					int nDay = NTime->tm_yday;
					int nHour = NTime->tm_hour;
					int nMin = NTime->tm_min;

					// 만료 시간
					time_t t = nRemain;
					struct tm *ETime = localtime( &t);

					nDay = ETime->tm_yday - nDay;
					nHour = ETime->tm_hour - nHour;
					nMin = ETime->tm_min - nMin;

					if( nDay >= 1 && nHour < 0)
					{
						nDay -= 1;
						nHour += 24;
					}
					if( nHour >= 1)
					{
						nHour -= 1;
						nMin += 60;
					}

					KMyBillingInfo::m_nMin = nMin;
					KMyBillingInfo::m_nHour = nHour;
					KMyBillingInfo::m_nDay = nDay;

					KWindowCollector::MBox( KMsg::Make( 612, KMsg::Get( 1107), nDay, nHour, nMin).c_str(), MB_OK);
				} break;
			case LT_PRORATE:
				{
					// 남은 시간									
					KMyBillingInfo::m_nMin = (nRemain/60)%60;
					KMyBillingInfo::m_nHour = (nRemain/60)/60;

					if( KMyBillingInfo::m_nHour >= 24)
					{
						KMyBillingInfo::m_nDay = KMyBillingInfo::m_nHour/24;
						KMyBillingInfo::m_nHour = KMyBillingInfo::m_nHour%24;
					}

					KWindowCollector::MBox( KMsg::Make( 612,
						KMsg::Get( 1108),
						KMyBillingInfo::m_nDay,
						KMyBillingInfo::m_nHour,
						KMyBillingInfo::m_nMin).c_str(),
						MB_OK);
				} break;
			}
		} break;
	case MSG_EVENT_LIMIT:
		{
			KGameSys::AddInfoMessage( KMsg::Get(1177), TEXTCOLOR_INFOMSG);
		} 
        break;

    //! 몬스터가 아이템을 드롭 할 때 메시지가 전송된다.
    //! 굳이 드롭 메시지를 전송 해 주는 이유는 아이템 드랍 메시지를 출력 해 주기 위해서이다.
	case MSG_ITEMDROP:
		{
			WORD wItemIndex = 0;
            char *szDropper = NULL;
            const char *szItemName;

            // 아이템을 드롭한 몬스터명과 아이템 인덱스를 알려준다.
            p = ReadPacket(p, "sw", &szDropper, &wItemIndex);

            // 아이템 이름을 출력한다.
            KMacro::CItem *pItem = KMacro::FindItem(wItemIndex);
            szItemName = pItem->GetItemName();

            // 떨군 타켓 명과 아이템 이름을 출력한다.
            KGameSys::AddInfoMessage(KMsg::Make(1178, szDropper, szItemName).c_str(), TEXTCOLOR_INFOMSG);

		} 
        break;
	case MSG_EXISTPARTYONPK:
		{// 파티원중에서 자객이 있으면 이동주문서를 쓸수 없다. 
			KGameSys::AddInfoMessage( KMsg::Make(1185).c_str(), TEXTCOLOR_RED);
		}
		break;
	case MSG_NODOORKEY:
		{
			WORD wItemIndex;
			p = ReadPacket(p, "w", &wItemIndex);
			KGameSys::AddInfoMessage( KMsg::Make(1190).c_str(), TEXTCOLOR_RED);
		}
		break;
	case MGS_DOOROPEN:
		{
			WORD wNPC;
			p = ReadPacket(p, "w", &wNPC);
			CGameTarget *pNPC = CGame_Character::FindCharacter(wNPC);
			if (pNPC)
				KGameSys::AddInfoMessage( KMsg::Make(1188, pNPC->m_pCharaterName).c_str(), TEXTCOLOR_RED);
		}
		break;
	case MGS_DOORCLOSE:
		{
			WORD wNPC;
			p = ReadPacket(p, "w", &wNPC);
			CGameTarget *pNPC = CGame_Character::FindCharacter(wNPC);
			if (pNPC)
				KGameSys::AddInfoMessage( KMsg::Make(1189, pNPC->m_pCharaterName).c_str(), TEXTCOLOR_RED);
		}
		break;


	case MSG_SIEGEGUNGUILD:	//다른 곳에 이미 "%s"부의 공성 병기가 존재합니다.   "s", szGuildName
		{	// sea 2006-01-24 공성전 2차 패치 추가 부분 

			char *szGuildName = NULL;
			p = ReadPacket(p, "s", &szGuildName);

			KWindowCollector::MBox( KMsg::Make( 1221, szGuildName ).c_str(), MB_OK);
		}
		break;	
	case MSG_SIEGEGUNHANDLING:			//이미 다른 사람이 조종 중입니다. 
		{			
			char *szName = NULL;
			p = ReadPacket(p, "s", &szName);
			KWindowCollector::MBox( KMsg::Make( 1198, szName ).c_str(), MB_OK);
		}				
		break;	
	case MSG_CANTSIEGEITEMUSE:
		{	// "%s"아이템은 점령전이 시작되어야 사용이 가능합니다.

			WORD wIndex;
			p=ReadPacket( p, "w", &wIndex);

			KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, wIndex);
			if( pItemDB)
				KWindowCollector::MBox( KMsg::Make( 1241, pItemDB->GetItemName()).c_str(), MB_OK);
		}
		break;
	case MSG_MIXING: //sea 2006-04-15  아이템 조합 에러 메세지
		{
			BYTE byErrorType = 0;
			p = ReadPacket( p, "b", &byErrorType);

			if( byErrorType) // 조합 실패 
			{
				//KWindowCollector::MBox( KMsg::Make( 1179 ).c_str(), MB_OK);	//-> 이건 나중에 수정 // ( sys 1179 "환전이 실패하였습니다 다시 시도해주세요.")
				//g_screenOverlay.Set( ITEM_MIXING_FAILED,3.f,D3DCOLOR_RGBA( 255, 255, 255, 255));
				//KGameSys::bItemMixing = FALSE;
			}
			else // 아이템 부족
			{
				KWindowCollector::MBox( KMsg::Make( 1275).c_str(), MB_OK); // ( sys 1275 "아이템이 부족합니다")
			}
		}
		break;
	case MSG_FIREBALL:
		{
			BYTE byResult = 0;
			p = ReadPacket(p, "b", &byResult);
			switch(byResult) {
	case 0:		// 장착성공
		KWindowCollector::MBox( 1329, MB_OK);
		break;
	case 1:		// 장착 실패
		KWindowCollector::MBox( 1330, MB_OK);
		break;
	case 2:		// 장착 대상아님 
		KWindowCollector::MBox( 1326, MB_OK);
		break;
			}

		}
		break;

	case MSG_PLAYTIMEWARNING: //diob= 한시간 경과 메시지 출력
		{
			if (!MMap::IsLoaded() && !KCommand::m_bHideTerrain)
			{
				BYTE byPoint;
				p = ReadPacket( p, "b", &byPoint);

				if( byPoint <= 3 )
					KGameSys::AddInfoMessage( KMsg::Make( 1332, byPoint).c_str(), TEXTCOLOR_RED);
				else
					KGameSys::AddInfoMessage( KMsg::Make( 1333, byPoint).c_str(), TEXTCOLOR_RED);
			}
		} break;
			case MSG_ADDBSTATEX:
				{
					__int64 n64BState;
					DWORD sec;
					BYTE nCount;
					p = ReadPacket( p, "Idb", &n64BState, &sec, & nCount);

					KBStateSystem::Set_MsgChangeMode( n64BState, sec, nCount);
					KBStateSystem::Insert_BState( n64BState, sec);
				} break;
			case MSG_BEFOREWARREMAINSEC:
				{
					BYTE _Battle_Index;
					int _RemainSec;

					p = ReadPacket(p, "bd", &_Battle_Index, &_RemainSec );
					KGameSys::AddInfoMessage( KMsg::Make( 1422, _RemainSec).c_str(), TEXTCOLOR_RED);

					if(_RemainSec == 0)
					{
						KGameSys::AddInfoMessage(KMsg::Make(1430).c_str(), TEXTCOLOR_INFOMSG);								
					}

				} break;
			case MSG_NOITEM: // 발렌타인 데이 ( "" 아이템이 없습니다. )
				{
					WORD wIndex;
					p = ReadPacket( p, "w", &wIndex);
					KMacro::CItem* pItem = KMacro::FindItem( wIndex);
					if( pItem)
						KGameSys::AddInfoMessage( KMsg::Make( 129, KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName)).c_str(), TEXTCOLOR_FAILED);

				} break;
			case MSG_STARTCAST:
				{
					BYTE byTime;
					p = ReadPacket( p, "b", &byTime);

					KGameSys::BeginProductionbar( KGameSys::TOPRAYER, byTime);
					KGameSys::AddInfoMessage( KMsg::Get( 1474), TEXTCOLOR_BLUE);
				} break;
			}
		} break;
//------------------------------------------------------------------------------------------------
// 주의 !!!!!!!!!!!!!! ( 2008-12-30 )
//
// 제탑 올라가기 전까지만 S2C_MESSAEGV 메시지를 사용한다.
// 제탑이 올라가면 S2C_MESSAEGV 메시지는 사용되지 않는다.
// 그러므로 제탑이 올라가기 전에 S2C_MESSAGEV 추가되는 메시지는 MSG_S2C_MESSAGEV 이 클래스에 동시에 추가해 주어야 한다!!!
//------------------------------------------------------------------------------------------------



	case S2C_MORA:
		{
			BYTE byType;		
			ReadPacket( p, "b", &byType);
			if( byType == MORA_TIME)
			{				
				KHyperView* pView = (KHyperView*) KWindowCollector::Find( "kawibawibo_event");
				if( !pView ) {
					pView = (KHyperView*) KWindowCollector::Load( "kawibawibo_event");
					pView->ProcessPacket(p);
				}
			}
			else if( byType == MORA_NO_TIME || byType == MORA_LEVEL_LIMIT)
			{
				KHyperView* pView = (KHyperView*) KWindowCollector::Find( "kawibawiboend_event");
				if( !pView ) {
					pView = (KHyperView*) KWindowCollector::Load( "kawibawiboend_event");
					pView->ProcessPacket( p);
				}
			}	
			else if( byType == MORA_SHOW)
			{				
				KHyperView* pView = (KHyperView*) KWindowCollector::Find( "kawibawiboresult_event");
				if( !pView ) {
					pView = (KHyperView*) KWindowCollector::Load( "kawibawiboresult_event");
					pView->ProcessPacket( p);
				}
			}
		}
		break;

	case S2C_TOOJUN:
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "GC_system");

			if( pView ) 
			{				
				pView->ProcessPacket( p);
			}
		}
		break;
	case S2C_KAL21:
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "BJ21_system");

			if( pView ) 
			{				
				pView->ProcessPacket( p);
			}
		}
		break;

	case S2C_UPDATEPROPERTY:
		{
			KGameSys::UpdateProperty( p);
		}
		break;

	case S2C_PROPERTY:
		{
			KGameSys::SetProperty( p);
		}
		break;
	case S2C_PLAYER_ANIMATION:
		{
			int nID;
			BYTE byAction;			
			p = ReadPacket( p, "db", &nID, &byAction);
			CGameTarget* pTarget = CGame_Character::FindCharacter(nID);
			if(pTarget)
			{				
				pTarget->CharacterAnimation(GO_ANIMATION, byAction+1);
			}
		}
		break;
	case S2C_ACTION:
		{
			int nID;
			BYTE byAction;
			//WORD wDir;
			//p = ReadPacket( p, "db", &nID, &byAction, &wDir);
			p = ReadPacket( p, "db", &nID, &byAction);
			CGameTarget* pTarget = NULL;
			pTarget = CGame_Character::FindCharacter(nID);

			if ( pTarget )
			{
				if ( byAction == AT_REST ) //휴식
				{
					BYTE byRest=0;
					p = ReadPacket( p, "b", &byRest);

					if ( CGame_Character::m_Master == pTarget )
					{
						// 휴식을 할려고 할때 좌판창이 열려 있으면 닫는다.
						if ( byRest && !(CGame_Character::m_Master->m_dwGState & CGS_ONSTALL))
						{
							KHyperView* pView = (KHyperView*) KWindowCollector::Find( "bazaa");
							if( pView)
								pView->OnCancel();
						}

						KMsg::BitChangeInfo( pTarget->m_bRest, byRest, 1, KMacro::SystemName( 6), KGameSys::TEXTCOLOR_BLUE);
					}
#ifdef _DEBUG
					if ( CGame_Character::m_Master == pTarget )
					{
						TRACE( "KSocket S2C_ACTION AT_REST[%d], time(%8.3f)\n", byRest, g_fCurrentTime );
					}
#endif
					if ( byRest )
					{
						pTarget->m_AttackID = 0;
						if ( CGame_Character::m_Master == pTarget )
							CGame_Character::m_bAttackAuto = false;

						// 앉아서 음식을 먹는 것도 휴식으로 온다. 상태를 봐서 모션을 바꾸자
						if( ( pTarget->m_n64MState & CMS_HP) || ( pTarget->m_n64MState & CMS_MP))
							;
						else
							pTarget->ModelChange( 5, 1);

						pTarget->m_bRest = 1; // DEF_THIEF_DIOB_081002 휴식
					}
					else
					{
						pTarget->m_bRest = 0; // DEF_THIEF_DIOB_081002 휴식
						if ( pTarget->m_ActionNo == 5 )
							pTarget->ModelChange( 5, 2);
					}
				}
				else if ( byAction == AT_SKILL ) //스킬
				{
                    BYTE bySkill=0;
					int  tID;
					p = ReadPacket( p, "bd", &bySkill, &tID);
					pTarget->ModelSkill(bySkill, tID, 0, 0, 0, 0);

					if( pTarget->Chk_DashSkill( bySkill))
						pTarget->Start_DashSkill( tID);	
				}
				else if ( byAction == AT_STALL ) //좌판
				{		
					if( !(pTarget->m_dwGState & CGS_ONSTALL))
					{
						BYTE byFlag;
						char* szTemp=NULL;
						char szTitle[MAX_PATH]={0,};
						p = ReadPacket( p, "b", &byFlag);
						if( byFlag)
						{
							p = ReadPacket( p, "s", &szTemp);

							std::string strTemp = szTemp;
							if( KSetting::op.m_nFilterOnOff == 0)
								g_cFilter.FilterTest( strTemp);

							sprintf( szTitle, "[ %s ] %s", pTarget->m_pCharaterName, strTemp.c_str());
							pTarget->SetTipEX( szTitle, RGB(255,255,0));							
						}

						pTarget->m_AttackID = 0;
						if ( CGame_Character::m_Master == pTarget )
							CGame_Character::m_bAttackAuto = false;
						pTarget->ModelChange( 5, 1);
						pTarget->m_bRest = 1;
						pTarget->m_dwGState |= CGS_ONSTALL;
						if( CGame_Character::m_Master == pTarget)
							KMainCharInfo::m_dwGState |= CGS_ONSTALL;
					}
					else
					{
						pTarget->m_bRest = 0;
						if ( pTarget->m_ActionNo == 5 )
							pTarget->ModelChange( 5, 2);						
						pTarget->DeleteSetTipEX();		// 머리위의 상점명 제거

						pTarget->m_dwGState -= CGS_ONSTALL;
						if( CGame_Character::m_Master == pTarget)
							KMainCharInfo::m_dwGState -= CGS_ONSTALL;

						// 좌판이 열려있으면 좌판을 닫고 없으면 그냥 움직일 수 있게 한다.
						if( CGame_Character::m_Master == pTarget)
						{
							KHyperView* pView = (KHyperView*) KWindowCollector::Find( "bazaa");
							if( pView)
								pView->OnCancel();
							else if( !pView && !IsMovable())					
								KGameSys::ReleaseMoveLock();						
						}
					}
				} // end if (byAction == AT_REST)
				else if ( byAction == AT_TRANSFORM) //변신
				{
					BYTE flag;
					int type, level;

					p = ReadPacket( p, "b", &flag);

					type = (flag & 0xf0) >> 4;
					level = flag & 0x0f;

					if( level < 1 || level > 3)
					{
						break;
						// 신수 레벨 수정 래밸 수정 레밸 수정 ( 20060810 ) 
						// 해커가 이 데이타를 0으로 만들어서 보냈던 문제가 있으므로 나중에 서버로 해커의 아이디를 보낼것!
					}
					else
					{
						if( type != 0 && type != 4 && type != 6
							)
						{
							break;
						}
					}

					((CGameUser *)pTarget)->Metamorphose(type,level);

					pTarget->m_dwGState |= CGS_ONTRANSFORM;

					if ( CGame_Character::m_Master == pTarget)
					{
						KMainCharInfo::m_dwGState |= CGS_ONTRANSFORM;
						KHyperView* pView = (KHyperView*) KWindowCollector::Find( "transform");
						if( pView)
							pView->UpdateData();
					}
				} // end if (byAction == AT_TRANSFORM)
				else if( byAction == AT_PRETRANSFORM) //이전변신
				{
					BYTE flag;				

					p = ReadPacket( p, "b", &flag);

					BYTE bySkill = KGameSys::GetTransformSkillNumber( flag);
					if( bySkill != 0)
						pTarget->ModelSkill(bySkill, nID, 1, 0, 0, 0);
				}
				else
				{
					int iAcNo = pTarget->ActionType(byAction, 0);

					if (byAction == AT_COMMON)
					{
						pTarget->End_DashSkill();
						if( pTarget == CGame_Character::m_Master && CGame_Character::m_Master->m_bSkillNo != 0)
						{
							KMacro::CSkill* pSkill=NULL;
							// 변신전 기술과 변신후 기술은 다르다
							if( CGame_Character::m_Master->m_bSkillNo >= 64 && !KGameSys::IsTransformSkill( CGame_Character::m_Master->m_bSkillNo))
                                pSkill = KMacro::FindShinsuSkill( CGame_Character::m_Master->m_metamoType, CGame_Character::m_Master->m_bSkillNo);	
							else
								pSkill = KMacro::FindSkill( CGame_Character::m_Master->m_bSkillNo);

							if( pSkill)
							{
								LPCTSTR pSkillName = pSkill->GetName();
								KGameSys::AddInfoMessage( KMsg::Make( 126, pSkillName).c_str(), KGameSys::TEXTCOLOR_FAILED); // ★ 질풍신뢰 스킬 상급은신 기술을 사용하지 못했습니다
							}
						}
					}
#ifdef _DEBUG
					if ( CGame_Character::m_Master == pTarget )
					{
						TRACE( "KSocket S2C_ACTION [%d], %d, time(%8.3f)\n", byAction, iAcNo, g_fCurrentTime );
					}
#endif
					pTarget->ModelChange(iAcNo);
				} // end 최종 처리

				if (byAction == AT_DIE) //죽음
				{
					pTarget->m_dwGState |= CGS_KO;
					// 죽으면 여기서 그냥 전력질주와 앉기를 해제한다.
					pTarget->m_bRun = 0;
					pTarget->m_bRest = 0;

					if(CGame_Character::m_Master && pTarget == CGame_Character::m_Master)
					{
						//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포
						if(CGame_Character::m_Master->m_n64MState & CMS_HIDE_CANNON)
						{
							CGame_Character::m_Master->m_n64MState &= ~CMS_HIDE_CANNON;

							if(KMainCharInfo::m_n64MState & CMS_HIDE_CANNON)
							{
								KMainCharInfo::m_n64MState &= ~CMS_HIDE_CANNON;
							}
						}

						// 내가 죽었으므로 각종 정보를 초기화 한다.
						CGame_Character::m_nCannonID = -1;

						KGameSys::m_bMoveLockCannon = FALSE;
						KGameSys::m_bCannonReady = FALSE;
						KGameSys::m_byCannonRtating = 0;

						m_fCannonFirstRotate = 0.0f;
						m_fCannonTransperRotate = 0.0f;
						m_bCannonRangeCheck = FALSE;

						// 어획중이었다면 종료 시키자.
						KHyperView* pView = (KHyperView*)( KWindowCollector::Find( "fishbar" ) );
						if ( pView != NULL )
						{
							KWindowCollector::CloseReservation( "fishbar");
						}

						pView = (KHyperView*)( KWindowCollector::Find( "mbyesno" ) );
						if ( pView != NULL )
						{
						//	pView->Close();
							pView->OnCancel();
						}

						KMainCharInfo::m_dwGState |= CGS_KO;



#ifdef _DEBUG
						if (Game_DebugAttack == _DEBUG_ATTACK_)
							KWindowCollector::GameExit();
						else
#endif //_DEBUG
						{
							KWindowCollector::Load( "revive");
						}

						KMainCharInfo::m_bPVPSrart = FALSE;
					}

					KGameSys::SetTip_InGuildWar( pTarget);
				} // end (byAction == AT_DIE)

			} // end if (pTarget)
#ifdef _DEBUG
			else
			{
				TRACE("Error S2C_ACTION ID(%d) Action(%d), time(%8.3f)\n", nID, byAction, g_fCurrentTime);
				//ASSERT(pTarget);
			}
#endif

			// KGameSys::OnDamage( nID, 0, 0);
		}
		break;

		/*
	case S2C_DAMAGE:
		{
			ASSERT(0);
			int nID, tID;
			WORD wCurHP;
			//WORD wDir;
			ReadPacket( p, "dwd", &nID, &wCurHP, &tID);
			//CGameTarget* pTarget = CGame_Character::FindCharacter(nID);
			//if ( pTarget )
			//{
			//	int iAcNo = pTarget->ActionType(AT_DAMAGE);
			//	pTarget->ModelChange(iAcNo);
			//}
			KGameSys::OnDamage( nID, wCurHP, tID, 0);
		}
		break;
		*/

			/*
			case S2C_DEFENSE:
			{
			int nID;
			WORD wDir;
			p = ReadPacket( p, "dw", &nID, &wDir);
			CGameTarget* pTarget = CGame_Character::FindCharacter(nID);
			if ( pTarget )
			{
			pTarget->ModelBehavior(wDir, AT_DEFENSE);

			if( CGame_Character::m_Master && CGame_Character::m_Master->m_CharaterID == nID)
			KGameSys::AddInfoMessage( KMsg::Get( 140), TEXTCOLOR_ORANGE);
			}
			}
			break;
			*/
	case S2C_INFODIE:
		{
			if( CGame_Character::m_Master){
				int monsterID;
				BYTE bFatal;
				BYTE bSuccess;
				p=ReadPacket( p, "db", &monsterID, &bFatal);
				bSuccess =  bFatal << 1 | 1 ;
				KGameSys::OnDamage( monsterID, 0, 0, CGame_Character::m_Master->m_CharaterID, bSuccess);
			}
		}
		break;

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 일반공격 패킷
	case S2C_ATTACK:
		{
			int nID, monsterID;
			WORD wCurHP, wCurHP_ADD=0;
			BYTE bSuccess;

            // 공격자, 공격 받은자, 공격 데미지, 추가 데미지, 성공여부
			p=ReadPacket( p, "ddwwb", &nID, &monsterID, &wCurHP, &wCurHP_ADD, &bSuccess);	

            // 데미지 계산 및 타켓 처리
			KGameSys::OnDamage(monsterID, wCurHP, wCurHP_ADD, nID, bSuccess, TRUE);
			if (!(bSuccess & 1) && wCurHP == 0 && wCurHP_ADD == 0)
				KGameSys::ShowAttackAvoided(monsterID, (bSuccess & 4) != 0);

            // 공격자를 찾는다.
			CGameTarget* pTarget = CGame_Character::FindCharacter(nID);

            // 공격자를 찾았으면 모델링을 공격 상태로 변경시켜 준다.
			if ( pTarget )
			{

                
                // 추가적 데미지가 존재하면 성공 타입에 특정 비트를 1로 표시
                // 추가적 데미지를 받은 만큼 표시하기 이해 사용
                // 무속성 데미지 이펙트 표현용 비트세팅
				if (wCurHP_ADD) 
					bSuccess |= 8;

				// bSuccess (0: 실패, 비트1: 성공, 비트2: 크리티컬, 비트3: 무속성데미지)
				pTarget->ModelAttack(monsterID, wCurHP, bSuccess, S2C_ATTACK);
			}
#ifdef _DEBUG
			else
			{
				TRACE("Error S2C_ATTACK ID(%d) Target ID(%d), time(%8.3f)\n", nID, monsterID, g_fCurrentTime);
			}
#endif

		}
		break;
	case S2C_SKILL:
		{
			p = KSkillChkSystem::ReadSkillPacket( p);
		}
		break;
	case S2C_SKILLADDVALUE: //diob= 스킬: 상대방이 스킬을 써서 자신을 맞혔을때 서버로부터 이 메시지가 날라온다.
		{
			BYTE bySkill;
			BYTE type;
			int nID;
			int targetID;
			WORD wDamage;
			WORD wADD_Damage=0;

			p = ReadPacket( p, "bbddww", &type, &bySkill, &nID, &targetID, &wDamage, &wADD_Damage);

			CGameTarget *pCaster = CGame_Character::FindCharacter(nID);
			CGameTarget *pTarget = CGame_Character::FindCharacter(targetID);

			if (pCaster)
				pCaster->ModelSkill(bySkill, targetID, 2, wDamage, wADD_Damage, 1);
		}
		break;

	case S2C_EFFECT:
		{
			int nID;
			BYTE byGubun;
			int nAttackNum = 1;
			p=ReadPacket( p, "db", &nID, &byGubun);

            //CHAR str[MAX_PATH] = {0};
            //itoa(byGubun, str, 10);            
            //MessageBox(NULL, str, NULL, NULL);
			
			CGameTarget *pTarget = CGame_Character::FindCharacter(nID);
			if (pTarget)
			{
				if (XSystem::m_nFrameNumber - pTarget->m_nFrameNumber > 1)
					break;

				switch (byGubun)
				{
				case E_HP:
					g_fxEntityManager.AddFxToTarget("effect_skill01",nID);
					break;

				case E_MP:
                    g_fxEntityManager.AddFxToTarget("effect_skill04",nID);
					break;

				case E_LEVELUP:
					g_fxEntityManager.AddFxToTarget("effect_levelup",nID);
                    break;
                	/*
					case E_CHARM:
					g_fxEntityManager.AddFxToTarget("3UR_01-1", nID);
					break;
					case E_POTION:
					g_fxEntityManager.AddFxToTarget("UR_01-2", nID);// 나중에 빠질거
					break;*/
					case E_CHARM_1: //부활주문서
						g_fxEntityManager.AddFxToTarget("UR_01-1", nID);
						break;

					case E_CHARM_2:	//공격향상의주문서
						g_fxEntityManager.AddFxToTarget("UR_01-3", nID);
						break;

					case E_CHARM_3:	//피해감소의주문서
						g_fxEntityManager.AddFxToTarget("UR_02-5", nID);
						break;

					case E_CHARM_4:	//고급참격향상의주문서
						g_fxEntityManager.AddFxToTarget("UR_01-4", nID);
						break;

					case E_CHARM_5: //명중향상의주문서
						g_fxEntityManager.AddFxToTarget("UR_03-2", nID);
						break;

					case E_CHARM_6:	//회피향상의주문서
						g_fxEntityManager.AddFxToTarget("UR_02-3", nID);
						break;

					case E_CHARM_7:	//일반/중급/상급완벽한방어의주문서
						g_fxEntityManager.AddFxToTarget("UR_04-2", nID);
						break;	

					case E_POTION_1: //호랑이발톱물약
						g_fxEntityManager.AddFxToTarget("UR_02-2", nID);
						break;

					case E_POTION_2: //곰가죽의물약
						g_fxEntityManager.AddFxToTarget("UR_02-4", nID);
						break;

					case E_POTION_3: //현명함의물약
						g_fxEntityManager.AddFxToTarget("UR_04-4", nID);
						break;

					case E_POTION_4: //예지의물약
						g_fxEntityManager.AddFxToTarget("UR_04-1", nID);
						break;

					case E_POTION_5: //독수리날개의물약
						g_fxEntityManager.AddFxToTarget("UR_02-1", nID);
						break;	

					case E_CHARM_8: //일반/중급/상급체력흡수의주문서
						g_fxEntityManager.AddFxToTarget("UR_03-3", nID);
						break;

					case E_FLUTE_1: //영혼의뿔피리,뿔피리
						g_fxEntityManager.AddFxToTarget("UR_01-5", nID);
						break;

					case E_STONE_1: //어획의돌
						g_fxEntityManager.AddFxToTarget("UR_03-1", nID);
						break;

					case E_STONE_2: //경험의돌
						g_fxEntityManager.AddFxToTarget("UR_03-5", nID);
						break;

					case E_STONE_3: //부유의돌
						g_fxEntityManager.AddFxToTarget("UR_03-4", nID);
						break;

					case E_LUCKYKEY:
						g_fxEntityManager.AddFxToTarget("Key_02", nID);
						break;

					case E_LUCKSTONE:
						g_fxEntityManager.AddFxToTarget("Key_01", nID);
						break;

					case E_DAMAGED:
						{
							WORD wDamage;
							p=ReadPacket( p, "w", &wDamage);
							KGameSys::Indirect_Damage( nID, (int)wDamage);
							g_particleEntityManager.AddParticleToTargetBone("Bangori34", nID, 1, false, D3DXVECTOR3(0,0,0));
						} break;

					case E_PET_HP:	// 펫 HP증가
						((CGameUser *)pTarget)->AddPetEffect(0);
						break;

					case E_PET_MP:	// 펫 MP증가
						((CGameUser *)pTarget)->AddPetEffect(0);
						break;

					case E_PET_MINMAXATTACK:// 펫 최소 공격력증가
						((CGameUser *)pTarget)->AddPetEffect(0);
						break;

					case E_PET_DEFENSE:	// 펫 방어력증가
						((CGameUser *)pTarget)->AddPetEffect(0);
						break;

					case E_MOD2NDJOB:
						//						g_particleEntityManager.AddParticleToTargetBone("a_s04", nID, -1, false, D3DXVECTOR3(0,0,0));
						break;

					case E_UPPER_CHANCE_STONE:		// 상급 기회의 돌 
						g_particleEntityManager.AddParticleToTargetBone("a_s04", nID, -1, false, D3DXVECTOR3(0,0,0));
						break;

					case E_GUNNERY:		// 포병 깃발 기술 쓰고 나서 성공하면  
						g_particleEntityManager.AddParticleToTargetBone("explosion_flag", nID, -1, false, D3DXVECTOR3(0,0,0));
						break;

#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
					case E_MIX_FLAME:		// 화염석
						g_particleEntityManager.AddParticleToTargetBone("stick_fire01", nID, nAttackNum, false, D3DXVECTOR3(0,0,0));
						break;
					case E_MIX_ICE:			//빙염석
						g_particleEntityManager.AddParticleToTargetBone("stick_ice01", nID, nAttackNum, false, D3DXVECTOR3(0,0,0));
						break;
					case E_MIX_LIGHT:			//낙뢰석
						g_particleEntityManager.AddParticleToTargetBone("stick_lightning01", nID, nAttackNum, false, D3DXVECTOR3(0,0,0));
						break;
					case E_MIX_POISON:			//독운석
						g_particleEntityManager.AddParticleToTargetBone("stick_poison01", nID, nAttackNum, false, D3DXVECTOR3(0,0,0));
						break;
					case E_MIX_PARAL:			//마비석
						g_particleEntityManager.AddParticleToTargetBone("stick_yellow01", nID, nAttackNum, false, D3DXVECTOR3(0,0,0));
						break;
#endif 
					case E_TELEPORT:
						g_fxEntityManager.AddFxToTarget("test_tele", nID);
						break;
					case E_CRITICALHIT:		// 치명적 타격
						g_fxEntityManager.AddFxToTarget("test_item_ef_01", nID );
						break;
					case E_FIREFLAM:			// 화염주술전문화
						g_fxEntityManager.AddFxToTarget("test_item_ef_02", nID );
						break;
					case E_DEFENSE:			// 막아내기
						g_fxEntityManager.AddFxToTarget("test_item_ef_03", nID );
						break;
					case E_OVERATTENTION:	// 집중력강화
						g_fxEntityManager.AddFxToTarget("test_item_ef_04", nID );
						break;
					case E_PROBOW:			// 활전문화
						g_fxEntityManager.AddFxToTarget("test_item_ef_05", nID );
						break;
					case E_INPYOSUL:			// 인표술
						g_fxEntityManager.AddFxToTarget("test_item_ef_06", nID );
						break;
					case E_PROARMS:			// 무기 전문화
						g_fxEntityManager.AddFxToTarget("test_item_ef_07", nID );
						break;
					case E_PROLIGHTNING:		// 전격주술전문화
						g_fxEntityManager.AddFxToTarget("test_item_ef_08", nID );
						break;
					case E_PERFECTAVOID:		// 완전회피
						g_fxEntityManager.AddFxToTarget("test_item_ef_09", nID );
						break;
					case E_PROICE:			// 빙격주술전문화
						g_fxEntityManager.AddFxToTarget("test_item_ef_10", nID );
						break;
					case E_ATTENTION:		// 집중
						g_fxEntityManager.AddFxToTarget("test_item_ef_11", nID );
						break;
					case E_REVIVAL:			// 소생술
						g_fxEntityManager.AddFxToTarget("test_item_ef_12", nID );                        
						break;
					case E_TAEGUK:			// 태극
						g_fxEntityManager.AddFxToTarget("test_item_ef_13", nID );
						break;
                    case E_REMOVE_MONSTER: 
                        break;
				}
			}
		}
		break;
		//case S2C_EFFECT:
		//	{
		//		int nCharaterID, nAttackID;
		//		BYTE byAttack_Kind;
		//		p=ReadPacket( p, "ddb", &nCharaterID, &nAttackID, &byAttack_Kind);			
		//		g_effectEntityManager.CreateEffect(ET_, nCharaterID, nAttackID, true)
		//	}
		//	break;
	case S2C_MAPSTATE:
		{
			p = KWorldEffectSystem::SetStateKey( p);
		}
		break;
	case S2C_MSTATE: // CMS_ // 추후 CMSEX_로 확장
		{
			int nID;
			__int64 n64MState;

			p=ReadPacket( p, "dI", &nID, &n64MState);

			CGameTarget* pTarget = NULL;
			pTarget = CGame_Character::FindCharacter(nID);
			/*
			#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06 // 대포 시스템 추가 연습
			CGameTarget* pCannon;
			int nCannonID = -1;  //대포의 인뎃스는 따로 받아야 한다.
			#endif
			*/
			if( pTarget)
			{
				if( CGame_Character::m_Master && CGame_Character::m_Master->m_CharaterID == nID)
				{
					// Buff설정 0 = OFF
					KGameSys::InsertBuff( 0, nID, 0, 0, n64MState, 0);

					KMainCharInfo::m_n64MState = n64MState;

					KMsg::BitChangeInfo( pTarget->m_n64MState, n64MState, CMS_BOOST, KMsg::SkillName( 0), KGameSys::TEXTCOLOR_BLUE);			
				}

                // 현재 전달상태에 따른 액션
				if( pTarget->m_byKind == CK_PLAYER)
				{
					CGameUser *pUser = (CGameUser *)CGame_Character::FindCharacter(nID);
					if( pUser)
						pUser->Chk_MState( n64MState);
				}				

                // 타켓의 상태를 입력
				pTarget->m_n64MState = n64MState;
				pTarget->m_bRun = (BYTE)(n64MState & CMS_BOOST);
			}
#ifdef _DEBUG
			else
			{
				TRACE("Error S2C_ACTION ID(%d) n64MState(%d), time(%8.3f)\n", nID, n64MState, g_fCurrentTime);
				//ASSERT(pTarget);
			}
#endif
		}
		break;



    case S2C_MSTATEEX: // CMSEX_ // CMS_의 확장판
		{
			DWORD dwMStateEX;
			p = ReadPacket( p, "d", &dwMStateEX);
			if( CGame_Character::m_Master)
			{
				// Buff설정
				KGameSys::InsertBuff( 0, 0, 0, 0, (__int64)dwMStateEX, 13);	
				KMainCharInfo::m_n64MState_EX = (__int64)dwMStateEX;
			}

		}
		break;
    // 서버에서 게임내 캐릭터의 상태 정보를 보내준다.
	case S2C_GSTATE:
		{
			const int payloadSize = packet->nSize - PACKET_RESERVED_LENGTH;
			int nID;
			DWORD classicGState;
			__int64 dwGState;
			if (payloadSize == sizeof(nID) + sizeof(dwGState))
				ReadPacket(p, "dI", &nID, &dwGState);
			else if (payloadSize == sizeof(nID) + sizeof(classicGState))
			{
				// The classic server sends only the low 32 bits.
				ReadPacket(p, "dd", &nID, &classicGState);
				dwGState = classicGState;
			}
			else
				break;
			CGameTarget* pTarget = CGame_Character::FindCharacter(nID);
			if( pTarget)
			{
                // 타켓이 유저일때만 처리
				if ( pTarget->m_byKind == CK_PLAYER)
				{
					// 자객이름 공개 /비공개
					BOOL bShowName=FALSE;

/* DEF_HALLOWEEN_OEN_20081020 할로윈 이벤트 패치되면서 막음
#ifdef DEF_EVENT_HALLOWEEN_BLUEYALU_20061016
					//if ( CGame_Character::m_Master->m_CharaterID = nID )
					if (pTarget == CGame_Character::m_Master)
					{
						KMainCharInfo::m_dwGState_Halloween = dwGState;
						//pTarget->m_dwGStateHalloween = dwGState;
					}
					pTarget->m_dwGStateHalloween = dwGState;
#endif
*/

                    // 해당 유저의 상태를 변경한다.
					pTarget->GStateModelChange(pTarget->m_dwGState, dwGState);

                    // 캐릭터가 죽지 않았고 공성전 상태이며 KO상태가 아닐때?? 이름을 보인다.
					if( KMainCharInfo::m_bCastle && (pTarget->m_iDie != 0 && !(dwGState & CGS_KO)))
					{
						bShowName = TRUE;
					}


                    // 전달받은 상태가 KO상태가 아니고 현재 캐릭터 상태가 KO상태이거나 죽은 상태일 때
					if (!(dwGState & CGS_KO) && (pTarget->m_dwGState & CGS_KO || pTarget->m_iDie != 0))
					{
						if (CGame_Character::m_Master == pTarget)
							KWindowCollector::CloseReservation( "revive");

						pTarget->m_iDie = 0;
						pTarget->m_nCurHP = 100;
						pTarget->ModelChange(0);

						bShowName = TRUE;
					}
                    // 캐릭터의 이름이 현재 메인캐릭터와 같을때
					if( !strcmp( pTarget->m_pCharaterName, KMainCharInfo::m_szName.c_str()))
					{
						KGameSys::InsertBuff( 0, nID, 0, 0, dwGState, 2);

						// 생산 활동 중단.
						if( (KMainCharInfo::m_dwGState & CGS_COOKING) && !( dwGState & CGS_COOKING))
						{
							KMainCharInfo::m_dwGState = dwGState;	// 창 닫을때 비교해야 하므로 여기서도 변경하자

							KGameSys::EndProductionbar();
						}

						KMainCharInfo::m_dwGState = dwGState;
					}

                    // 타켓의 상태가 ONTRANSFORM(변신?) 과정중이고 전달받은 상태가 변신과정이 아닐때
					if (pTarget->m_dwGState & CGS_ONTRANSFORM && !(dwGState & CGS_ONTRANSFORM))
					{
						((CGameUser *)pTarget)->Metamorphose(METAMO_ORIGIN,0);

						if( !strcmp( pTarget->m_pCharaterName, KMainCharInfo::m_szName.c_str()))
						{
							KHyperView* pView = (KHyperView*) KWindowCollector::Find( "transform");
							if( pView)
								pView->UpdateData();
						}
					}

                    // 케릭터가 PK상태가 아니고 전달받은 상태가 PK상태일때
					if( !(pTarget->m_dwGState & CGS_PKSTATEOPEN) && (dwGState & CGS_PKSTATEOPEN))
						bShowName = TRUE;
					else if( (pTarget->m_dwGState & CGS_PKSTATEOPEN) && !(dwGState & CGS_PKSTATEOPEN))
						bShowName = TRUE;					


					else
					{
						pTarget->SetWeaponItemInfo( dwGState);
						pTarget->SetDefenscItemInfo( dwGState);
					}

                    // 캐릭터의 상태를 전달받은 상태로 바꾼다..
					pTarget->m_dwGState = dwGState;

					if( bShowName )
						pTarget->SetTip( pTarget->m_pCharaterName, 0, 0, TRUE);	


				}
				// 타켓이 몬스터일때
				else if ( pTarget->m_byKind == CK_MONSTER )
				{
					pTarget->m_dwGState = dwGState;
					pTarget->OnChangeGState();
				}
                // 타켓이 npc일때
				else if ( pTarget->m_byKind == CK_NPC )
				{
					pTarget->m_dwGStateOld = pTarget->m_dwGState;
					pTarget->m_dwGState = dwGState;
					pTarget->OnChangeGState();
				}
			}
#ifdef _DEBUG
			else
			{
				TRACE("Error S2C_GSTATE ID(%d) dwGState(%d), time(%8.3f)\n", nID, dwGState, g_fCurrentTime);
				ASSERT(pTarget);
			}
#endif
		}
		break;		

	case S2C_PET:
		{
			ASSERT(CGame_Character::m_Master);

			BYTE byCode, byKind;
			ReadPacket( p, "bb", &byCode, &byKind);

			if (!CGame_Character::m_Master)
				return TRUE;

			if (byCode == 0)
			{				
				KGameSys::AddInfoMessage( KMsg::Make(1090, KMsg::Get( 1093 + byKind)).c_str(), TEXTCOLOR_INFOMSG);
				KGameSys::InsertBuff(114 + byKind, 7200000, 0, 0, 0, CCharBuff::FORCE_TO_BUFF_ON);
			}
			else
			{				
				KGameSys::AddInfoMessage( KMsg::Make(1091, KMsg::Get( 1093 + byKind)).c_str(), TEXTCOLOR_INFOMSG);
				KGameSys::InsertBuff(114 + byKind, 0, 0, 0, 0, CCharBuff::FORCE_TO_BUFF_OFF);
			}
		}
		break;

	case S2C_GETSTALLINFO:
		{
			BYTE byType, byCount;
			int nID, nVersion;
			ReadPacket( p, "bd", &byType, &nID);

			if( byType == 1)
			{
				char* szTemp = NULL;
				char szTitle[MAX_PATH]={0,};				
				p = ReadPacket( p, "bds", &byType, &nID, &szTemp);							

				CGameTarget* pTarget = CGame_Character::FindCharacter(nID);					
				if( pTarget && (pTarget->m_dwGState & CGS_ONSTALL))
				{
					std::string strTemp = szTemp;
					if( KSetting::op.m_nFilterOnOff == 0)
						g_cFilter.FilterTest( strTemp);

					sprintf( szTitle, "[ %s ] %s", pTarget->m_pCharaterName, strTemp.c_str());
					pTarget->SetTipEX( szTitle, RGB(255,255,0));
				}
			}
			else
			{
				KHyperView* pView = (KHyperView*) KWindowCollector::Find( "bazaa");
				if( pView)			
					p=pView->ProcessPacket(p);
				else if( CGame_Character::m_Master)
				{					
					if( nID != CGame_Character::m_Master->m_CharaterID)
					{
						pView = (KHyperView*) KWindowCollector::Load( "bazaa");
						if( pView)
							p=pView->ProcessPacket(p);
					}
					else
					{
						p = ReadPacket( p, "bddb",  &byType, &nID, &nVersion, &byCount);
						if( byCount == 0)
						{                    
                            KSocket::WritePacketAutoCrc( C2S_SWITCHSTALL, "b", 0);
						}
					}
				}
			}
		}
		break;

	case S2C_GUILD:
		{
			BYTE byCode;
			p=ReadPacket( p, "b", &byCode);

			KHyperView* pGuildMsgBox = (KHyperView*) KWindowCollector::Find( "guildmsgbox");

			switch( byCode)
			{
			case G_MSG:
				{						
					BYTE byMsg;
					char* szTemp = NULL;
					std::strstream s;

					p=ReadPacket( p, "b", &byMsg);

					switch( byMsg)
					{
					case GMSG_TODAYMESSAGE:				// 부 공지									
						p=KGuildSystem::SetGuildNotice( p);																								
						break;
					case GMSG_CONNECT:					// 게임 접속									
						p=KGuildSystem::Connect_InGuild( p);			
						break;
					case GMSG_DISCONNECT:				// 게임 종료		
						p=KGuildSystem::DisConnect_InGuild( p);		
						if( pGuildMsgBox )			
							pGuildMsgBox->OnSetType( 8);
						break;
					case GMSG_CREATE_LEVEL_LIMIT:		// 레벨 30이상
						KWindowCollector::MBox( 429, MB_OK);
						if( pGuildMsgBox )			
							pGuildMsgBox->OnSetType( 8);
						break;
					case GMSG_CREATE_MONEY_LIMIT:		// 기부금 100,000전
						KWindowCollector::MBox( 430, MB_OK);	
						if( pGuildMsgBox )			
							pGuildMsgBox->OnSetType( 8);
						break;
					case GMSG_CREATE_NOHEAD:			// 일행장만 가능
						KWindowCollector::MBox( 431, MB_OK);
						if( pGuildMsgBox )			
							pGuildMsgBox->OnSetType( 8);
						break;
					case GMSG_CREATE_NOFULLPARTY:		// 최소 6인 일행만 가능
						KWindowCollector::MBox( 432, MB_OK);
						if( pGuildMsgBox )			
							pGuildMsgBox->OnSetType( 8);
						break;
					case GMSG_CREATE_ALREADYMEMBER:		// 일행중 누군가 다른 부 소속이거나 이미 선포중일때
						KWindowCollector::MBox( 433, MB_OK);
						if( pGuildMsgBox )			
							pGuildMsgBox->OnSetType( 8);
						break;
					case GMSG_DATE_LIMIT:				// 부 합류 날짜 제한
						{
							int	nDate;
							p=ReadPacket( p, "sd", &szTemp, &nDate);
							time_t t = nDate;
							struct tm *Time = localtime( &t);									
							s << szTemp << std::ends;
							KWindowCollector::MBox( KMsg::Make( 434, s.str(), 1900+Time->tm_year, Time->tm_mon+1, Time->tm_mday, Time->tm_hour, Time->tm_min).c_str(), MB_OK);			
						} break;
					case GMSG_CREATE_POINT_LIMIT:		// 공헌도 총 합 60 이상
						KWindowCollector::MBox( 435, MB_OK);
						if( pGuildMsgBox )			
							pGuildMsgBox->OnSetType( 8);
						break;

					case GMSG_CREATE_CONSENTWAIT:		// 부 동의서를 기다림
						{
							if( pGuildMsgBox )			
								pGuildMsgBox->OnSetType( 2);					
						} break;
					case GMSG_CREATE_ALREADYCANCEL:		// 이미 부 선포가 취소가 됨
						KWindowCollector::MBox( 438, MB_OK);
						if( pGuildMsgBox )			
							pGuildMsgBox->OnSetType( 8);
						break;
					case GMSG_CREATE_ALREADYCONSENT:	// 이미 부 선포 동의를 했음
						KWindowCollector::MBox( 439, MB_OK);
						if( pGuildMsgBox )			
							pGuildMsgBox->OnSetType( 8);
						break;
					case GMSG_CREATE_CONSENT:			// 부 선포를 동의/취소 했음
						{
							BYTE byConsent;
							p=ReadPacket( p, "sb", &szTemp, &byConsent);									
							s << szTemp << std::ends;
							if( byConsent)
								KGameSys::AddInfoMessage( KMsg::Make(436, s.str()).c_str(), TEXTCOLOR_INFOMSG);										
							else
							{
								KWindowCollector::MBox( KMsg::Make( 437, s.str()).c_str(), MB_OK);
								if( pGuildMsgBox )			
									pGuildMsgBox->OnSetType( 8);
							}
						} break;					

					case GMSG_LACK_SKILL:				// 권한이 없음
						KWindowCollector::MBox( 440, MB_OK);
						break;
					case GMSG_CREATE_INVALID_NAME:		// 사용할 수 없는 부 이름
						{
							KWindowCollector::MBox( 441, MB_OK);
							if( pGuildMsgBox)
								pGuildMsgBox->OnSetType( 8);
							if( !KWindowCollector::Find( "guildname"))									
								KWindowCollector::Load( "guildname");
						} break;
					case GMSG_CREATE_SAMENAME:			// 이미 사용하고 있는 부 이름
						{
							KWindowCollector::MBox( 442, MB_OK);
							if( pGuildMsgBox )			
								pGuildMsgBox->OnSetType( 8);
							if( !KWindowCollector::Find( "guildname"))								
								KWindowCollector::Load( "guildname");
						} break;
					case GMSG_CREATE_NOT_ALLCONSENT:	// 부 동의서가 완료되지 않았음
						KWindowCollector::MBox( 443, MB_OK);
						break;
					case GMSG_CREATE_COMPLET:			// 부가 선포 됨
						{
							p=ReadPacket( p, "s", &szTemp);									
							s << szTemp << std::ends;
							KWindowCollector::MBox( KMsg::Make( 444, s.str()).c_str(), MB_OK);
						} break;
					case GMSG_CONFLUX_DISCONNECT:		// 합류자가 비접속 상태
						KWindowCollector::MBox( 445, MB_OK);
						break;
					case GMSG_CONFLUX_ALREADYMEMBER:	// 합류자가 이미 다른 부에 소속되거나 부 선포중이기 때문에 불가능
						KWindowCollector::MBox( 446, MB_OK);
						break;
					case GMSG_CONFLUX_COMPLET:			// 부에 합류								
						p=KGuildSystem::Conflux_InGuild( p);								
						break;
					case GMSG_SECESSION_LEADER:			// 군주는 부에서 탈퇴할 수 없음
						KWindowCollector::MBox( 448, MB_OK);
						break;
					case GMSG_SECESSION:				// 부에서 탈퇴
						p=KGuildSystem::Secession_InGuild( p);
						break;
					case GMSG_SECESSION_COMPLET:		// 탈퇴 완료
						KGuildSystem::Secession_IsMe_InGuild();								
						break;
					case GMSG_NOMEMBER:					// 부원이 아님
						KWindowCollector::MBox( 451, MB_OK);
						break;
					case GMSG_BANISH_LEADER:			// 군주는 부에서 추방할 수 없음
						KWindowCollector::MBox( 452, MB_OK);
						break;
					case GMSG_BANISH:					// 부에서 추방								
						p=KGuildSystem::Banish_InGuild( p);				
						break;
					case GMSG_BANISH_COMPLET:			// 추방 완료
						KGameSys::AddInfoMessage( KMsg::Get(454), TEXTCOLOR_INFOMSG);

						break;
					case GMSG_APPOINTMENT_LEADER:		// 군주는 임명할 수 없음
						KWindowCollector::MBox( 455, MB_OK);
						break;
					case GMSG_SUBLEADER_DATE_LIMIT:		// 부군주 임명 가능한 날짜
						{
							int	nDate;
							p=ReadPacket( p, "d", &nDate);
							time_t t = nDate;
							struct tm *Time = localtime( &t);
							KWindowCollector::MBox( KMsg::Make( 456, 1900+Time->tm_year, Time->tm_mon+1, Time->tm_mday, Time->tm_hour, Time->tm_min).c_str(), MB_OK);			
						} break;
					case GMSG_APPOINTMENT_SAMECLASS:	// 임명할 등급이 같은 등급
						KWindowCollector::MBox( 457, MB_OK);
						break;
					case GMSG_APPOINTMENT_FULL:			// 임명할 등급의 빈 자리가 없음
						KWindowCollector::MBox( 458, MB_OK);
						break;
					case GMSG_APPOINTMENT_COMPLET:		// 임명 완료															
						p=KGuildSystem::ClassChange_InGuild( p);									
						break;
					case GMSG_DISSOLUTION:				// 부가 해체 됨
						KGuildSystem::GuildDissolution();
						KWindowCollector::MBox( 460, MB_OK);
						break;
					case GMSG_DISSOLUTION_COMPLET:		// 부 해체 완료
						KWindowCollector::MBox( 461, MB_OK);
						break;
					case GMSG_TITLE_INVALID:			// 사용할 수 없는 등급
						KWindowCollector::MBox( 462, MB_OK);
						break;
					case GMSG_TITLE_COMPLET:			// 부관직명 변경								
						p=KGuildSystem::TitleChange_InGuild( p);								
						break;
					case GMSG_HAVE_NO_EXP:				// 남은 경험치 없음
						KWindowCollector::MBox( 464, MB_OK);
						break;
					case GMSG_EXPADD:					// 경험치를 투자
						{
							int nExp;
							p=ReadPacket( p, "d", &nExp);
							KWindowCollector::MBox( KMsg::Make( 465, nExp).c_str(), MB_OK);
						} break;								
					case GMSG_EXPFULL:
						KWindowCollector::MBox( 499, MB_OK);
						break;
					case GMSG_SETSKILL_COMPLET:			// 부 등급 기능설정 완료
						KGameSys::AddInfoMessage( KMsg::Get(466), TEXTCOLOR_INFOMSG);								
						break;
					case GMSG_SETSTANDARD_COMPLET:		// 부 문장 설정 완료
						{
							int nFlag=0;
							p=ReadPacket( p, "d", &nFlag);
							KGameSys::AddInfoMessage( KMsg::Get(467), TEXTCOLOR_INFOMSG);
							KHyperView* pView = (KHyperView*) KWindowCollector::Find( "createflag");
							if( pView )						
								pView->OnSetType( 0);

							if( CGame_Character::m_Master)
							{
								CGame_Character::m_Master->m_flagMarkIndex = nFlag & 0xff;
								CGame_Character::m_Master->m_flagInnerColorIndex = (nFlag & 0xf00) >> 8;
								CGame_Character::m_Master->m_flagOuterColorIndex = (nFlag & 0xf000) >> 12;
							}
						} break;
					case GMSG_SETCONNECTTELL_SAME:		// 접속상태 값이 현재와 갑습니다.
						KGameSys::AddInfoMessage( KMsg::Get(468), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_SETCONNECTTELL_COMPLET:	// 접속상태 설정이 완료
						KGameSys::AddInfoMessage( KMsg::Get(469), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_CONFLUX_TEMPMEMBERFULL:	// 임시길드원수을 이 이상 뽑을 수 없습니다.
						KGameSys::AddInfoMessage( KMsg::Get(487), TEXTCOLOR_INFOMSG);								
						break;
					case GMSG_APPOINTMENT_MEMBERFULL:	// 길드인원이 가득찾습니다.
						KGameSys::AddInfoMessage( KMsg::Get(488), TEXTCOLOR_INFOMSG);								
						break;
					case GMSG_CONFLUX_OFFER_DISCONNECT:	// 길드 가입 권유 대상자가 비접속
						KGameSys::AddInfoMessage( KMsg::Get(494), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_CONFLUX_CANCEL:			// 가입 권유 거절
						{
							p=ReadPacket( p, "s", &szTemp);
							s << szTemp << std::ends;
							KGameSys::AddInfoMessage( KMsg::Make(495, s.str()).c_str(), TEXTCOLOR_INFOMSG);
						} break;
					case GMSG_CONFLUX_U_ALREADYMEMBER:
						KGameSys::AddInfoMessage( KMsg::Get(496), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_CONFLUX_SENDOK:
						{
							p=ReadPacket( p, "s", &szTemp);
							s << szTemp << std::ends;
							KGameSys::AddInfoMessage( KMsg::Make(507, s.str()).c_str(), TEXTCOLOR_INFOMSG);
						} break;
					case GMSG_MEMBERLEVELUP:								
						p=KGuildSystem::LevelUp_InGuild( p);
						break;
					case GMSG_UNKNOWN_CLASS:
						KWindowCollector::MBox( 508, MB_OK);
						break;
					case GMSG_GUILDNOTICE_INVALID:
						KGameSys::AddInfoMessage( KMsg::Get(544), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_SKILL_LEVEL_LIMIT:	// 길드 레벨 부족
						KGameSys::AddInfoMessage( KMsg::Get(567), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_ALLIANCE_U_ALREADY:	// 동맹신청은 비동맹중이거나 동맹의맹주여야 합니다.
						KGameSys::AddInfoMessage( KMsg::Get(568), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_ALLIANCE_INVALID_DATE:// 동맹신청은 1일과 15일사이여야 합니다.
						KGameSys::AddInfoMessage( KMsg::Get(569), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_ALLIANCE_DISCONNECT:	// 존재하지 않는 부거나 군주가 접속해있지 않습니다.
						KGameSys::AddInfoMessage( KMsg::Get(570), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_ALLIANCE_ALREADY:		// 이미 동맹중입니다.
						KGameSys::AddInfoMessage( KMsg::Get(571), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_ALLIANCE_OFFER:		// (날짜) 동맹 신청
						{		
							KHyperView* pGuildMsgBox2 = (KHyperView*) KWindowCollector::Find( "guildmsgbox2");
							if( !pGuildMsgBox2)
								pGuildMsgBox2 = (KHyperView*) KWindowCollector::Load( "guildmsgbox2");

							if( pGuildMsgBox2)
							{
								pGuildMsgBox2->OnSetType( 2);
								p=pGuildMsgBox2->ProcessPacket( p);
							}
						} break;
					case GMSG_ALLIANCE_OFFER_SEND:	// ??부에게 동맹을 신청했습니다.
						{
							char* szName=NULL;			
							p=ReadPacket( p, "s", &szName);
							s << szName << std::ends;
							KGameSys::AddInfoMessage( KMsg::Make(573, s.str()).c_str(), TEXTCOLOR_INFOMSG);
						} break;
					case GMSG_ALLIANCE_FULL:		// 더 이상 동맹을 할 수가 없습니다.
						KGameSys::AddInfoMessage( KMsg::Get(574), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_ALLIANCE_COMPLET:		// B부는 A부의 동맹에 (날짜) 까지의 동맹에 참여했습니다.
						{									
							int nGID, nDate;
							char* szNameA=NULL;
							char* szNameB=NULL;
							char* szGuildBMaster=NULL;
							ReadPacket( p, "sdssd", &szNameA, &nGID, &szNameB, &szGuildBMaster, &nDate);

							time_t t = nDate;
							struct tm *Time = localtime( &t);

							KWindowCollector::MBox( KMsg::Make(575, szNameB, szNameA, 1900+Time->tm_year, Time->tm_mon+1, Time->tm_mday, Time->tm_hour, Time->tm_min).c_str(), MB_OK);
							p = KGuildSystem::AddAllianceGuild( p);
						} break;
					case GMSG_ALLIANCE_CANCEL:		// ??부는 동맹을 거절했습니다.
						{
							char* szName=NULL;			
							p=ReadPacket( p, "s", &szName);
							s << szName << std::ends;
							KGameSys::AddInfoMessage( KMsg::Make(576, s.str()).c_str(), TEXTCOLOR_INFOMSG);
						} break;
					case GMSG_ALLIANCE_EXPIRE:		// 동맹 기간이 종료되었습니다.
						KWindowCollector::MBox( KMsg::Get(577), MB_OK);
						KGuildSystem::AllianceGuild_Clear();
						break;

					case GMSG_ALLIANCE_NO_PERIOD:	// 동맹신청을 할 수 없는 기간입니다.
						KGameSys::AddInfoMessage( KMsg::Get(541), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_ALLIANCE_POSTPONE:	// 점령전으로 인한 동맹기간 연장
						{
							int nDate;							
							p=ReadPacket( p, "d",&nDate);

							time_t t = nDate;
							struct tm *Time = localtime( &t);

							KWindowCollector::MBox( KMsg::Make(588, 1900+Time->tm_year, Time->tm_mon+1, Time->tm_mday, Time->tm_hour, Time->tm_min).c_str(), MB_OK);									
						} break;
					case GMSG_WARDECLARE_NO_PERIOD:	// 점령전 신청기간이 아닙니다.
						KGameSys::AddInfoMessage( KMsg::Get(589), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WARDECLARE_NO_LEADER:	// 동맹시는 맹주만이 점령전을 신청할 수 있습니다.
						KGameSys::AddInfoMessage( KMsg::Get(590), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WARDECLARE_LORD:		// 당신의 성입니다.
						KGameSys::AddInfoMessage( KMsg::Get(591), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WARDECLARE_ALLIANCE:	// 성주와 동맹관계입니다.
						KGameSys::AddInfoMessage( KMsg::Get(592), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WARDECLARE_MONEY_LIMIT:		// 점령전 비용이 부족합니다.
						KGameSys::AddInfoMessage( KMsg::Get(593), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WARDECLARE_ALREADYDECLARE:	// 이미 점령전을 선포하였습니다.
						KGameSys::AddInfoMessage( KMsg::Get(594), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WARDECLARE:			//클라이언트가 성아뒤와 이름을 갖고있기
						{
							int nCID;
							char* szGuildName=NULL;							
							p=ReadPacket( p, "ds",&nCID, &szGuildName);
							int nIndex = KMacro::FindCastleName( nCID);

							KGameSys::AddInfoMessage( KMsg::Make(595, szGuildName, KMsg::Get(nIndex)).c_str(), TEXTCOLOR_INFOMSG);
						} break;
					case GMSG_WARBEGIN:				// 성의 점령전이 시작됬습니다.
						{
							int nCID;
							p=ReadPacket( p, "d",&nCID);
							int nIndex = KMacro::FindCastleName( nCID);
							p = KGuildSystem::AddGuildWarGID( p);

							KMainCharInfo::m_bCastle = TRUE;	// 공성전 중.

							// Buff설정
							KGameSys::InsertBuff(0, 0, 0, 0, 0, 4);						

							KGameSys::AddInfoMessage( KMsg::Make(596, KMsg::Get(nIndex)).c_str(), TEXTCOLOR_INFOMSG);
						}break;
					case GMSG_WAREND_WIN:			// 성의 점령전에 승리하였습니다.
						{
							int nCID;
							char* szWinGuildName=NULL;
							p=ReadPacket( p, "ds",&nCID, &szWinGuildName);
							int nIndex = KMacro::FindCastleName( nCID);
							KMainCharInfo::m_bCastle = FALSE;	// 공성전 끝

							// 점령전에서 승리한 길드가 'NPC'면...
							if( strlen( szWinGuildName) <= 0)
							{
								KGameSys::SetScreeninfo( 0, KMsg::Make(623, KMsg::Get(nIndex)).c_str());
							}
							else
							{
								// 승리한 길드가 우리 길드면...
								if( CGame_Character::m_Master && !strcmp( szWinGuildName, CGame_Character::m_Master->m_pCharaterGuildName)) 
									KGameSys::AddInfoMessage( KMsg::Make(597, KMsg::Get(nIndex)).c_str(), TEXTCOLOR_INFOMSG);									

								KGameSys::SetScreeninfo( 0, KMsg::Make(622, KMsg::Get(nIndex), szWinGuildName).c_str());							
							}

							// Buff설정
							KGameSys::InsertBuff(0, 0, 0, 0, 0, 5);

							KHyperView* pView = (KHyperView*) KWindowCollector::Find( "castlewarbar");
							if( pView )
								pView->OnCancel();
						}break;
					case GMSG_WAREND_LOSE:			// 성의 점령전에 패하였습니다.
						{
							int nCID;
							p=ReadPacket( p, "d",&nCID);
							int nIndex = KMacro::FindCastleName( nCID);
							KMainCharInfo::m_bCastle = FALSE;	// 공성전 끝
							KGameSys::AddInfoMessage( KMsg::Make(598, KMsg::Get(nIndex)).c_str(), TEXTCOLOR_INFOMSG);

							// Buff설정
							KGameSys::InsertBuff(0, 0, 0, 0, 0, 5);

							KHyperView* pView = (KHyperView*) KWindowCollector::Find( "castlewarbar");
							if( pView )
								pView->OnCancel();
						}break;
					case GMSG_WARUNFURL_NO_DECLARE:	// 점령전을 선포한 곳이 아닙니다.
						KGameSys::AddInfoMessage( KMsg::Get(599), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WARUNFURL_ALREADY:	// 이미 기를 세우는 중입니다.
						KGameSys::AddInfoMessage( KMsg::Get(601), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WARUNFURL_STANDARDLIVE:		// 깃발이 파괴되기 전에는 설치할 수 없습니다.
						KGameSys::AddInfoMessage( KMsg::Get(602), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WAR_UNFURLSTANDARD_BEGIN:		// 기를 새우기 시작.
						{
							if( !KWindowCollector::Find( "castlewarbar"))													
								KWindowCollector::Load( "castlewarbar");
							KGameSys::AddInfoMessage( KMsg::Get(603), TEXTCOLOR_INFOMSG);
						} break;
					case GMSG_WAR_UNFUELCOMPLET:			// 기를 새웠다
						{
							int nCID;
							char* szGuildName=NULL;
							p=ReadPacket( p, "ds", &nCID, &szGuildName);
							int nCastleIndex = KMacro::FindCastleName( nCID);

							KHyperView* pView = (KHyperView*) KWindowCollector::Find( "castlewarbar");
							if( pView )
								pView->OnCancel();

							KGameSys::SetScreeninfo( 0, KMsg::Make(635, szGuildName, KMsg::Get(nCastleIndex) ).c_str());
							KGameSys::SetScreeninfo( 0, KMsg::Make(1067, szGuildName).c_str());
						} break;
					case GMSG_TAX_NO_LORD:			// 성주가 아닙니다.
						KGameSys::AddInfoMessage( KMsg::Get(604), TEXTCOLOR_FAILED);
						break;
					case GMSG_TAX_DEVIATE:			// 세율조정 범위를 벗어났습니다.
						KGameSys::AddInfoMessage( KMsg::Get(605), TEXTCOLOR_FAILED);
						break;
					case GMSG_TAX_SET_RATE_COMPLET:	// 세율조정이 완료됬습니다.
						{
							KHyperView* pView = (KHyperView*) KWindowCollector::Find( "management");
							if( pView )
							{
								pView->OnSetType( 1);
								p = pView->ProcessPacket( p);
							}
							KGameSys::AddInfoMessage( KMsg::Get(606), TEXTCOLOR_INFOMSG);
						} break;		
					case GMSG_WARDECLARE_COUNT_OVER:
						KGameSys::AddInfoMessage( KMsg::Get(607), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_GATE_LIMIT:
						KGameSys::AddInfoMessage( KMsg::Get(610), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_SET_GATELIMIT_COMPLET:
						KGameSys::AddInfoMessage( KMsg::Get(611), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WAR_NOPERIOD:			// 점령전중이 아닙니다.
						KGameSys::AddInfoMessage( KMsg::Get(616), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WAR_NO_LEADER:		// 동맹의 맹주가 아닙니다.
						KGameSys::AddInfoMessage( KMsg::Get(617), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WAR_NO_RELATION:		// 점령전과 관련이 없는 관계입니다.
						KGameSys::AddInfoMessage( KMsg::Get(618), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_CONFLUX_NOPERIOD:		// 점령전시 부초대 금지
						KGameSys::AddInfoMessage( KMsg::Get(619), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WARUNFURL_U_ALREADY:	// 이미 다른 상대가 설치중이다.
						KGameSys::AddInfoMessage( KMsg::Get(621), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_GATE_LIMIT_GUILD:
						KGameSys::AddInfoMessage( KMsg::Get(631), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_GATE_LIMIT_ALLIANCE:
						KGameSys::AddInfoMessage( KMsg::Get(632), TEXTCOLOR_INFOMSG);
						break;
					case GMSG_WAR_BROKEN_STANDARD:
						{
							int nCID;
							char* szGuildName=NULL;
							BYTE byFlag=0;
							p=ReadPacket( p, "dsb", &nCID, &szGuildName, &byFlag);									

							int nCastleIndex = KMacro::FindCastleName( nCID);
							if( strlen( szGuildName) > 0)
							{
								if( byFlag==1)
									KGameSys::SetScreeninfo( 0, KMsg::Make(1068, szGuildName).c_str());
								else
									KGameSys::SetScreeninfo( 0, KMsg::Make(636, KMsg::Get(nCastleIndex), szGuildName).c_str());
							}
							else
								KGameSys::SetScreeninfo( 0, KMsg::Make(637, KMsg::Get(nCastleIndex)).c_str());
						} break;
					case GMSG_WAR_BROKEN_GATE:
						{
							int nCID;
							BYTE byGeteNum;								
							p=ReadPacket( p, "db", &nCID, &byGeteNum);
							int nCastleIndex = KMacro::FindCastleName( nCID);
							int nGateIndex = KMacro::FindCastleGateName( nCID, byGeteNum);

							KGameSys::SetScreeninfo( 0, KMsg::Make(638, KMsg::Get(nCastleIndex), KMsg::Get(nGateIndex)).c_str());
						} break;
					case GMSG_WAR_TIME:
						{									
							BYTE byMin, bySec;								
							p=ReadPacket( p, "bb", &byMin, &bySec);

							if( byMin)
								KGameSys::SetScreeninfo( 2, KMsg::Make(645, byMin).c_str());
							else
								KGameSys::SetScreeninfo( 1, KMsg::Make(646, bySec).c_str());
						} break;
					case GMSG_TAX_LEVY:
						{
							int nTax;			
							p=ReadPacket( p, "d", &nTax);
							KWindowCollector::MBox( KMsg::Make(728, nTax).c_str(), MB_OK);

							KHyperView* pView = (KHyperView*) KWindowCollector::Find( "management");
							if( pView )	
							{
								pView->OnSetType( 2);
								pView->ProcessPacket( p);
							}
						} break;
					case GMSG_WAR_LORDDECLARE_TIME:
						{
							char* szName;
							BYTE byMin;
							BYTE bySec;
							p=ReadPacket( p, "sbb", &szName, &byMin, &bySec);
							if( byMin > 0)
								KGameSys::SetScreeninfo( 0, KMsg::Make( 1065, szName, byMin).c_str());
							else
								KGameSys::SetScreeninfo( 0, KMsg::Make( 1066, szName, bySec).c_str());
						} break;
					case GMSG_WAR_EXTENDED_TIME:
						{
							KGameSys::SetScreeninfo( 0, KMsg::Get( 1064));
						} break;
					case GMSG_WAR_CHANGELORD:
						{
							char* szName;
							int nCID;
							p=ReadPacket( p, "ds", &nCID, &szName);
							int nCastleIndex = KMacro::FindCastleName( nCID);
							KGameSys::SetScreeninfo( 0, KMsg::Make( 1063, szName, KMsg::Get(nCastleIndex)).c_str());
						} break;
					case GMSG_DISSOLUTION_FAIL:
						{									
							KWindowCollector::MBox( 1077, MB_OK, KWindowCollector::ACTION_DELETECHAR_FAIL);
						} break;
					case GMSG_ERROR:								
						break;
					}
				}
				break;
			case G_CREATE_CONSENT:				// 부 동의 창
				{
					KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildmsgbox");
					if( !pView )
					{
						pView = (KHyperView*) KWindowCollector::Load( "guildmsgbox");
						pView->OnSetType( 3);
					}
					else
						pView->OnSetType( 3);
				}
				break;
			case G_CREATE_CONSENT_COMPLET:		// 부 이름 설정
				{
					KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildmsgbox");
					if( pView )
						pView->OnSetType( 9);					
				}
				break;

			case G_MEMBERINFO:					// 부원 정보					
				p = KGuildSystem::InsertGuildMember( p);
				break;
			case G_ADMININFO:					// 부 정보(군주전용)
				p = KGuildSystem::SetAdminGuildInfo( p);
				break;
			case G_BASICINFO:					// 부 정보(전체)
				p = KGuildSystem::SetBasicGuildInfo( p);
				break;
			case G_VIEW:
				{
					int nIID=0;
					BYTE byGID=0;
					DWORD dwFlag=0;
					char* szName=NULL;
					char* szClassName=NULL;

					p=ReadPacket( p, "dssbd", &nIID, &szClassName, &szName, &byGID, &dwFlag);

					CGameTarget* pTarget = CGame_Character::FindCharacter(nIID);
					if( pTarget)
					{
						if( byGID == 0)
							pTarget->m_dwGID = 0;
						// 보여준다.
						if( strlen(szClassName) > 0 && strlen(szName) > 0)
						{				
							strcpy( pTarget->m_pCharaterGuildName, szName);
							strcpy( pTarget->m_pCharaterGuildClassName, szClassName);
						}	
						else
						{		
							sprintf( pTarget->m_pCharaterGuildName, "");
							sprintf( pTarget->m_pCharaterGuildClassName, "");
						}

						// 깃발 색깔,문장
						pTarget->m_flagMarkIndex = dwFlag & 0xff;
						pTarget->m_flagInnerColorIndex = (dwFlag & 0xf00) >> 8;
						pTarget->m_flagOuterColorIndex = (dwFlag & 0xf000) >> 12;
					}
				} break;
			case G_CONFLUX:
				{
					KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildmsgbox2");
					if( !pView )
					{
						pView = (KHyperView*) KWindowCollector::Load( "guildmsgbox2");
						if( pView)
						{
							pView->OnSetType( 1);
							p=pView->ProcessPacket( p);
						}
					}
					else						
					{							
						pView->OnSetType( 1);
						p=pView->ProcessPacket( p);
					}
				}
				break;
			case G_ALLIANCEANSWER:
				break;
			case G_ALLIANCEINFO:		// 동맹정보
				p = KGuildSystem::InsertAllianceGuild( p);
				break;
			case G_WAR_DECLARE_LIST:
				{
					KHyperView* pView = (KHyperView*) KWindowCollector::Find( "castleinfo");
					if( !pView )
					{
						pView = (KHyperView*) KWindowCollector::Load( "castleinfo");
						if( pView)								
							p=pView->ProcessPacket( p);							
					}
					else						
					{						
						p=pView->ProcessPacket( p);
					}
				} break;
			case G_CASTLEINFO:
				{
					KHyperView* pView = (KHyperView*) KWindowCollector::Find( "management");
					if( pView )						
						p=pView->ProcessPacket( p);	
				} break;
			case G_CHECK_STANDARD:
				{
					KHyperView* pView = (KHyperView*) KWindowCollector::Find( "createflag");
					if( pView )						
						p=pView->ProcessPacket( p);	
				} break;
			}
		}
		break;
	case S2C_CHANGEFACE:
		{
			int nID;
			BYTE byFace, byHair;
			p=ReadPacket( p, "dbb", &nID, &byFace, &byHair);
			CGameTarget* pTarget = CGame_Character::FindCharacter(nID);
			if( pTarget)
			{
				if( pTarget == CGame_Character::m_Master)
				{
					((CGameUser*)pTarget)->m_ClothesItem[ 4] = byFace;
					((CGameUser*)pTarget)->m_ClothesItem[ 5] = byHair;

					for( unsigned int i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
					{						
						CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
						KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, r.wIndex);
						if( !pItemDB)
							continue;

						if( r.IsWearItem() && pItemDB)
						{				
							if( pItemDB->m_nSmallClass == ISC_HELMET)
							{
								pItemDB->WearItem( (CGameUser*)CGame_Character::m_Master, 1);
								break;
							}
						}
					}
				}
				else
				{
					((CGameUser*)pTarget)->m_ClothesItem[ 4] = byFace;
					if( ((CGameUser*)pTarget)->m_ClothesGubun[ 5] <= 0)
						((CGameUser*)pTarget)->m_ClothesItem[ 5] = byHair;
				}

				((CGameUser*)pTarget)->m_byFace = byFace;
				((CGameUser*)pTarget)->m_byHair = byHair;
				((CGameUser*)pTarget)->OnChangedPart();

				if( pTarget == CGame_Character::m_Master)
					KWindowCollector::MBox( 1072, MB_OK);
			}
		}
		break;
	case S2C_ITEMLIST:
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "store2");
			if( pView)
				p=pView->ProcessPacket( p);
		}
		break;
	case S2C_MESSAGEPK:
		{
			BYTE byCode;
			p=ReadPacket( p, "b", &byCode);
			switch( byCode)
			{
			case PKMSG_ONPK:			//당신은 자객 상태가 되었습니다.
				break;
			case PKMSG_ONPKAROUND:		//근처에 누군가가 탈을 사용하고 있습니다.
				KGameSys::AddInfoMessage( KMsg::Get(528), TEXTCOLOR_INFOMSG);
				break;
			case PKMSG_ONPKDIE:			//당신은 자객 상태에서 죽임을 당하였습니다.
				KGameSys::AddInfoMessage( KMsg::Get(531), TEXTCOLOR_INFOMSG);
				break;				
			case PKMSG_PKDIE:			//당신은 자객 XXX에게 죽임을 당하였습니다.
				{
					int nIID;
					p=ReadPacket( p, "d", &nIID);
					CGameTarget* pTarget = CGame_Character::FindCharacter(nIID);
					if( pTarget)							
						KGameSys::AddInfoMessage( KMsg::Make( 530, pTarget->m_pCharaterName).c_str(), TEXTCOLOR_INFOMSG);
				} break;
			case PKMSG_OFFPK:			//당신은 자객 상태를 해제하였습니다.					
				break;
			case PKMSG_ONPKKILL:		//당신은 자객 XXX 를 척살하여 그명성을 남겼습니다. 당신의 공헌은 방에 공고 됩니다.
				{
					int nIID;
					p=ReadPacket( p, "d", &nIID);
					CGameTarget* pTarget = CGame_Character::FindCharacter(nIID);
					if( pTarget)							
						KGameSys::AddInfoMessage( KMsg::Make( 533, pTarget->m_pCharaterName).c_str(), TEXTCOLOR_INFOMSG);
				} break;
			case PKMSG_LIMIT_OFFPKTICK:	// 자객 상태는 선언 후 300초, 혹은 마직막 공격 후 180초 동안 상태변경을 할수 없습니다.	
				KGameSys::AddInfoMessage( KMsg::Get(532), TEXTCOLOR_INFOMSG);
				break;
			case PKMSG_LIMIT_TRADESELF:	// 자객 상태에서는 다른 사람에게 거래를 신청할 수 없습니다. 먼저 자객 상태를 해제해야 합니다. 
				KGameSys::AddInfoMessage( KMsg::Get(534), TEXTCOLOR_INFOMSG);
				break;
			case PKMSG_LIMIT_TRADEOTHER:// 자객 상태의 대상에게는 거래가 불가능합니다.
				KGameSys::AddInfoMessage( KMsg::Get(534), TEXTCOLOR_INFOMSG);
				break;
			case PKMSG_LIMIT_FISH:		// 자객 상태로는 생산 채집의 경제 활동에 참여할 수 없습니다. 먼저 자객 상태를 해제해야 합니다.
				KGameSys::AddInfoMessage( KMsg::Get(535), TEXTCOLOR_INFOMSG);
				break;
			case PKMSG_LIMIT_STALL:		// 자객 상태로는 개인 상점을 이용할 수 없습니다. 먼저 자객 상태를 해제해야 합니다.
				KGameSys::AddInfoMessage( KMsg::Get(536), TEXTCOLOR_INFOMSG);
				break;
			case PKMSG_LIMIT_GUILDINVITE:	// 자객 상태의 대상에게는 부의 가입 권유가 불가능합니다.
				KGameSys::AddInfoMessage( KMsg::Get(538), TEXTCOLOR_INFOMSG);
				break;
			case PKMSG_LIMIT_PARTYSELF:		// 자객 상태에서는 다른사람에게 파티신청이 불가능합니다.
				KGameSys::AddInfoMessage( KMsg::Get(562), TEXTCOLOR_INFOMSG);
				break;
			case PKMSG_LIMIT_PARTYOTHER:	// 자객 상태의 대상에게는 파티신청이 불가능합니다.
				KGameSys::AddInfoMessage( KMsg::Get(563), TEXTCOLOR_INFOMSG);
				break;
			case PKMSG_LIMIT_ONSUICIDE:		// 자객 상태에서는 자결을 할수 없습니다.					
				KGameSys::AddInfoMessage( KMsg::Get(1180), TEXTCOLOR_INFOMSG);
				break;
			case PKMSG_SCANONPKWARNING:		// 1분마다 근처에 자객이 있는지 알려준다.
				g_screenOverlay.Set( PK_DETECTION_ONPK, 5.f, D3DCOLOR_RGBA(255,255,255,255), TYPE_PK);
				break;
			}
		}
		break;

	case S2C_SKILLREDISTRIBUTE:
		{
			BYTE bySkill;
			BYTE byResult; // 0 : 기회의 돌, 1 : 전직의돌

			p = ReadPacket( p, "bb", &bySkill, &byResult);

			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "skill");
			KMacro::CSkill* pSkill = KMacro::FindSkill( bySkill);
			int level = KMainCharInfo::LearnSkillLevel( bySkill);
			if( pSkill) 
			{
				if( pSkill->m_byBasicSkill && byResult == 0)	// 기회의 돌에만 아래의 내용을 수정한다. 
				{
					KMacro::CJobSystem* pJobSys = KMacro::CJobSystem::Find( KMainCharInfo::m_byJob);
					if( pJobSys) {		
						for(KMainCharInfo::t_skillinfo::iterator it = KMainCharInfo::m_vSkillInfo.begin(); it != KMainCharInfo::m_vSkillInfo.end(); ++it) {				
							DWORD dwIndex = pJobSys->GetSkillIndex( (*it).byIndex);
							KMacro::CSkill* pSkillTemp = KMacro::FindSkill( dwIndex);
							if( pSkillTemp)
							{
								if( pSkillTemp->m_nSkillAction == bySkill)
								{
									(*it).byLevel = 1;
									break;
								}
							}
						}
					}

				}
				else
					KMainCharInfo::DeleterSkillInfo( bySkill);

				KGameSys::AddInfoMessage( KMsg::Make( 513, pSkill->m_szName.c_str()).c_str(), TEXTCOLOR_INFOMSG);
			}	
			if( pView )
			{
				pView->UpdateData();
				KGameSys::ValidateQuickslot();
			}
		}
		break;
	case S2C_PKBULLETININFO:
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "pkbulletin");
			if( !pView )
			{
				pView = (KHyperView*) KWindowCollector::Load( "pkbulletin");
				if( pView)
					p=pView->ProcessPacket( p);	
			}
			else
			{
				p=pView->ProcessPacket( p);	
			}
		}
		break;
	case S2C_ANS_NEWPLAYER:
		{
			BYTE byCode;
			p=ReadPacket( p, "b", &byCode);
			switch( byCode)
			{
			case NA_OK:
				KWindowCollector::CloseReservation( "chargen");
				break;
			case NA_ERROR:
				KWindowCollector::MBox( 8, MB_OK);
				break;
			case NA_WRONGCLASS:
				KWindowCollector::MBox( 9, MB_OK);
				break;
			case NA_OVERPLAYERNUM:
				KWindowCollector::MBox( 10, MB_OK);
				break;
			case NA_OCCUPIEDID:
				KWindowCollector::MBox( 11, MB_OK);
				break;
			case NA_WRONGPROPERTY:
				KWindowCollector::MBox( 12, MB_OK);
				break;					 
			case NA_NOTAVAILABLE:
				KWindowCollector::MBox( 332, MB_OK);
				break;

			}
		}
		break;
	case S2C_ANS_COPYPLAYER:
		{
			BYTE byCode;
			p=ReadPacket( p, "b", &byCode);
			switch( byCode)
			{
			case CP_ERROR:
				KWindowCollector::MBox( 564, MB_OK);
				break;	
			case CP_OCCUPIEDNAME:
				KWindowCollector::MBox( 11, MB_OK);
				break;
			case CP_INVALIDSERVER:
				KWindowCollector::MBox( 578, MB_OK);
				break;
			case CP_INVALIDPLAYER:
				KWindowCollector::MBox( 579, MB_OK);
				break;
			case CP_BLOCKEDPLAYER:
				KWindowCollector::MBox( 580, MB_OK);
				break;
			case CP_OVERPLAYERNUM:
				KWindowCollector::MBox( 10, MB_OK);
				break;
			}
		}
		break;
	case S2C_CHATTING:
		{
			char* name = NULL;
			char* input = NULL;

			std::strstream line;
			std::strstream line2;

#ifdef _PARTY_CHATTING

			p = ReadPacket( p, "ss", &name, &input);
			if( strlen( input) < 1)
				return TRUE;

			BOOL bOnPK=FALSE;
			if( name)
			{
				CGameTarget* pTarget = CGame_Character::FindCharacterName(name);
				if( pTarget && (pTarget->m_dwGState & CGS_ONPK) && !(pTarget->m_dwGState & CGS_PKSTATEOPEN))
					bOnPK = TRUE;
			}

			std::string strY = KMsg::Get(841);
			std::string strS = KMsg::Get(843);

			char chType = input[ 0];
			if( chType == '@' ||
				chType == '#' ||
				chType == '$' ||
				chType == '~' ||
				chType == '&' ||
				chType == '*' )
				input++;
			else if( !strncmp( input, strY.c_str(), strlen( strY.c_str())))
			{
				input+=(strlen( strY.c_str())+1);	//외치기 공백+1
				chType = '^';				
			}
			else if( !strncmp( input, strS.c_str(), strlen( strS.c_str())))
			{
				input+=(strlen( strS.c_str())+1);	//전체외치기 공백+1
				chType = '^';				
			}
			else
				chType = '!';

			switch( chType) {

	case '#':
	case '$':
	case '!':
	case '~':
	case '&':
	case '*':	
		{
			std::string strTemp = input;
			if( KSetting::op.m_nFilterOnOff == 0)
				g_cFilter.FilterTest( strTemp);

			if( bOnPK)
			{
				line << "[" << KMsg::Get( 548) << "] " << strTemp.c_str() << std::ends;
				line2 << strTemp.c_str() << std::ends;
			}
			else
				line << "[" << name << "] " << strTemp.c_str() << std::ends;

			KGameSys::AddChattingMessage( chType, line.str(), TEXTCOLOR_GENERAL);
		}
		break;
	case '^':
		{
			std::string strTemp = input;
			if( KSetting::op.m_nFilterOnOff == 0)
				g_cFilter.FilterTest( strTemp);

			line << "[" << name << "] " << strTemp.c_str() << std::ends;

			KGameSys::AddChattingMessage( chType, line.str(), TEXTCOLOR_GENERAL);
		}
		break;
	case '@':
		{
			input += strspn( input, " ");
			char* nameto = input;
			while( 1){
				if( *input == '\0')	
					return TRUE;
				if( *input == ' '){
					*input++ = '\0';
					break;
				}
				input++;
			}

			if( *input == '\0')
				return TRUE;

			std::string strTemp = input;
			if( KSetting::op.m_nFilterOnOff == 0)
				g_cFilter.FilterTest( strTemp);

			if( bOnPK)
				line << "<" << "[" << KMsg::Get( 548) << "]" << "->" << nameto << "> " << strTemp.c_str() << std::ends;						
			else
				line << "<" << name << "->" << nameto << "> " << strTemp.c_str() << std::ends;

			KGameSys::AddChattingMessage( chType, line.str(), TEXTCOLOR_BLUE);

			if( strcmp( name, KMainCharInfo::m_szName.c_str()) != 0)
				KUserHelper::AddHistroy( name);
			else
				KUserHelper::AddHistroy( nameto);
		}
		break;
			}

			if( name && chType == '!') {
				CGameTarget* pTarget = CGame_Character::FindCharacterName(name);
				if ( pTarget && pTarget->m_byKind == CK_PLAYER )
				{
					if( bOnPK)
						pTarget->SetTip( line2.str(), RGB(255,255,255), 1000 * 10);
					else
						pTarget->SetTip( line.str(), RGB(255,255,255), 1000 * 10);
				}				
			}
#else
			p = ReadPacket( p, "b", &byType);

			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "chatting");
			if( pView && pView->m_pRoot)
			{
				HyperElement::CList* pList = ( HyperElement::CList*) pView->m_pRoot->FindElement( "messages");
				if( pList) {
					switch( byType) {
			case CHAT_COMMON:
				{
					p = ReadPacket( p, "ss", &name, &input);
					line << "[" << name << "] " << input << std::ends;
					pList->AddString( line.str(), TEXTCOLOR_GENERAL);
				}
				break;
			case CHAT_WHISPER:
				{
					char* nameto = NULL;
					p = ReadPacket( p, "sss", &name, &nameto, &input);
					line << "<" << name << "->" << nameto << "> " << input << std::ends;
					pList->AddString( line.str(), TEXTCOLOR_BLUE);

					if( strcmp( name, KMainCharInfo::m_szName.c_str()) != 0)
						KUserHelper::AddHistroy( name);
					else
						KUserHelper::AddHistroy( nameto);
				}
				break;
					}

					pList->OnVScroll( SB_BOTTOM);
				}
			}

			if( name && byType == CHAT_COMMON) {
				//for( CGameTarget* pTarget = CGame_Character::m_First; pTarget; pTarget = pTarget->Next) {
				//	if( pTarget->m_byKind == CK_PLAYER && strcmp( pTarget->m_pCharaterName, name) == 0) {
				//		pTarget->SetTip( line.str(), 1000 * 10);
				//	}
				//}
				CGameTarget* pTarget = CGame_Character::FindCharacterName(name);
				if ( pTarget && pTarget->m_byKind == CK_PLAYER )
					pTarget->SetTip( line.str(), 1000 * 10);
			}

#endif
		}
		break;

	case S2C_REMOVEMONSTER:
	case S2C_REMOVEPLAYER:
	case S2C_REMOVENPC:
		{
			int nPID;
			p=ReadPacket( p, "d", &nPID);

			ASSERT( !CGame_Character::m_Master || CGame_Character::m_Master->m_CharaterID != nPID);

			//pM_User.DeleteUser( nPID);
			//TRACE("DeleteCharacter ID(%d), time(%8.3f)\n", nPID, g_fCurrentTime);

			CGameTarget* pTarget = CGame_Character::FindCharacter( nPID);

			if( pTarget)
			{
				pTarget->DeleteSetTip();
				pTarget->DeleteSetTipEX();
				pTarget->SetWeaponItemInfo(0);
				if(packet->nType ==  S2C_REMOVEPLAYER)
					pTarget->SetDefenscItemInfo(0);
				pTarget->m_dwGState = 0;
			}

			CGame_Character::DeleteCharacter(nPID);
		}
		break;
	case S2C_MOVEMONSTER_ON:
	case S2C_MOVEMONSTER_END:
		{
			int nPID;
			char dx, dy, state;
			p = ReadPacket( p, "dbbb", &nPID, &dx, &dy, &state);

			CGameMonster *pMonster = (CGameMonster *)CGame_Character::FindCharacter(nPID);
			if( pMonster && pMonster->m_byKind == CK_MONSTER)
			{
				pMonster->m_vServerPt[0] += dx;
				pMonster->m_vServerPt[2] += dy;
				pMonster->m_vServerPt[1] = 0;
				D3DXVECTOR3 v = D3DXVECTOR3(ToClient(pMonster->m_vServerPt[0], XSystem::m_originPatchX), 
                                            0,
					                        ToClient(pMonster->m_vServerPt[2], XSystem::m_originPatchY));

				//v.y = XEngine::GetFloor( v.x, v.z);
				pMonster->m_byEnd = ( packet->nType == S2C_MOVEMONSTER_END) ;
				pMonster->SetMove(v, state);

				//float fMove = sqrtf( (float)dx*dx + dy*dy );
				//TRACE("MoveCharacter %d -> ID(%d), Move(%3.1f), time(%8.3f)\n", pMonster->m_nCodeNo, pMonster->m_CharaterID, fMove, g_fCurrentTime);
				//TRACE("Error %s -> ID(%d), ServerPt(%d,%d), XZ(%d,%d)\n", (pMonster->m_byEnd?"S2C_MOVEMONSTER_END":"S2C_MOVEMONSTER_ON"), pMonster->m_CharaterID, pMonster->m_vServerPt[0], pMonster->m_vServerPt[2], dx, dy);

#if (0) // define(_DEBUG) 
				int  nX, nZ;
				p=ReadPacket( p, "dd", &nX, &nZ);
				if (pMonster->m_vServerPt[0] != nX || pMonster->m_vServerPt[2] != nZ )
				{
					TRACE("Error %s -> ID(%d), ServerPt(%d,%d), XZ(%d,%d) time(%8.3f)\n", (pMonster->m_byEnd?"S2C_MOVEMONSTER_END":"S2C_MOVEMONSTER_ON"), pMonster->m_CharaterID, pMonster->m_vServerPt[0], pMonster->m_vServerPt[2], nX, nZ, g_fCurrentTime);
					ASSERT(0);
				}
				if ( CGame_Character::m_DebugID == pMonster->m_CharaterID )
				{
					float mMove = sqrtf( (float)dx*dx + dy*dy );
					//TRACE("MoveCharacter %s -> ID(%d), Move(%3.1f), time(%8.3f)\n", (pMonster->m_byEnd?"S2C_MOVEMONSTER_END":"S2C_MOVEMONSTER_ON"), pMonster->m_CharaterID, mMove, g_fCurrentTime);
				}
#endif

			}
#ifdef _DEBUG
			//else if (CGame_Character::m_First && CGame_Character::m_First->Next)
			else if ( CGame_Character::m_TargetInfoMap.size() > 1 )
			{
				TRACE("Error S2C_MOVEMONSTER ID(%d), time(%8.3f)\n", nPID, g_fCurrentTime);
				//ASSERT(pTarget);
			}
#endif
		} 
		break;
	case S2C_SIEGEGUNCONTROL:
		{
			//#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06
			int nPID, nX, nY;
			BYTE byState, byLeftAndRigth;
			WORD wDir, wLookDir;

			char* m_szUserName = NULL; 
			CGameTarget* pCannon = NULL;

			p = ReadPacket(p, "b", &byState);

			switch(byState)
			{
			case 0:  //대포 탑승 (대포를 타고 있는 개인에게만 패킷이 온다.)
				p = ReadPacket(p, "dwws", &nPID, &wDir, &wLookDir, &m_szUserName);		// sea 2006-02-07  추가 

				if(CGame_Character::m_Master)
				{
					if(CGame_Character::m_Master->m_n64MState & CMS_HIDE_CANNON)
					{
						pCannon = CGame_Character::FindCharacter(nPID);

						if(pCannon)
						{
							CGame_Character::m_nCannonID = nPID; //대포 몬스터 인덱스

							if( strlen( m_szUserName) > 0)
								strcpy( pCannon->m_pCharaterGuildClassName, m_szUserName);		// sea 2006-02-07 빈공간 활용을 위해서 길드 네임에 넣어주기 

							KGameSys::m_fCannonFirstRotate = CGame_Character::CalcRotateYawDir( wDir);
							KGameSys::m_fCannonTransperRotate = CGame_Character::CalcRotateYawDir( wLookDir);

							HCURSOR hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));

							XSystem::m_fYaw = KGameSys::m_fCannonFirstRotate;  //21 * D3DX_PI / 180.f;
							XSystem::m_fPitch = -17 * D3DX_PI / 180.f;
							XSystem::m_fZoom = CANNON_ZOOM;
							XSystem::SetCenter(pCannon->m_vPosi);  // 여기서 대포몬스터 위치로 카메라 셋팅해준다.
							KCamera::SetCameraState( KCamera::CAMERA_CANNON);

							XSystem::m_dwFlags |= XSystem::RESET_RENDER | XSystem::SET_TERRAIN;

							//						XSystem::WaitLoading();

							SetCursor(hCursor);

							char buf[MAX_PATH];
							sprintf(buf, "cannonbutton");
							if(!KWindowCollector::Find(buf))
							{
								KWindowCollector::Load(buf, FALSE);
							}

							pCannon->m_Rotate = KGameSys::m_fCannonTransperRotate;
							pCannon->m_fLastRotate = KGameSys::m_fCannonTransperRotate;
							pCannon->ModelPosition();

							//#ifdef DEF_CANNON_ANGLE_KENSHIN_2006_01_24 // 대포 시스템
							CGame_Character::CalcCannonAngle(KGameSys::m_fCannonFirstRotate, &KGameSys::m_LineVert[0].vp, &KGameSys::m_LineVert[1].vp);
							m_LineVert[0].vp += pCannon->m_vPosi;
							m_LineVert[1].vp += pCannon->m_vPosi;
							//#endif
						}
						else
						{
							CGame_Character::m_nCannonID = -1;
							//대포상태의 본 캐릭터가 CMS_HIDE_CANNON 상태가 아닐 경우 처리 하자(필요할 경우)
						}
					}
					//예외 처리 부분( 히든_캐논 상태보다 캐논 인덱스 패킷이 먼저 왔을 경우의 처리
					else if(!(CGame_Character::m_Master->m_n64MState & CMS_HIDE_CANNON))
					{
						CGame_Character::m_Master->m_n64MState |= CMS_HIDE_CANNON;
						if(KMainCharInfo::m_n64MState & CMS_HIDE_CANNON)
						{
							KMainCharInfo::m_n64MState &= ~CMS_HIDE_CANNON;
						}

						char buf[MAX_PATH];
						sprintf(buf, "cannonbutton");

						if(KWindowCollector::Find(buf))
						{
							KWindowCollector::CloseReservation( buf);
						}
					}

				}
				break;
			case 1:  //대포 하차 (대포를 타고 있는 개인에게만 패킷이 온다.)
				{
					p = ReadPacket(p, "d", &nPID);

					if(CGame_Character::m_Master)
					{
						if(nPID == CGame_Character::m_nCannonID && nPID != -1)
						{
							CGame_Character::m_nCannonID = -1;

							//예외 처리 부분( 히든_캐논 상태의 패킷이 늦게 왔을 경우의 처리
							//void SubState( DWORD *dwEvent, DWORD dwState) { *dwEvent &= ~dwState; }
							if(CGame_Character::m_Master->m_n64MState & CMS_HIDE_CANNON)
							{
								CGame_Character::m_Master->m_n64MState &= ~CMS_HIDE_CANNON;
							}

							if( CGame_Character::m_Master->m_dwGState & CGS_INVINCIBLE )
							{
								CGame_Character::m_Master->m_dwGState &= ~CGS_INVINCIBLE;
							}

							char buf[MAX_PATH];
							sprintf(buf, "cannonbutton");

							if(KWindowCollector::Find(buf))
							{
								KWindowCollector::CloseReservation( buf);
							}

							KGameSys::m_bMoveLockCannon = FALSE;
							KGameSys::m_bCannonReady = FALSE;

							KGameSys::m_byCannonRtating = 0;

							m_fCannonFirstRotate = 0.0f;
							m_fCannonTransperRotate = 0.0f;
							m_bCannonRangeCheck = FALSE;

							KCamera::SetCameraState( KCamera::CAMERA_FOLLOW_PLAYER);
						}
					}
				}
				break;
			case 2:  //대포 회전중 오는 패킷 (모든 유저가 받은 패킷)
				{
					p = ReadPacket(p, "dddb", &nPID, &nX, &nY, &byLeftAndRigth);

					//					float fCannonX = ToServer(nX, XSystem::m_originPatchX) >> 5;
					//					float fCannonZ = ToServer(nY, XSystem::m_originPatchY) >> 5;

					float fCannonX1 = ToClient(nX, XSystem::m_originPatchX);
					float fCannonZ1 = ToClient(nY, XSystem::m_originPatchY);

					float fHeigth = 0.0f;  //XEngine::GetFloor(fCannonX, fCannonZ);
					D3DXVECTOR3 vPos(fCannonX1, fHeigth, fCannonZ1);

					CGameTarget* pTarget = NULL;
					pTarget = CGame_Character::FindCharacter(nPID);
					if(!pTarget)
					{
						break;
					}

					if(CGame_Character::m_Master)
					{
						float fLastR = CGame_Character::CalcRotateYaw(vPos, pTarget->m_vPosi);

						if(CGame_Character::m_nCannonID != nPID)
						{
							if( pTarget && pTarget->m_byKind == CK_MONSTER)
							{
								vPos.y = pTarget->m_vPosi.y;
								float fLastRotate = CGame_Character::CalcRotateYaw(vPos, pTarget->m_vPosi);

								pTarget->m_byRotateGubun = byLeftAndRigth + 1;
								pTarget->m_fLastRotate = fLastRotate;

								//pTarget->ModelPosition();
							}
						}
						pTarget->m_byRotateGubun = byLeftAndRigth + 1;
						pTarget->m_fLastRotate = fLastR;
						pTarget->ModelPosition();

					}
				}
				break;
			case 3:
				{
					p = ReadPacket(p, "ddd", &nPID, &nX, &nY);

					float fCannonX1 = ToClient(nX, XSystem::m_originPatchX);
					float fCannonZ1 = ToClient(nY, XSystem::m_originPatchY);

					float fHeigth = 0.0f;  //XEngine::GetFloor(fCannonX, fCannonZ);
					D3DXVECTOR3 vPos(fCannonX1, fHeigth, fCannonZ1);

					CGameTarget* pTarget = CGame_Character::FindCharacter(nPID);

					if( pTarget && pTarget->m_byKind == CK_MONSTER)
					{
						vPos.y = pTarget->m_vPosi.y;
						float fLastR = CGame_Character::CalcRotateYaw(vPos, pTarget->m_vPosi);
						//float fCharRotate = CGame_Character::CalcRotateYawDir(wDir);

						pTarget->m_byRotateGubun = 0;
						pTarget->m_fLastRotate = fLastR;
						pTarget->m_Rotate = fLastR;
						pTarget->ModelPosition();

					}
				}
				break;
			case 4:
				break;
			case 5:	// sea 2006 - 02 - 07  공성병기 공격후 원래 상태로 돌리기 
				{
					if(CGame_Character::m_nCannonID != -1)
					{
						CGame_Character::m_nCannonID = -1;
					}


					//예외 처리 부분( 히든_캐논 상태의 패킷이 늦게 왔을 경우의 처리
					//void SubState( DWORD *dwEvent, DWORD dwState) { *dwEvent &= ~dwState; }
					if(CGame_Character::m_Master->m_n64MState & CMS_HIDE_CANNON)
					{
						CGame_Character::m_Master->m_n64MState &= ~CMS_HIDE_CANNON;
					}

					if( CGame_Character::m_Master->m_dwGState & CGS_INVINCIBLE )
					{
						CGame_Character::m_Master->m_dwGState &= ~CGS_INVINCIBLE;
					}

					char buf[MAX_PATH];
					sprintf(buf, "cannonbutton");

					if(KWindowCollector::Find(buf))
					{
						KWindowCollector::CloseReservation( buf);
					}

					KGameSys::m_bMoveLockCannon = FALSE;
					KGameSys::m_bCannonReady = FALSE;

					KGameSys::m_byCannonRtating = 0;

					m_fCannonFirstRotate = 0.0f;
					m_fCannonTransperRotate = 0.0f;
					m_bCannonRangeCheck = FALSE;

					KCamera::SetCameraState( KCamera::CAMERA_FOLLOW_PLAYER);
				}
				break;
			case 6:
				{	// 공성 병기 탑승자 이름을 보여주기 위해서 
					p = ReadPacket(p, "ds", &nPID, &m_szUserName);		// sea 2006-02-07  추가 
					pCannon = CGame_Character::FindCharacter(nPID);

					if(pCannon)
					{
						if( strlen( m_szUserName) > 0)
							strcpy( pCannon->m_pCharaterGuildClassName, m_szUserName);		// sea 2006-02-07 빈공간 활용을 위해서 길드 네임에 넣어주기 
					}
				}
				break;

			default:
				break;
			}
			//#endif
		}
		break;
	case S2C_MOVEPLAYER_ON:
	case S2C_MOVEPLAYER_END:
	case S2C_MOVEDASHPLAYER_ON:
	case S2C_MOVEDASHPLAYER_END:
		{
			int nPID;
			char dx, dy, dz;
			WORD wSpeed=0;

			p = ReadPacket(p, "dbbb", &nPID, &dx, &dy, &dz);

			CGameUser *pUser = (CGameUser *)CGame_Character::FindCharacter(nPID);

			if( pUser && packet->nType == S2C_MOVEDASHPLAYER_END)
			{
				if( dx != 0 || dy != 0 || dz != 0)
				{
					pUser->m_vServerPt[ 0] += dx;
					pUser->m_vServerPt[ 2] += dy;

					pUser->m_vPosi.x = ToClient(pUser->m_vServerPt[0], XSystem::m_originPatchX);
					pUser->m_vPosi.z = ToClient(pUser->m_vServerPt[2], XSystem::m_originPatchY);

					pUser->m_vServerPt[ 1] = ToServerY(XEngine::GetFloor(pUser->m_vPosi.x, pUser->m_vPosi.z));
					pUser->m_vPosi.y = ToClientY(pUser->m_vServerPt[ 1]);

					pUser->m_vMove=pUser->m_vPosi;
					pUser->ModelPosition();					
				}
				if (CGame_Character::m_Master->m_CharaterID == nPID)
				{
					XSystem::SetCenter(pUser->m_vPosi);
					// 특정 기술은 사용중일때 이동할 수 없다.(여기서 풀어주자)
					CGame_Character::m_bReturnSkill_DontMove = FALSE;					
				}
				break;
			}

			if (pUser)
			{
				pUser->m_vServerPt[ 0] += dx;
				pUser->m_vServerPt[ 1] += dz;
				pUser->m_vServerPt[ 2] += dy;

				D3DXVECTOR3 v = ToClientV( pUser->m_vServerPt, XSystem::m_originPatchX, XSystem::m_originPatchY);

				pUser->m_byEnd = ( packet->nType == S2C_MOVEPLAYER_END);

				if( dx != 0 || dy != 0 || dz != 0)
					pUser->SetMove( v);				

				// 대쉬 기술을 사용중인 플레이어가 이동하면 대쉬를 끝낸다.
				if( pUser->m_byEnd != 1 && pUser->Chk_DashSkillCast() == 2)
					pUser->End_DashSkill();
			}
		} 
		break;
	case S2C_ANS_START: // 날씨등...
		{
			p=ReadPacket( p, "b", &KGameSys::m_byPCBang);
			if( KGameSys::m_byPCBang == 1)
				KGameSys::InsertBuff(0, 0, 0, 0, 0, 4);

			KWindowCollector::CloseReservation( "loading");
		}
		break;

	case S2C_ANS_LOAD:
		{
			WRITELOG("ANSLOAD ENTER\n");
			KMailSystem::ResetMailSession(KMainCharInfo::m_nPID);

			WORD wTime;
			int x, z;
			p = ReadPacket(p, "wdd", &wTime, &x, &z);

			KSunLight::SetTime(wTime);

			DestroyCreatures();

			//KWindowCollector::Load("loading");

			int nPatchX = ((int)x / (MAP_SIZE * CELL_SIZE));
			int nPatchZ = ((int)z / (MAP_SIZE * CELL_SIZE));

			KMacro::MapInfo *mapInfo = KMacro::FindMapInfo(nPatchX, nPatchZ);	

			if (!mapInfo)
			{
				assert(0);
				KWindowCollector::CloseAll();		
				KWindowCollector::Load( "login");
				break;
			}

			if (mapInfo->index == 0)
			{
				if (MMap::IsLoaded())
					MMap::Unload();

				if (!Terrain::IsLoaded())
					Terrain::LoadMap("DATA\\MAPS\\n");
			}
			else
			{
				Terrain::UnloadMap();
				MMap::Load(va("Map\\%s", mapInfo->mapname.c_str()), mapInfo->org.x, mapInfo->org.y);
			}



			XSystem::m_originPatchX = mapInfo->orgPatch.x;
			XSystem::m_originPatchY = mapInfo->orgPatch.y;

			float fx = ToClient(x, XSystem::m_originPatchX);
			float fz = ToClient(z, XSystem::m_originPatchY);

			XSystem::SetCenter(D3DXVECTOR3(fx, WATER_POS_Y, fz));
			XSystem::WaitLoading();

			int nHeight = ToServerY(XEngine::GetFloor(fx, fz));

			// 서버에 높이값 보내주기        
            KSocket::WritePacketAutoCrc(C2S_START, "bd", 1, nHeight);
			// 미니맵 셋팅
			KMiniMapSystem::SetMiniMapInfo( mapInfo->mapname.c_str());

			KWorldEffectSystem::ChkStateKey( 0, 0);

			WRITELOG("ANSLOAD LEAVE\n");
		}
		break;
	case S2C_REQGUID:	// GUID 체크요청 메세지	"m" // 06/9/27 HS Update 테스트 : 더이상 GUID요청하지 않는다.
		{
		}
		break;
	case S2C_REQCRC:    // CRC 체크요청 메세지	"m"
		{
		}
		break;

	case S2C_PLAYERINFO:
		{
			BYTE byAuth;
			int nExpTime;			
			p=ReadPacket( p, "bd", &byAuth, &nExpTime);

			WRITELOG( "GET PLAYERINFO\n");

			KMailSystem::ResetMailSession();
			KWindowCollector::CloseAll();
			KWindowCollector::ProcessDestroy();
			DestroyCreatures();
			p=CharSelSystem::ProcessPacket( p); // DEF_THIEF_DIOB_081002

			KMainCharInfo::m_bReStart = FALSE;
		}
		break;

	case S2C_DELPLAYERINFO:
		{
			p = CharDelSystem::ProcessPacket(p);
			KHyperView *hv = (KHyperView *)KWindowCollector::Find("charsel_delete");
			if (hv)
				hv->UpdateData();

		}
		break;
	case S2C_RESTOREPLAYER:
		{
			BYTE bySuccess;

			ReadPacket( p, "b", &bySuccess);

			switch (bySuccess)
			{
			case 0:	// 성공 
				break;
			case 1:	// 실패 (캐릭 빈 자리가 없음)
				KWindowCollector::MBox( 1183, MB_OK);
				break;
			case 2:	// 실패 (완전히 삭제된 캐릭)
			case 3:	// 실패 (문제 발생, 담당자 문의)
				KWindowCollector::MBox( 1184, MB_OK);
				break;				
			default:
				ASSERT(0);
				break;
			}			
		}
		break;
		// sea 2006-01-09----------------------------------------------------------------------------------
		// 공성포 추가
	case S2C_SIEGEGUNSET:
		{		// 공성병기 (대포) sea 20060106
			BYTE bySequence, byTime;


			__int64 dwGState;		

			DWORD dwFlagItem=0;
			char buf[ MAX_PATH];
			int nID, nHtml;
			p = ReadPacket( p, "b", &bySequence);
			switch(bySequence)
			{
			case 0:		// 스크립트 선택
				{
					p = ReadPacket( p, "Id", &dwGState, &nHtml);		// 상태, 스크립트 번호 받기 								

					//					p = ReadPacket( p, "d", &dwGState);		// 상태, 스크립트 번호 받기 								
					//					p = ReadPacket( p, "d", &nHtml);		// 상태, 스크립트 번호 받기 								

					if( dwGState & NGS_SIEGEGUNSET )	// 이게 true 이미 설치 되었음 
					{	// 조종	스크립트 
						sprintf( buf, "s%06d", nHtml+1);
					}
					else 
					{	// 설치 스크립트
						sprintf( buf, "s%06d", nHtml);
					}
					if ( !KWindowCollector::Find(buf) )
						KWindowCollector::Load( buf, TRUE);
				}
				break;
			case 1:			// 설치 프로그래스 바 띄우기 	
				{
					p = ReadPacket( p, "b", &byTime);
					KGameSys::BeginProductionbar( KGameSys::SIEGEGUN, byTime);
					KGameSys::AddInfoMessage( KMsg::Get( 1204), TEXTCOLOR_BLUE);

				}
				break;
			case 2:			// 설치 프로그래스 종료 공성병기 등장및 NPC 에 깃발꼽기 
				{
					p = ReadPacket( p, "dId", &nID, &dwGState, &dwFlagItem);


					KGameSys::EndProductionbar();		
					KGameSys::AddInfoMessage( KMsg::Get( 1205), TEXTCOLOR_BLUE);						

					CGameTarget* pTarget = NULL;
					pTarget = CGame_Character::FindCharacter(nID);

					if( pTarget)
					{
						if ( pTarget->m_byKind == CK_NPC && pTarget->m_pKMacroCode->codeno == 29)
						{						
							if ((pTarget->m_dwGState & NGS_SIEGEGUNSET) && !(pTarget->m_dwGStateOld & NGS_SIEGEGUNSET))
							{								
								pTarget->m_flagMarkIndex = dwFlagItem & 0xff;
								pTarget->m_flagInnerColorIndex = (dwFlagItem & 0xf00) >> 8;
								pTarget->m_flagOuterColorIndex = (dwFlagItem & 0xf000) >> 12;
								pTarget->ModelChange(5);	// 깃발 올림 	( 설정을 ModelChange 에서 하므로... // sea 2006-01-19)
							}
							else								
								pTarget->ModelChange(0);
						}
					}					
				}
				break;
			case 3:			// 해체 
				{
					p = ReadPacket( p, "b", &byTime);
					KGameSys::BeginProductionbar( KGameSys::REMOVE_SIEGEGUN, byTime);
					KGameSys::AddInfoMessage( KMsg::Get( 1206), TEXTCOLOR_BLUE);

				}
				break;
			case 4:			// 해체 프로그래스 종료 공성병기 등장및 NPC 에 깃발빼기 
				{
					p = ReadPacket( p, "dI", &nID, &dwGState);


					KGameSys::EndProductionbar();					
					KSiegeGunSystem::Set_UseSiegeGun( -1);			
					KGameSys::AddInfoMessage( KMsg::Get( 1207), TEXTCOLOR_BLUE);

					CGameTarget* pTarget = NULL;
					pTarget = CGame_Character::FindCharacter(nID);

					if( pTarget)
					{
						if ( pTarget->m_byKind == CK_NPC && pTarget->m_pKMacroCode->codeno == 29)
						{							
							if(!(pTarget->m_dwGState & NGS_SIEGEGUNSET) && (pTarget->m_dwGStateOld & NGS_SIEGEGUNSET))
							{
								pTarget->ModelChange(6);	// 깃발 내림 
								pTarget->m_bFlagDraw = FALSE;
							}
							else
								pTarget->ModelChange(0);
						}
					}
				}

				break;
			}

		}
		break;
    //
    // 몬스터 생성 패킷타입
    // ------------------------------------------------------------
    // 몇몇 스킬 이펙트가 이곳으로 온다!!! 삽질 주의(얼음, 번개, 화염 ..)
    // ------------------------------------------------------------
	case  S2C_CREATEMONSTER:
		{
			int nPID, nX, nY;
			WORD wDir;
			int nGID=0;			// sea 2006-02-07 공성병기의 적군 아군을 표시하기위해서 추가
			int nHp, nHpMax;
			__int64 dwGState;
			WORD  wCodeNo;
			BYTE  byRace=0;
			char* szGuildName=NULL;
			char* szUserName=NULL;	// sea 2006-02-07 공성병기의 적군 아군을 표시하기위해서 추가
			__int64 n64MState;
			__int64 n64MStateEX = 0;
			__int64 n64GStateEX = 0;


			// -------------- 3차 스킬 들어가기 전 버전 -------------- //
			p = ReadPacket( p,
				"wdddwddIIsbds",
				&wCodeNo,
				&nPID,
				&nX,
				&nY,
				&wDir,
				&nHp,
				&nHpMax,
				&dwGState,
				&n64MState,
				&szGuildName,
				&byRace, 
				&nGID, 
				&szUserName
				);


            // 서버 좌표로 부터 현재 패치를 얻어낸다.
			int nPatchX = ((int)nX / (MAP_SIZE * CELL_SIZE));
			int nPatchZ = ((int)nY / (MAP_SIZE * CELL_SIZE));


// 화염 폭풍, 얼음 폭풍, 번개 폭풍

            // 몬스터가 존재하는 곳의 맵 정보를 읽어온다.
			KMacro::MapInfo *monsterMapInfo;

			if (!(monsterMapInfo = KMacro::FindMapInfo(nPatchX, nPatchZ)))
			{
				break;
			}

            // 마스터가 존재할 때 해당 패치를 구한 후 몬스터 와 패치가 다르면 생성 하지 않는다.
			if (CGame_Character::m_Master)
			{
				nPatchX = ((int)CGame_Character::m_Master->m_vServerPt[0] / (MAP_SIZE * CELL_SIZE));
				nPatchZ = ((int)CGame_Character::m_Master->m_vServerPt[2] / (MAP_SIZE * CELL_SIZE));

				KMacro::MapInfo *mapInfo;
				mapInfo = KMacro::FindMapInfo(nPatchX, nPatchZ);
				if (!mapInfo)
					break;

				if (mapInfo->orgPatch.x != monsterMapInfo->orgPatch.x || mapInfo->orgPatch.y != monsterMapInfo->orgPatch.y)
					break;
			}

#ifdef _DEBUG
			if( !CGame_Character::m_Master || CGame_Character::m_Master->m_CharaterID != nPID)
				ASSERT( !CGame_Character::FindCharacter(nPID));
#endif

#ifdef _SDW_DEBUG
			if( KSetting::m_nMonsterCodeChangeSrc == wCodeNo)
				wCodeNo = KSetting::m_nMonsterCodeChangeDest;
#endif
            // 종족 바이트의 상위 4비트로 모션을 구한다?
			BYTE byAdventMotion = ( byRace & 0x80);

            // 하위 4비트로 종족을 구한다.
			byRace = ( byRace & 0x0f);

            // 몬스터 생성 정보 삽입
			MONSTERDESC desc;

			desc.byKind = CK_MONSTER;
			//desc.fPosX = ToClient( nX);
			//desc.fPosZ = ToClient( nY);
			//desc.fPosY = Terrain::GetHeight( desc.fPosX, desc.fPosZ);
			desc.nPID = nPID;
			desc.nCodeNo= wCodeNo;
			desc.dwGState= dwGState;
			desc.n64MState= n64MState;			




			// 위치 계산
			D3DXVECTOR3 vPos(ToClient( nX, XSystem::m_originPatchX),WATER_POS_Y, ToClient( nY, XSystem::m_originPatchY)); //diob=맵좌표

            // 몬스터 새성
			CGameTarget* pTarget = CGame_Character::CreateMonster(&desc, vPos);


			// 타켓이 존재하고 타켓이 몬스터 일때
			if( pTarget && pTarget->m_byKind == CK_MONSTER)
			{
                // 방향과 체력 기타 기본적인 설정을 한다.
				pTarget->m_Rotate = CGame_Character::CalcRotateYawDir( wDir);
				pTarget->ModelPosition_Init();

				pTarget->m_nCurHP = nHp;
				pTarget->m_nMaxHP = nHpMax;
				((CGameMonster*)pTarget)->m_nCodeNo = wCodeNo;
				((CGameMonster*)pTarget)->m_byRace = byRace;

				if( strlen( szGuildName) > 0)
					strcpy( pTarget->m_pCharaterGuildName, szGuildName);

				// sea 2006-02-07 추가분 
				if( nGID != NULL)
					pTarget->m_dwGID = nGID;

				if( strlen( szUserName) > 0)
					strcpy( pTarget->m_pCharaterGuildClassName, szUserName);		// 빈공간 활용을 위해서 길드 네임에 넣어주기 

				if( byAdventMotion)
					((CGameMonster*)pTarget)->m_bAdventMotion = TRUE;

				pTarget->OnChangeGState();
			}

            // 몬스터 이름 체크?
			KDebugingSystem::ChkShowMonsterName( pTarget);

			//TRACE( "[INFO] Create Monster (%d)\n", nPID);			
		}
		break;
	case S2C_MOVEBEFORE:
		{
			int nPID, nX, nY, nZ;
			WORD wDir;

			p=ReadPacket( p,
				"ddddw",
				&nPID,
				&nX,
				&nY,
				&nZ,
				&wDir);

#ifdef _DEBUG
			if( !CGame_Character::m_Master || CGame_Character::m_Master->m_CharaterID != nPID)
				ASSERT( CGame_Character::FindCharacter(nPID));
#endif

			CGameUser* pUser = CGame_Character::m_Master;
			ASSERT( pUser);
			if( pUser)
			{
				pUser->m_vServerPt[ 0] = nX;
				pUser->m_vServerPt[ 1] = nZ;
				pUser->m_vServerPt[ 2] = nY;

				pUser->m_vPosi = ToClientV( pUser->m_vServerPt, XSystem::m_originPatchX, XSystem::m_originPatchY);

				pUser->m_Rotate = CGame_Character::CalcRotateYawDir( wDir);
				pUser->ModelPosition();

				// 특정 기술은 사용중일때 이동할 수 없다.(여기서 풀어주자)
				if (CGame_Character::m_Master->m_CharaterID == nPID)
					CGame_Character::m_bReturnSkill_DontMove = FALSE;


			}
		}
		break;

	case S2C_ANS_LOGIN:
		{
			BYTE byAns;
			p=ReadPacket( p, "b", &byAns);

			WRITELOG( "LoginAns %d\n", (int) byAns);

			if( byAns == LA_ERROR)
				KWindowCollector::MBox( 13, MB_OK, KWindowCollector::ACTION_RELOGIN);
			else if( byAns == LA_WRONGID)
				KWindowCollector::MBox( 14, MB_OK, KWindowCollector::ACTION_RELOGIN);
			else if( byAns == LA_WRONGPWD)
				KWindowCollector::MBox( 15, MB_OK, KWindowCollector::ACTION_RELOGIN);
			else if( byAns == LA_SAMEUSER || byAns == LA_LOGINLATER)
				KWindowCollector::MBox( 16, MB_OK, KWindowCollector::ACTION_RELOGIN);
			else if( byAns == LA_BLOCKED)
				KWindowCollector::MBox( 17, MB_OK, KWindowCollector::ACTION_RELOGIN);
			else if( byAns == LA_EXPIRED)
				KWindowCollector::MBox( 18, MB_OK, KWindowCollector::ACTION_RELOGIN);
			else if( byAns == LA_AGELIMITED)
				KWindowCollector::MBox( 184, MB_OK, KWindowCollector::ACTION_SELSERVER);
			else if( byAns == LA_AGELIMITED2)
				KWindowCollector::MBox( 1488, MB_OK, KWindowCollector::ACTION_SELSERVER);
			else if( byAns == LA_NOTPERMITTED)
				KWindowCollector::MBox( 191, MB_OK, KWindowCollector::ACTION_SELSERVER);
			else
				KWindowCollector::MBox( 164, MB_OK, KWindowCollector::ACTION_RELOGIN);
		}
		break;
	case S2C_HACKSHEILDCRC:
		{
		}
		break;

	case S2C_CODE:
		{
			DWORD dwProtocolVersion;
			BYTE byCode;
			BYTE byAge;
			BYTE byCountry;
			DWORD nTimeStamp;
			int nTimeStart;

			unsigned int unPacketCrc = 0;


			p=ReadPacket( p, 
				"dbddddbbb",
				&dwProtocolVersion,
				&byCode, 
				&nTimeStamp,
				&nTimeStart,
				&KGameSys::m_dwSystem,
				&KGameSys::m_dwEvent,
				&KMainCharInfo::m_byServerID,
				&byAge,
				&byCountry
				);

			KGameSys::m_nAge = byAge;

			KGameSys::m_byCountry = byCountry;		// 서버로 부터 국가를 받는 곳 

			g_chEncodeNum = g_chDecodeNum = byCode;	//	코드표 번호 저장.
			KMainCharInfo::m_bLoginEnable = true;			


			BOOL bClose = FALSE;
			switch( byCountry)
			{
			case 0:	// 한글
				{
					if( KGameSys::m_nACP != 949)
						bClose = TRUE;
				} break;
			case 1:	// 중문
				{
					if( KGameSys::m_nACP == 936 || KGameSys::m_nACP == 950)
						bClose = FALSE;
					else
						bClose = TRUE;
				} break;
			case 2:	// 영문
				{
					if( KGameSys::m_nACP != 1252)
						bClose = TRUE;
				} break;
			}

#ifndef _DEBUG
			// 서버와 국가 코드가 맞지 않으면...
			if( bClose && !KGameSys::m_bDebugClient)
			{
				KWindowCollector::CloseAll();
				KWindowCollector::MBox( 74, MB_OK, KWindowCollector::ACTION_SELSERVER);				
				return FALSE;
			}
#endif

			//#ifndef _DEBUG
			/*			if( PROTOCOL_VERSION < dwProtocolVersion)
			{
			KWindowCollector::CloseAll();
			KWindowCollector::MBox( 74, MB_OK, KWindowCollector::ACTION_SELSERVER);
			//WritePacket( C2S_ANS_CODE, "b", 0);	//	코드표 응답.
			return FALSE;
			}*/
			if (g_nTimeStart != nTimeStart && g_nServer == KMainCharInfo::m_nSelServer) {
				KWindowCollector::CloseAll();
				KWindowCollector::MBox( 74, MB_OK, KWindowCollector::ACTION_GAMEEXIT);	
				//break;
				return FALSE;
			}
			//#endif
			{
				time_t  t = nTimeStamp + 9 * 3600;
				struct tm *tm = gmtime(&t);
				g_nVersion = ((tm->tm_year % 100) * 1000000) + ((tm->tm_mon+1) * 10000) + (tm->tm_mday * 100) 
					+ (tm->tm_hour);
			}
			g_nServer = KMainCharInfo::m_nSelServer;
			g_nTimeStart = nTimeStart;

			dwProtocolVersion = (dwProtocolVersion % PROTOCOL_SEED) + PROTOCOL_MAGICNUMBER;
            KSocket::WritePacketAutoCrc(C2S_ANS_CODE, "bd", 1, dwProtocolVersion);
			// 로그인 창에서 15 of 18세 마크
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "login");			
			if( pView)
				pView->OnSetType( 0);

#ifdef _DEBUG
			int nAutoLogin = GetPrivateProfileInt( "login", "autologin", 0, "./debug.ini");
			if( nAutoLogin) {
				char id[ MAX_PATH];
				char pass[ MAX_PATH];
				GetPrivateProfileString( "login", "id", "", id, MAX_PATH, "./debug.ini");
				GetPrivateProfileString( "login", "pass", "", pass, MAX_PATH, "./debug.ini");

                KSocket::WritePacketAutoCrc(C2S_LOGIN, "ss", id, pass);
			}
#endif // end _DEBUG


		}
		break;
	case S2C_CLOSE:
		{
			BYTE byReason;
			p = ReadPacket( p , "b", &byReason);

			int nMsg = 108;

			switch( byReason)
			{
			case CC_NORMAL:
				nMsg = -1;
				break;
			case CC_KICK:
				nMsg = 145;
				break;
			case CC_SAMEPLAYER:
			case CC_SAMEUSER:
				nMsg = 144;
				break;
			case CC_HACK:
				break;
			case CC_EXPIRED:
				nMsg = 143;
				break;
			case CC_OVERPOPULATION:
				nMsg = 268;
				break;
			case CC_RELOGINFORCOPYPLAYER:
				nMsg = 565;
				break;
			case CC_RESTOREPLAYER:
				nMsg = 1181;
				break;
			case CC_WRONG_PROTOCOL_VERSION:
				nMsg = 1223;
				break;
			case CC_CHECKING:
				nMsg = 1375;
				break;

			}

			if( -1 != byReason) 
            {
				if( nMsg == 145)
					KWindowCollector::MBox( nMsg, MB_OK, KWindowCollector::ACTION_GAMEEXIT);
				else if( nMsg == 565)
					KWindowCollector::MBox( nMsg, MB_OK, KWindowCollector::ACTION_COPYPLAYER);
				else
					KWindowCollector::MBox( nMsg, MB_OK, KWindowCollector::ACTION_SELSERVER);
				return FALSE;
			}


		}
		break;
	case S2C_ANS_RESTART:
		{
			BYTE byResult;
			p = ReadPacket( p , "b", &byResult);
			if( byResult)
			{
				KMailSystem::ResetMailSession();

				if( !KMainCharInfo::m_bReStart)
					KGameSys::SaveQuickSlot_ToServer();		// QuickSlot 저장

				KMainCharInfo::ClearDate();

				KMainCharInfo::InventorySaveTable();

				KGameSys::InitMoveLock();
				DestroyCreatures();
				KGameSys::EndPlay();

				if( VERSION( 4, 6, 23, 13))	
				{               
                    KSocket::WritePacketAutoCrc(C2S_RESTART, "b", 0);
				}

				KMainCharInfo::m_bReStart = TRUE;
			}
			else
				KGameSys::AddInfoMessage( KMsg::Get( 387), TEXTCOLOR_RED);
		}
		break;
	case S2C_ANS_GAMEEXIT:
		{
			BYTE byResult;
			p = ReadPacket( p , "b", &byResult);
			if( byResult)	
			{
				KGameSys::SaveQuickSlot_ToServer();		// QuickSlot 저장

				KMainCharInfo::ClearDate();

				KMainCharInfo::InventorySaveTable();

				KWindowCollector::GameExit();
			}
			else
				KGameSys::AddInfoMessage( KMsg::Get( 387), TEXTCOLOR_RED);
		}
		break;
	case S2C_SHORTCUT:
		{
			p = KGameSys::LoadQuickSlot_ToServer( p);
		}
		break;
	case S2C_BILLINGINFO:
		{
			BYTE byType;
			int nRemain;
			p=ReadPacket( p , "bd", &byType, &nRemain);

			KMyBillingInfo::m_nMin = KMyBillingInfo::m_nHour = KMyBillingInfo::m_nDay = 0;
			KMyBillingInfo::m_byType = byType;
			switch( byType)
			{
			case LT_FLATRATE:
				{
					// 현제 시간
					time_t Now;
					time( &Now);
					struct tm *NTime = localtime( &Now);
					int nDay = NTime->tm_yday;
					int nHour = NTime->tm_hour;
					int nMin = NTime->tm_min;

					// 만료 시간
					time_t t = nRemain;
					struct tm *ETime = localtime( &t);

					nDay = ETime->tm_yday - nDay;
					nHour = ETime->tm_hour - nHour;
					nMin = ETime->tm_min - nMin;

					if( nDay >= 1 && nHour < 0)
					{
						nDay -= 1;
						nHour += 24;
					}
					if( nHour >= 1)
					{
						nHour -= 1;
						nMin += 60;
					}

					KMyBillingInfo::m_nMin = nMin;
					KMyBillingInfo::m_nHour = nHour;
					KMyBillingInfo::m_nDay = nDay;

				} break;
			case LT_PRORATE:
				{
					// 남은 시간						
					KMyBillingInfo::m_nMin = (nRemain/60)%60;
					KMyBillingInfo::m_nHour = (nRemain/60)/60;

					if( KMyBillingInfo::m_nHour >= 24)
					{
						KMyBillingInfo::m_nDay = KMyBillingInfo::m_nHour/24;
						KMyBillingInfo::m_nHour = KMyBillingInfo::m_nHour%24;
					}
				} break;
			}			
		}
		break;

	case S2C_BILLINGALERT:
		{
			int nResult;
			int nRemain;
			p = ReadPacket( p , "dd", &nResult, &nRemain);

			int s = nRemain%60;
			int m = (nRemain/60)%60;
			int h = (nRemain/60)/60;
			if( nResult == 1)	
				KGameSys::AddInfoMessage( KMsg::Make( 613, h, m, s).c_str(), TEXTCOLOR_RED);							
			else if( nResult == -3)
				KGameSys::AddInfoMessage( KMsg::Get( 609), TEXTCOLOR_INFOMSG);
			else if( nResult == 0)			
				KWindowCollector::MBox( 586, MB_OK, KWindowCollector::ACTION_BILLINGALERT);
			else if( nResult == -1)			
				KWindowCollector::MBox( 614, MB_OK, KWindowCollector::ACTION_BILLINGALERT);	
		}
		break;
	case S2C_GETMYTELPT:
		{
			p=KSavePosSystem::Insert_SavePos( p);
		}
		break;
	case S2C_SETMYTELPT:
		{		
			p=KSavePosSystem::Add_SavePos( p);
		}
		break;
	case S2C_EVENT_SNOWFALL_COUNT:
		{
			KHyperView* pView = (KHyperView*) KWindowCollector::Find( "fallsnow" );
			if( !pView )
			{
				pView = (KHyperView*) KWindowCollector::Load( "fallsnow");
				if( pView )
					p = pView->ProcessPacket( p );
			}
			else
				p = pView->ProcessPacket( p );			
		}
		break;
		/*
#ifdef DEF_SEED_DIOB_20070417 // S2C_SENDSEED:
	case S2C_SENDSEED:
		{
			// S2C_SENDSEED 메시지 한번만 인정 나머진 무시
			if( bSeed == false )
			{
				bSeed = true;

				p = ReadPacket( p, "d", &dwSeedS );

				DWORD oCRC = dwSeedS;
				DWORD nCRC = dwSeedL;

				// SEED 복호화
				DecodeCRC( PROGRAM_SEED, &nCRC, 4 );

				if( nCRC != oCRC )
				{
					KWindowCollector::CloseAll();
					KWindowCollector::GameExit();
				}
			}
		}
		break;
#endif
		*/

		// 윤회의 부적 사용시
	case S2C_RESTORE_EXP:
		{
			__int64 nExp;
			BYTE byType;
			p = ReadPacket( p, "bI", &byType, &nExp);

			if ( byType == 0 )
			{
				// 경험치 복구
				char szTemp[ MAX_PATH ] = { 0, };
				_i64toa( nExp, szTemp, 10 );

				KWindowCollector::MBox( KMsg::Make( KMsg::Get( 2102 ), szTemp ).c_str(), MB_YESNO, KWindowCollector::ACTION_RESTORE_EXP );
			}
			else if ( byType == 1 )
			{
				// 복구할 경험치 없음
				KWindowCollector::MBox( 2103, MB_OK );
			}
			else if ( byType == 2 )
			{
				// 재사용 대기시간
				KWindowCollector::MBox( 2136, MB_OK );
			}
		}
		break;

#ifdef _DEBUG
	default:
		{
			TRACE("Error KSocket::OnRecv() packet->nType = %d\n",	packet->nType);
			//BREAK();
		}
		break;
#endif
	} // switch( packet->nType)
#ifdef _DEBUG
	if (  p != packet->data )
	{
		WORD	nSize =	packet->nSize - PACKET_RESERVED_LENGTH;
		WORD	nRead = (WORD)(p - packet->data);
		if ( nSize != nRead )
		{
			// MainProtocol.h enum S2C_PROTOCOL
			TRACE("Error KSocket::OnRecv() packet->nType = %d, nSize(%d) != nRead(%d)\n", packet->nType, nSize, nRead);
			//BREAK();
		}
	}
#endif

#endif // #ifdef _SOCKET_TEST


	return TRUE;
}

BOOL KSocket::IsConnected()
{
	if( g_lpClient && g_lpClient->IsConnected())
		return TRUE;

	return FALSE;
}
