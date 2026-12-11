
#include "stdafx.h"
#include "S2C_MESSAGEV.h"


using namespace KGameSys;
using namespace KSocket;

//---------------------------------------------------------------------------------------------------------------------------------------
// MSG_S2C_MESSAGEV
// 다양한 메시지V 처리
//---------------------------------------------------------------------------------------------------------------------------------------

void MSG_S2C_MESSAGEV::run(char startPoint_...)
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

    // 파티 메시지 인지 체크하고 파티 메시지라면 처리하고 case 에서 빠진다.
    if( KPartySystem::ProcessPartyMessageV( byIndex, p))
    {
        KPartySystem::OnChangeCount();
        return;
    }

    switch( byIndex) 
	{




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
                } 
                break;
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

                } 
                break;
            case EF_GOTMASTER:
                {
                    char* szName=NULL;
                    p = ReadPacket( p, "s", &szName);
                    KGameSys::AddInfoMessage( KMsg::Make( 665, szName).c_str(), TEXTCOLOR_INFOMSG);
                } 
                break;
            case EF_GOT20KMONEYFOR16:								
                {
                    if( byResult == 16)
                        KGameSys::AddInfoMessage( KMsg::Make( 666, byResult, 2).c_str(), TEXTCOLOR_INFOMSG);
                    else if( byResult == 30)
                        KGameSys::AddInfoMessage( KMsg::Make( 666, byResult, 5).c_str(), TEXTCOLOR_INFOMSG);
                } 
                break;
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
                }
                break;
            case EF_INVALIDMLMMSG:
                {
                    KWindowCollector::MBox( 544, MB_OK);
                } 
                break;
            case EF_MLMMSGUPDATED:
                {
                    KHyperView* pMasterNotice = (KHyperView*) KWindowCollector::Find( "masternotice");
                    if( pMasterNotice)
                        pMasterNotice->ProcessPacket( NULL );
                } 
                break;
            case EF_UNDERLEVEL10:
                KGameSys::AddInfoMessage( KMsg::Get( 1059), TEXTCOLOR_FAILED);
                break;
            case EF_DEFICIENT_DICECOIN:
                KGameSys::AddInfoMessage( KMsg::Get( 1058), TEXTCOLOR_FAILED);
                break;
            case EF_SUCCESS_DICEEVENT:
                {
                    p=OpenDiceEvent_ResultWindow( p, byResult);
                } 
                break;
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
    case MSG_ADDBSTATE: // DIOB CBS 버프 추가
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
                    if( KGameSys::m_dwEvent & ( 1 << EVENT_SNOW)) 
                    {
                        switch( n64BState) 
                        {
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
                    } 
                    break;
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
                case CBS_EXPADD110_3: 
                {
                    // 눈꽃 이벤트 중일 때 눈 꽃 이펙트를 보여준다.
                    if( KGameSys::m_dwEvent & ( 1 << EVENT_SNOW)) 
                    {
                        switch( n64BState) 
                        {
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
                } 
                break;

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
            */					
        }
        break;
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

        } 
        break;
    case MSG_INSUFFICIENTITEM:
        {
            WORD wIndex;
            DWORD dNum;
            p=ReadPacket( p, "wd", &wIndex, &dNum);

            KMacro::CItem* pItemDB = ( KMacro::CItem*) KMacro::FindMacro( KMacro::CMacroBase::MT_ITEM, wIndex);
            if( pItemDB)
                KWindowCollector::MBox( KMsg::Make( 1081, pItemDB->GetItemName(), dNum).c_str(), MB_OK);
        } 
        break;
    case MSG_REMAINTIME:
        {
            WORD wSec;
            p=ReadPacket( p, "w", &wSec);
            KWindowCollector::MBox( KMsg::Make( 751, wSec).c_str(), MB_OK);
        } 
        break;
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
        } 
        break;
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
        } 
        break;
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
				//KWindowCollector::MBox( KMsg::Make( 1179).c_str(), MB_OK); //-> 이건 나중에 수정 // ( sys 1179 "환전이 실패하였습니다 다시 시도해주세요.")
				//g_screenOverlay.Set( ITEM_MIXING_FAILED, 3.f, D3DCOLOR_RGBA( 255, 255, 255, 255));
				//KGameSys::bItemMixing = FALSE;
			}
			else // 아이템 부족
			{
				KWindowCollector::MBox( KMsg::Make( 1275).c_str(), MB_OK);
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
        }  break;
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

        }
        break;


    case MSG_NOITEM:				// 발렌타인 데이 ( "" 아이템이 없습니다. )
        {
            WORD wIndex;
            p=ReadPacket( p, "w", &wIndex);
            KMacro::CItem* pItem = KMacro::FindItem( wIndex);
            if( pItem)
                KGameSys::AddInfoMessage( KMsg::Make( 129, KMsg::Get( KMsg::T_ITEMNAME, pItem->m_nName)).c_str(), TEXTCOLOR_FAILED);

        } break;
    case MSG_STARTCAST:
        {
            BYTE byTime;
            p=ReadPacket( p, "b", &byTime);
            KGameSys::BeginProductionbar( KGameSys::TOPRAYER, byTime);
            KGameSys::AddInfoMessage( KMsg::Get( 1474), TEXTCOLOR_BLUE);
        } 
        break;	




    } // end switch
     

    //-------------------------------------------------------------------------------------------------------------
    // 공격대 메시지 처리
    //-------------------------------------------------------------------------------------------------------------


} // end fun
