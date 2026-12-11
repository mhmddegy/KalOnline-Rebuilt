
#include "stdafx.h"
#include "S2C_MESSAGE.h"

using namespace KGameSys;

//---------------------------------------------------------------------------------------------------------------------------------------
// MSG_S2C_MESSAGE
// 다양한 메시지 처리
//---------------------------------------------------------------------------------------------------------------------------------------

void MSG_S2C_MESSAGE::run(char startPoint_...)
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

    ReadPacket( p, "b", &byIndex);

    if( KPartySystem::ProcessPartyMessage( byIndex, p)){
        KPartySystem::OnChangeCount();
        return;
    }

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
                KGameSys::AddInfoMessage( KMsg::Get( 177));
                char c = 0;
                KHyperView* pView = (KHyperView*) KWindowCollector::Find( "trade");
                if( pView) pView->ProcessPacket( &c);
            }
            break;
        case MSG_INVALID_ITEMLIST:
            {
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

            } 
            break;
        case MSG_COOKING_PROGRESS:
            {					
                KGameSys::UpDataProductionbar();				
            } 
            break;
        case MSG_CANTBUY_SITEM:
            KWindowCollector::MBox( 315, MB_OK);
            break;
        case MSG_CHANGEDSTALLINFO:
            KWindowCollector::MBox( 315, MB_OK);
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

    } // end switch

     
    //-------------------------------------------------------------------------------------------------------------
    // 공격대 메시지 처리
    //-------------------------------------------------------------------------------------------------------------

} // end fun
