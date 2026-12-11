#include "StdAfx.h"
#include "kgamesysex.h"
#include "kgamesys.h"
using namespace KGameSys;
#include "Ksocket.h"

#include "lisp.h"
#include "Editor.h"
#include "CControlEX.h"
#include "KControl.h"
#include "HyperElement.h"
#include "Control.h"

#include "GameData/GameUser.h"
#include "GameData/GameMonster.h"
#include "GameData/GameCharacter.h"
#include "GameData/GameItem.h"
#include "GameData/GameNPC.h"
#include "GameData/GameEffect.h"

#include "utility.h"
#include "roam.h"
#include "mmap.h"
#include "../common/common.h"
#include "D3DFramework/d3dres.h"
#include "SunLight.h"
#include "GameData/GameEnv.h"
#include "D3DFramework/d3dfont.h"
#include "XSound.h"
#include "MapEditor.h"
#include "EffectEditor.h"

#ifdef _DEBUG
#include "xobjectdb.h"
#endif

#include "main.h"
#include "HyperElement.h"

namespace KCommand
{
	BOOL m_bShowHP = FALSE;
	BOOL m_bShowFrame = FALSE;
	BOOL m_bHideUI = FALSE;
	BOOL m_bHideMe = FALSE;
	BOOL m_bHideTerrain = FALSE;
	BOOL m_bHideModel = FALSE;
	BOOL m_bHideFog = FALSE;
	BOOL m_bForcedFog = FALSE;
	float m_fFogEnd = 0.f;
	float m_fFogDensity = 0.f;
	float m_fFogColor[3] = {0.f,};
	BOOL m_bHideWater = FALSE;
	BOOL m_bNoParticle = FALSE;
	BOOL m_bShowWorldMap = FALSE;
	BOOL m_bTest;

	char* m_pLine;

	BOOL Mean( char ch) {
		return ch != ' ';
	}
	std::string token( int offset) {
		const char* p = m_pLine;
		BOOL enter = Mean( *p);
		for( ; *p ;) {
			if( enter) {
				if( offset == 0){
					const char* end = p;
					while( *end && Mean( *end)) ++end;
					return std::string( p, end);
				}
				while( *p && Mean( *p)) ++p;
				--offset;
				enter = false;
			} else {
				while( *p && !Mean( *p)) ++p;
				enter = true;
			}
		}
		return "";
	}
	bool IsCmd( const char* cmd) {
		return stricmp( token( 0).c_str(), cmd) == 0;
	}

	//////////////////////////////////////////////////////////////////////////
	// sea 200510526 캐릭터 애니메이션의 글자 체크 ex) "/인사"

	BOOL ProcessCommand_Ani(char *p)
	{
		int ncomp;
		KMacro::CSystem* pSys;

		if (KGameSys::ChkCountryCode(KGameSys::CHI))
			return FALSE;

		//		else if(KGameSys::ChkCountryCode(KGameSys::ENG))		// 수정 부분 sea 20051101
		if(KGameSys::ChkCountryCode(KGameSys::ENG))		// 수정 부분 sea 20051101
		{
			for( ncomp =0; ncomp < 22 ; ncomp++)	
			{
				if(strncmp( p, "/excite", 7) == 0) 
				{
					pSys = KMacro::FindSystem(27);		// 신남이 하나 더 있음

					if( pSys) pSys->OnLButtonClk();
					return TRUE;
				}
				else if( stricmp( token( 0).c_str() , KMsg::Get( 1136+ncomp)) == 0) 
				{
					if( ncomp == 20)
						pSys = KMacro::FindSystem( 40);		// 부끄와 부끄럼 2개가 있어서
					else if( ncomp == 21)
						pSys = KMacro::FindSystem( 35);		// /provoke)가 하나 더 있어서
					else
						pSys = KMacro::FindSystem( 22+ncomp);							

					if( pSys) pSys->OnLButtonClk();
					return TRUE;
				}
			}
		}
		else
		{
			for( ncomp =0; ncomp < 22 ; ncomp++)		// 하하, 호호가 두개이고 부끄와 부끄럼이 두개라서 2개가 더 추가된다. 
			{
				if( stricmp( token( 0).c_str() , KMsg::Get( 1136+ncomp)) == 0) 
				{
					if( ncomp == 20)
						pSys = KMacro::FindSystem( 40);		// 부끄와 부끄럼 2개가 있어서
					else
						pSys = KMacro::FindSystem( 22+ncomp);

					if( ncomp == 21)
						pSys = KMacro::FindSystem( 25);		// 하하와 호호를 같이 쓰기위해서 		

					if( pSys) pSys->OnLButtonClk();
					return TRUE;
				}
			}
		}
		return FALSE;
	}


	BOOL ProcessCommand( char* p)
	{
		m_pLine = (char*)p;
		int i = 0;

		//치트키
		if( *p != '/') return FALSE;




			// 애니매이션 치트가 아니고 /set 일때
			if( !ProcessCommand_Ani( p) && strncmp( p, "/set", 4) == 0) 
			{
				std::string s = token( 1);



				//#ifdef DEF_CAMERA_DIOB_20070625
				//		else if( stricmp( s.c_str(), "070622") == 0)
				//        {
				//			int n = atoi( token( 2).c_str());
				//			KCamera::SetCameraAnimation( n);
				//		}
				//#endif

				//#ifdef DEF_LIMIT_DIOB_20070523 //등급표시: 한시간 경과 등급표시
				//		else if( stricmp( s.c_str(), "limit15") == 0) 
				//        { 
				//            //등급표시: 치트 /set limit
				//			KSocket::bLimitTime = true;
				//			KSocket::nLimitTime = GetTickCount();
				//			if( !KGameSys::ChkCountryCode( KGameSys::ENG) && !KGameSys::ChkCountryCode( KGameSys::CHI))
				//			{
				//				if( KGameSys::IsAdultVersion())
				//				{
				//					if( NULL == KWindowCollector::Find( "limit18"))
				//					{
				//						KWindowCollector::Load( "limit15");
				//						KWindowCollector::Load( "limit15w");
				//						KWindowCollector::Load( "limit00");
				//						//KWindowCollector::Load( "limit18");
				//						//KWindowCollector::Load( "limit18w");
				//						//KWindowCollector::Load( "limit00");
				//					}
				//				}
				//				else
				//				{
				//					if( NULL == KWindowCollector::Find( "limit15"))
				//					{
				//						KWindowCollector::Load( "limit18");
				//						KWindowCollector::Load( "limit18w");
				//						KWindowCollector::Load( "limit00");
				//					}
				//				}
				//			}
				//		}
				//		else if( stricmp( s.c_str(), "limit18") == 0) 
				//        {
				//            //등급표시: 치트 /set limit
				//			KSocket::bLimitTime = true;
				//			KSocket::nLimitTime = GetTickCount();
				//			if( !KGameSys::ChkCountryCode( KGameSys::ENG) && !KGameSys::ChkCountryCode( KGameSys::CHI))
				//			{
				//				if( KGameSys::IsAdultVersion())
				//				{
				//					if( NULL == KWindowCollector::Find( "limit18"))
				//					{
				//						KWindowCollector::Load( "limit18");
				//						KWindowCollector::Load( "limit18w");
				//						KWindowCollector::Load( "limit00");
				//					}
				//				}
				//				else
				//				{
				//					if( NULL == KWindowCollector::Find( "limit15"))
				//					{
				//						KWindowCollector::Load( "limit15");
				//						KWindowCollector::Load( "limit15w");
				//						KWindowCollector::Load( "limit00");
				//					}
				//				}
				//			}
				//		}
				//#endif


				//#ifdef DEF_DEATH_MATCH_BLUEYALU_20070214 //비무치트키: 승패문구
				//		else if( stricmp( s.c_str(), "deathmatch1_apply") == 0 && CGame_Character::m_Master) {
				//			KSocket::WritePacket2( C2S_REQ_SHOWDOWN, "dd", E_SDPT_REQ_LIST_PATICIPATE, E_SHOWDOWN_MODE_1_VS_1); //비무시스템창1vs1
				//		}
				//		else if( stricmp( s.c_str(), "deathmatch1_apply2") == 0 && CGame_Character::m_Master) {
				//			KSocket::WritePacket2( C2S_REQ_SHOWDOWN, "dd", E_SDPT_REQ_LIST_PATICIPATE, E_SHOWDOWN_MODE_3_VS_3); //비무시스템창2vs2
				//		}
				//		else if( stricmp( s.c_str(), "deathmatch1_apply3") == 0 && CGame_Character::m_Master) {
				//			KSocket::WritePacket2( C2S_REQ_SHOWDOWN, "dd", E_SDPT_REQ_LIST_PATICIPATE, E_SHOWDOWN_MODE_6_VS_6); //비무시스템창3vs3
				//		}
				//		else if( stricmp( s.c_str(), "effecttest") == 0 && CGame_Character::m_Master) {
				//			//CGameTarget* pTarget = CGame_Character::FindCharacter(CGame_Character::m_Master);
				//			//g_fxEntityManager.AddFxToTarget("test_item_ef_01", CGame_Character::m_Master->m_CharaterID );
				//			//g_fxEntityManager.AddFxToTarget( "test_tele", CGame_Character::m_Master->m_CharaterID ); //파티클, /set noParticle: 파티클on/off
				//		}
				//		else if( stricmp( s.c_str(), "overlaywin") == 0 && CGame_Character::m_Master) {
				//			g_screenOverlay.Set( PVP_WINNER, 7.f, D3DCOLOR_RGBA( 255, 255, 255, 255), TYPE_PVP); //승리문구: 3초간출력
				//		}
				//		else if( stricmp( s.c_str(), "overlaylose") == 0 && CGame_Character::m_Master) {
				//			g_screenOverlay.Set( PVP_LOSER, 7.f, D3DCOLOR_RGBA( 255, 255, 255, 255), TYPE_PVP); //패리문구: 3초간 출력
				//		}
				////diob-
				//#endif //DEF_DEATH_MATCH_BLUEYALU_20070214

				//#ifdef DEF_POINTSYSTEM_BLUEYALU_20061204
				//		else if( stricmp( s.c_str(), "pointsystemon") == 0 && CGame_Character::m_Master) {
				//			CGameTarget* pTarget = CGame_Character::FindCharacter( CGame_Character::m_Master->m_CharaterID);
				//			if( pTarget) pTarget->SetPoint(32, 10);
				//		}
				//		else if( stricmp( s.c_str(), "pointsystemoff") == 0 && CGame_Character::m_Master) {
				//			CGameTarget* pTarget = CGame_Character::FindCharacter( CGame_Character::m_Master->m_CharaterID);
				//			if( pTarget) pTarget->DeletePoint();
				//		}
				//#endif // DEF_POINTSYSTEM_BLUEYALU_20061204
				//
				//#ifdef DEF_SCENARIO3
				//		else if( stricmp( s.c_str(), "cameraup") == 0 && CGame_Character::m_Master) {
				//			KMainCharInfo::scenario3_ending = TRUE;
				//		}
				////diob+
				//		else if( stricmp( s.c_str(), "eventon") == 0 && CGame_Character::m_Master) {
				//			if( !g_cEvent.IsActive()) g_cEvent.Begin( 700074); //이벤트on
				//			g_screenOverlay.Set( PVP_WINNER, 20.f, D3DCOLOR_RGBA( 0, 128, 255, 255), TYPE_PVP); //승리문구: 20초간출력
				//		}
				//		else if( stricmp( s.c_str(), "eventoff") == 0 && CGame_Character::m_Master) {
				//			if( g_cEvent.IsActive()) g_cEvent.End(); //이벤트off
				//		}
				////diob-
				//#endif //DEF_SCENARIO3

				// 에디트 모드에서만 사용한다. 고로 공개하지 않는다.
#ifndef	_SOCKET_TEST
				if( stricmp( s.c_str(), "edit") == 0) {
					XSystem::m_dwFlags ^= XSystem::EDIT_MODE;
					KCommand::m_bHideFog = ( ( XSystem::m_dwFlags & XSystem::EDIT_MODE) != 0);
					KGameSys::AddInfoMessage( ( ( XSystem::m_dwFlags & XSystem::EDIT_MODE) != 0) ? "edit on" : "edit off", TEXTCOLOR_INFOMSG);
				}
				else if( stricmp( s.c_str(), "texture") == 0) {
					XSystem::m_dwFlags ^= XSystem::TEXTURE_HIDE;
					KGameSys::AddInfoMessage( ( ( XSystem::m_dwFlags & XSystem::TEXTURE_HIDE) != 0) ? "texture off" : "texture on", TEXTCOLOR_INFOMSG);
				}
				else if( stricmp( s.c_str(), "lightmap") == 0) {
					XSystem::m_dwFlags ^= XSystem::LM_HIDE;
					KGameSys::AddInfoMessage( ( ( XSystem::m_dwFlags & XSystem::LM_HIDE) != 0) ? "lightmap off" : "lightmap on", TEXTCOLOR_INFOMSG);
				}
				else if( stricmp( s.c_str(), "hideFog") == 0) {
					KCommand::m_bHideFog = !KCommand::m_bHideFog;
					KGameSys::AddInfoMessage( ( KCommand::m_bHideFog != 0) ? "fog off" : "fog on", TEXTCOLOR_INFOMSG);
				}
				else if( stricmp( s.c_str(), "fog") == 0) {
					if( !token(2).empty()) KCommand::m_bForcedFog = TRUE;
					else KCommand::m_bForcedFog = FALSE;
					if( KCommand::m_bForcedFog) {
						KCommand::m_fFogEnd = ( float)atof( token( 2).c_str());
						KCommand::m_fFogColor[ 0] = ( float)atof( token( 3).c_str());
						KCommand::m_fFogColor[ 1] = ( float)atof( token( 4).c_str());
						KCommand::m_fFogColor[ 2] = ( float)atof( token( 5).c_str());
					}
					KGameSys::AddInfoMessage( KCommand::m_bForcedFog ? "fog mode: forced" : "fog mode: macro", TEXTCOLOR_INFOMSG);
				}
				else if( stricmp( s.c_str(), "editMap") == 0) {
					XSystem::m_dwFlags ^= XSystem::EDITMAP_MODE;
					KGameSys::AddInfoMessage( ( ( XSystem::m_dwFlags & XSystem::EDITMAP_MODE) != 0) ? "editMap on" : "editMap off", TEXTCOLOR_INFOMSG);
					ShowMapEditor( ( XSystem::m_dwFlags & XSystem::EDITMAP_MODE) != 0);
				}
				else if( stricmp( s.c_str(), "editEffect") == 0) {
					XSystem::m_dwFlags ^= XSystem::EDITEFFECT_MODE;
					KGameSys::AddInfoMessage( ( ( XSystem::m_dwFlags & XSystem::EDITEFFECT_MODE) != 0) ? "editEffect on" : "editEffect off", TEXTCOLOR_INFOMSG);
					ToggleEffectEditor();
				}
#endif 

				// 코스모 용일 때는 pk 압축파일에 있는 스크립트도 읽을 수 있도록 오픈한다.

#if defined(_DEBUG)
				else if( stricmp( s.c_str(), "over") == 0) {
					std::string sscrren = token( 2);
					std::string stime = token( 3);
					std::string scolor = token( 4);
					std::string stype = token( 5);
					int	nOverlaySettingData[ 5];
					nOverlaySettingData[ 0] = atoi( sscrren.c_str());
					nOverlaySettingData[ 1] = atoi( stime.c_str());
					nOverlaySettingData[ 2] = atoi( scolor.c_str());
					nOverlaySettingData[ 3] = atoi( stype.c_str());
					g_screenOverlay.Set( nOverlaySettingData[ 0], ( float)( nOverlaySettingData[ 1]),
						nOverlaySettingData[ 2] ? D3DCOLOR_RGBA( 255, 255, 255, 255) : D3DCOLOR_RGBA( 0, 128, 255, 255), nOverlaySettingData[ 3]);
				}
				else if( stricmp( s.c_str(), "npc") == 0) {
                    KSocket::WritePacketAutoCrc( C2S_ASKNPC, "d", atoi(token( 2).c_str()) );
				}
				else if( stricmp( s.c_str(), "move") == 0) {
					std::string sx = token( 2);
					std::string sz = token( 3);
					std::string sy = token( 4);
					int	vServerPt[ 3];
					vServerPt[ 0] = atoi(sx.c_str());
					vServerPt[ 1] = atoi(sz.c_str());
					vServerPt[ 2] = atoi(sy.c_str());
					if( vServerPt[ 0] && vServerPt[ 1] && vServerPt[ 2]) {
						D3DXVECTOR3	vPick;
						vPick = ToClientV( vServerPt, XSystem::m_originPatchX, XSystem::m_originPatchY);
						CGame_Character::m_Master->SetMove( vPick);
					}
				}
				//diob+
				else if( stricmp( s.c_str(), "event") == 0) { //치트: /set event 700074, /set event만치면ERR
					std::string number = token( 2);
					g_cEvent.Begin( atoi( number.c_str())); //이벤트on
				}
				//diob-
				//else if( stricmp( s.c_str(), "camera") == 0){
				//	std::string number = token( 2);
				//	KMacro::m_CameraInfoMap.clear(); 
				//	XObjectDB::Load("event");
				//	KCamera::SetCameraAnimation(atoi( number.c_str()));
				//}
				//else if( stricmp( s.c_str(), "debug") == 0) {
				//	std::string number = token( 2);
				//	Game_DebugAttack = (BYTE)atoi(number.c_str());
				//}
				//diob+
				else if( stricmp( s.c_str(), "wireframe") == 0) { //치트: /set wireframe(off), wireframe 0(off), 1(투명와이어), 2(그림와이어), ~
					std::string number = token( 2);
					XSystem::m_nWireFrame = ( BYTE)atoi( number.c_str()) % 3; //와이어프레임
				}
				else if( stricmp( s.c_str(), "test") == 0) {
					m_bTest = !m_bTest; //teston/off
					KGameSys::AddInfoMessage( m_bTest ? "test on" : "test off", TEXTCOLOR_INFOMSG); //메시지창에출력
				}
				//diob-
				else if( stricmp( s.c_str(), "movespeed") == 0) {
					KGameSys::m_nTempMoveSpeed = atoi( token( 2).c_str());
				}
				else if( stricmp( s.c_str(), "ani") == 0) {

					std::string number = token( 2);
					std::string number2 = token( 3);
					std::string number3 = token( 4);

					int id = atoi( number.c_str());
					int nhandong = atoi( number2.c_str());
					int nseq = atoi( number3.c_str());
					CGameTarget* pTarget = CGame_Character::FindCharacter(id);	
					if( pTarget) pTarget->ModelChange( nhandong, nseq);
				}
				//#ifdef _SDW_DEBUG
				else if( stricmp( s.c_str(), "mcodechange") == 0) {
					std::string number = token( 2);
					std::string number2 = token( 3);
					int src = atoi( number.c_str());
					int dest = atoi( number2.c_str());
					KSetting::m_nMonsterCodeChangeSrc = src;
					KSetting::m_nMonsterCodeChangeDest = dest;
				}
				else if( stricmp( s.c_str(), "skillani") == 0) {
					if( KGameSys::m_nSelUID != -1) {
						std::string number = token( 2);
						int n = atoi( number.c_str());
						CGameTarget* pTarget = CGame_Character::FindCharacter( KGameSys::m_nSelUID);
						if( pTarget) pTarget->ModelChange( GO_SKILL, n);
					}
				}
				else if( stricmp( s.c_str(), "attani") == 0) {
					if( KGameSys::m_nSelUID != -1) {
						std::string number = token( 2);
						int n = atoi( number.c_str());
						CGameTarget* pTarget = CGame_Character::FindCharacter( KGameSys::m_nSelUID);
						if( pTarget) pTarget->ModelChange( GO_ATTACK, n);
					}
				}
				else if( stricmp( s.c_str(), "startlog") == 0) {
					KFileLogSystem::BeginFileLog();
				}
				else if( stricmp( s.c_str(), "endlog") == 0) {
					KFileLogSystem::EndFileLog();
				}
				//#endif			
				else if( stricmp( s.c_str(), "crashtest") == 0) { //치트: /set crashtest하면ERR
					CGameTarget* pTarget = NULL;
					pTarget->m_bAttack = 0;
				}
				return TRUE;
#endif
			}

			//////////////////////////////////////////////////////////////////////////
			// 유저들이 사용하는 치트

			else if( stricmp( p, KMsg::Get( 146)) == 0 && CGame_Character::m_Master) { //sys: /좌표
				std::strstream s;
				s << "[" << CGame_Character::m_Master->m_vServerPt[0] << ","
					<< CGame_Character::m_Master->m_vServerPt[2] << "," << CGame_Character::m_Master->m_vServerPt[1]
					<< "]" << std::ends;
					//D3DXVECTOR3 pos = ToClientV( CGame_Character::m_Master->m_vServerPt, XSystem::m_originPatchX, XSystem::m_originPatchY);
					//s << "[" << pos.x << "," << pos.y << "," << pos.z << "]" << std::ends;
					KGameSys::AddInfoMessage( s.str());
			}
			else if( stricmp( p, KMsg::Get( 152)) == 0) { //sys: /시간, 치트: /set time 12로변경가능
				WORD wH, wM;
				KSunLight::GetTime( wH, wM);
				std::strstream s;
				s << "[ " << ( int)wH << " : " << ( int)wM << " ]" << std::ends;
				KGameSys::AddInfoMessage( s.str());
			}
			else if( stricmp( token( 0).c_str() , KMsg::Get( 251)) == 0) { //sys: /일행
				CGameTarget* pTarget = CGame_Character::FindCharacterName( token( 1).c_str());
				if( pTarget && pTarget->m_byKind == CK_PLAYER) {
                    KSocket::WritePacketAutoCrc(C2S_ASKPARTY, "d", pTarget->m_CharaterID);
				}
				if( NULL == pTarget)
					KGameSys::AddInfoMessage( KMsg::Get( 255)); //sys: 대상이 지정되지 않았거나 찾을 수 없습니다.
			}
			else if( stricmp( token( 0).c_str(), KMsg::Get( 254)) == 0) { //sys: /일행탈퇴
                KSocket::WritePacketAutoCrc(C2S_LEAVEPARTY, "");
			} else if( stricmp( token( 0).c_str(), KMsg::Get( 258)) == 0) { //sys: /일행추방
				std::string dest = token( 1);
				KPartySystem::t_party::iterator it = KPartySystem::m_vParty.begin();
				for( ; it != KPartySystem::m_vParty.end(); ++it) {
					if( ( *it).name == dest) {
                        KSocket::WritePacketAutoCrc(C2S_EXILEPARTY, "d", ( *it).id);
						break;
					}
				}
				if( it == KPartySystem::m_vParty.end()) KGameSys::AddInfoMessage( KMsg::Get( 255)); //sys: 대상이 지정되지 않았거나 찾을 수 없습니다.
			}
			//diob+
			else if( stricmp( token( 0).c_str(), KMsg::Get( 166)) == 0) { //sys: /거래
				CGameTarget* pTarget = CGame_Character::FindCharacterName( token(1).c_str());
				if( pTarget && pTarget->m_byKind == CK_PLAYER) {
					std::string s;
					s = KMsg::Make( 180, pTarget->m_pCharaterName); //sys: %1 에게 거래를 신청 하였습니다., 타겟이름
					KGameSys::AddInfoMessage( s.c_str());
                    KSocket::WritePacketAutoCrc(C2S_ASKTRADE, "d", pTarget->m_CharaterID);
				}
				else
					KGameSys::AddInfoMessage( KMsg::Get( 181));

			} else if( stricmp( token( 0).c_str() , KMsg::Get( 274)) == 0) {
				//( sys 274 "/거래거부")
				//( sys 275 "거래 거부 상태로 변경되었습니다.")
				KUset_bMsgAccept[0] = false;
				KGameSys::AddInfoMessage( KMsg::Get( 275), TEXTCOLOR_INFOMSG );
			} else if( stricmp( token( 0).c_str() , KMsg::Get( 276)) == 0) {
				//( sys 276 "/거래승락")
				//( sys 277 "거래 거부 상태를 취소하였습니다.")
				KUset_bMsgAccept[0] = true;
				KGameSys::AddInfoMessage( KMsg::Get( 277), TEXTCOLOR_INFOMSG );
			} else if( stricmp( token( 0).c_str() , KMsg::Get( 278)) == 0) {
				//( sys 278 "/일행거부")
				//( sys 279 "일행 거부 상태로 변경되었습니다.")
				KUset_bMsgAccept[1] = false;
				KGameSys::AddInfoMessage( KMsg::Get( 279), TEXTCOLOR_INFOMSG );
			} else if( stricmp( token( 0).c_str() , KMsg::Get( 280)) == 0) {
				//( sys 280 "/일행승락")
				//( sys 281 "일행 거부 상태를 취소하였습니다.")
				KUset_bMsgAccept[1] = true;
				KGameSys::AddInfoMessage( KMsg::Get( 281), TEXTCOLOR_INFOMSG );
			} else if( stricmp( token( 0).c_str() , KMsg::Get( 910)) == 0) {
				// 대결거부
				KUset_bMsgAccept[2] = false;
				KGameSys::AddInfoMessage( KMsg::Get( 912), TEXTCOLOR_INFOMSG );
			} else if( stricmp( token( 0).c_str() , KMsg::Get( 911)) == 0) {
				// 대결승락			
				KUset_bMsgAccept[2] = true;
				KGameSys::AddInfoMessage( KMsg::Get( 913), TEXTCOLOR_INFOMSG );
			}else if( stricmp( token( 0).c_str(), KMsg::Get( 688)) == 0){
				// 사제관계
				KHyperView* pView = (KHyperView*) KWindowCollector::Find( "masterpeople");
				if( !pView)
				{
					KMasterSystem::GetMasterList();
					pView = (KHyperView*) KWindowCollector::Load( "masterpeople");
					pView->OnSetType( 4);				
				}
			} else if( stricmp( token( 0).c_str() , KMsg::Get( 550)) == 0) {
				//( sys 550 "/대결")
				CGameTarget* pTarget = CGame_Character::FindCharacterName( token(1).c_str());

				if (KMainCharInfo::m_dwGState & CGS_ONPK )  
				{				
					KGameSys::AddInfoMessage( KMsg::Get( 551));				
				}
				else if( pTarget && pTarget->m_dwGState && CGS_ONPK)
				{
					KGameSys::AddInfoMessage( KMsg::Get( 552));		
				}
				else if( pTarget && pTarget->m_byKind == CK_PLAYER)
				{
					std::string s;
					s = KMsg::Make( 514, pTarget->m_pCharaterName, pTarget->m_pCharaterName);
					KGameSys::AddInfoMessage( s.c_str());
                    KSocket::WritePacketAutoCrc(C2S_ASKPVP, "d", pTarget->m_CharaterID);
				}
				else
				{	
					KGameSys::AddInfoMessage( KMsg::Get( 558));
				}
			} else if( strcmp( token( 0).c_str() , KMsg::Get( 741)) == 0) {
				// 자객이름 공개 / 비공개
				if( strcmp( token( 1).c_str() , KMsg::Get( 742)) == 0)
				{
                    KSocket::WritePacketAutoCrc(C2S_PKSTATUS, "b", 1);
				}
				else if( strcmp( token( 1).c_str() , KMsg::Get( 743)) == 0)
				{
                    KSocket::WritePacketAutoCrc(C2S_PKSTATUS, "b", 0);
				}
			} else if( strcmp( token( 0).c_str() , KMsg::Get( 842)) == 0) {
				// 외치기(변환)
				char szTemp[MAX_PATH]={0,};
				int len = strlen( KMsg::Get( 842))+1;	// 공백+1

				sprintf( szTemp, "%s", p);
				sprintf( p, "%s ", KMsg::Get(841));
				strncat( p, &szTemp[len], strlen(szTemp));

				// 외치기 아이템 확인
				BOOL bItemFlag = FALSE;
				for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
				{						
					CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
					// 뿔피리 == 513 뿔피리(PC방) == 514
					if( r.wIndex == 513 || 
						r.wIndex == 514
						) 
					{
						bItemFlag = TRUE;
						break;
					}
				}
				if( !bItemFlag)
				{
					KWindowCollector::MBox( 850, MB_OK);
					return FALSE;
				}
			} else if( strcmp( token( 0).c_str() , KMsg::Get( 844)) == 0) {
				// 전체 외치기(변환)
				char szTemp[MAX_PATH]={0,};
				int len = strlen( KMsg::Get( 844))+1;	// 공백+1

				sprintf( szTemp, "%s", p);
				sprintf( p, "%s ", KMsg::Get(843));
				strncat( p, &szTemp[len], strlen(szTemp)-len);

				// 전체 외치기 아이템 확인
				BOOL bItemFlag = FALSE;
				for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
				{				
					CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
					// 영혼의 뿔피리 == 515 영혼의 뿔피리(PC방) == 516
					// 유료아이템추가 
					if( r.wIndex == 515 || 
						r.wIndex == 516 || 
						//#ifdef DEF_2007_CRISMAS_OEN_071112                    
						r.wIndex == 1292 || // 영혼의 뿔피리 크리스마스 이벤트
						//#endif          
						r.wIndex == 1160) 
					{
						bItemFlag = TRUE;
						break;
					}
				}
				if( !bItemFlag)
				{
					KWindowCollector::MBox( 851, MB_OK);
					return FALSE;
				}
			} else if( strcmp( token( 0).c_str() , KMsg::Get( 841)) == 0) {
				// 외치기 아이템 확인
				BOOL bItemFlag = FALSE;
				for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
				{						
					CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
					// 뿔피리 == 513 뿔피리(PC방) == 514
					if( r.wIndex == 513 || r.wIndex == 514) 
					{
						bItemFlag = TRUE;
						break;
					}
				}
				if( !bItemFlag)
				{
					KWindowCollector::MBox( 850, MB_OK);
					return FALSE;
				}
			} else if( strcmp( token( 0).c_str() , KMsg::Get( 843)) == 0) {
				// 전체 외치기 아이템 확인
				BOOL bItemFlag = FALSE;
				for( DWORD i = 0; i < KMainCharInfo::m_vItemInfo.size(); ++i)
				{						
					CItemInfo& r = KMainCharInfo::m_vItemInfo[ i];
					// 영혼의 뿔피리 == 515 영혼의 뿔피리(PC방) == 516
					// 유료아이템추가 
					if( r.wIndex == 515 || r.wIndex == 516 || r.wIndex == 1160) 
					{
						bItemFlag = TRUE;
						break;
					}
				}
				if( !bItemFlag)
				{
					KWindowCollector::MBox( 851, MB_OK);
					return FALSE;
				}
			}else if( stricmp( token( 0).c_str(), KMsg::Get( 902)) == 0){
				// 친구등록				
				char buf[MAX_PATH]={0,};
				sprintf( buf, "%s", token( 1).c_str());

				if( strlen( buf) > LEN_PLAYERNAME)
					KGameSys::AddInfoMessage( KMsg::Get( 7), TEXTCOLOR_FAILED);   // 글자수
				else if( KFriendSystem::Chk_Friend( buf))
					KGameSys::AddInfoMessage( KMsg::Make( 891, buf).c_str(), TEXTCOLOR_FAILED);	// 이미 등록된 사람
				else if( KFriendSystem::Get_ListSize_Friend() >= 50)
					KGameSys::AddInfoMessage( KMsg::Make( 892, buf).c_str(), TEXTCOLOR_FAILED); // 등록가능한 인원수 제한에 걸림					
				else if( !strcmp( CGame_Character::m_Master->m_pCharaterName, buf))
					KGameSys::AddInfoMessage( KMsg::Get( 895), TEXTCOLOR_FAILED); // 자기자신은 등록 불가능							
				else
				{
                    KSocket::WritePacketAutoCrc(C2S_FRD, "bs", FRD_M_INSERT, buf);
				}
			}else if( stricmp( token( 0).c_str(), KMsg::Get( 903)) == 0){
				// 친구삭제				
				char buf[MAX_PATH]={0,};
				sprintf( buf, "%s", token( 1).c_str());

				int nPID = KFriendSystem::Get_FriendPID( buf);
				if( strlen( buf) > LEN_PLAYERNAME)
					KGameSys::AddInfoMessage( KMsg::Get( 7), TEXTCOLOR_FAILED);   // 글자수
				else if( nPID == -1)
					KGameSys::AddInfoMessage( KMsg::Make( 904, buf).c_str(), TEXTCOLOR_FAILED);	// 친구가 아님				
				else
				{
                    KSocket::WritePacketAutoCrc(C2S_FRD, "bbd", FRD_M_DELETE, 1, nPID);
				}
			}else if( stricmp( token( 0).c_str(), "/auto_battle") == 0){
				if( !strcmp( token( 1).c_str(), "0"))
					ReactBattleSystem::SetReactBattle( 0);
				else if( !strcmp( token( 1).c_str(), "1"))
					ReactBattleSystem::SetReactBattle( 1);
				else if( !strcmp( token( 1).c_str(), "2"))
					ReactBattleSystem::SetReactBattle( 2);

#ifdef _PARTY_CHATTING
			} else if( stricmp( token( 0).c_str(), "/clear") == 0){
				KGameSys::ChattingClear();
				KChattingSystem::ChattingClear();
				KChattingSystem::MessageClear();
#endif
#ifdef _DEBUG
			} else if( strncmp( p, "/config", 7) == 0)
			{
				std::string s = token( 1);
				if( stricmp( s.c_str(), "jobsystem") == 0) 
				{			
					XObjectDB::Load("jobsystem");
				}
				else if( stricmp( s.c_str(), "event") == 0) 
				{
					KMacro::m_CameraInfoMap.clear(); 
					XObjectDB::Load("event");
				}
#endif
			}
			return FALSE;
	}
};

namespace KSetting
{
	t_op op;
	bool m_bShowGroundEquipment = false;

	BOOL WaterReflect() { return ( op.m_nWaterEffect == 0); }

	void RestoreGammaTable() { SetGammaTable( 0);}
	void SetGammaTable( int nSetting)
	{
		float g = 1.0f;

		if (!g_pMyD3DApp->IsFullScreen() || !(XSystem::m_caps.Caps2 & D3DCAPS2_FULLSCREENGAMMA))
			return;

		//g_bOverBright = true;
		switch (nSetting)
		{
		case 0: g = 1.0f; 	break;
		case 1: g = 1.15f;	break;
		case 2: g = 1.3f; 	break;
		case 3: g = 1.45f;	break;
		case 4: g = 1.6f; 	break;
		}

		D3DGAMMARAMP table;
		for (int i = 0; i < 256; ++i)
		{
			int value = (int)(65535.0 * pow(i*((g_bOverBright ? 2.0 : 1.0)/255.0),1.0/g) + 0.5);
			if (value < 0)			value = 0;
			if (value > 65535)		value = 65535;

			table.red[ i] = table.green[ i] = table.blue[ i] = (WORD)value;
		}

		if (XSystem::m_caps.Caps2 & D3DCAPS2_CANCALIBRATEGAMMA)
			XSystem::m_pDevice->SetGammaRamp( 0, D3DSGR_CALIBRATE, &table);
		else
			XSystem::m_pDevice->SetGammaRamp( 0, D3DSGR_NO_CALIBRATION, &table);
	}

	//int m_nTextureLOD = 0;			// 0 상, 1 중, 2 하
	//int m_nWaterEffect = 0;			// 0 활성, 1 비활성
	//int m_nGrassRendering = 0;		// 0 활성, 1 비활성
	//int m_nShadow = 3;				// 0 상, 1 중, 2 하, 3 비활성
	//int m_nTerrain = 0;				// 0 상, 1 중, 2 하
	//int m_nGamma = 0;					// 0 기본
	//int m_nResolutionWidth = 1024;
	//int m_nResolutionHeight = 768;

	void WritePrivateProfileInt( LPCSTR app, LPCSTR key, int nValue, LPCSTR file) {
		static char buf[ MAX_PATH];
		itoa( nValue, buf, 10);
		WritePrivateProfileString( app, key, buf,file);
	}

	int m_nCharCount = 1000;
	int m_nMonsterCodeChangeDest = -1;
	int m_nMonsterCodeChangeSrc = -1;

	void ResetCharFOV() {
		switch( op.m_nCharFOV)
		{
		case 0: m_nCharCount = 500;  break; 
		case 1: m_nCharCount = 100;  break; 
		case 2: m_nCharCount = 40;	break;
		case 3: m_nCharCount = 20;	break;
		}
	}

	void Load()
	{
		m_bShowGroundEquipment = GetPrivateProfileInt("Visual", "SHOWGROUNDEQUIPMENT", 0, "./setting.ini") == 1;
		KSetting::op.m_nTextureLOD = GetPrivateProfileInt( "Visual", "TEXTURELOD", KSetting::op.m_nTextureLOD, "./setting.ini");
		KSetting::op.m_nWaterEffect = GetPrivateProfileInt( "Visual", "WATEREFFECT", KSetting::op.m_nWaterEffect, "./setting.ini");
		KSetting::op.m_nGrassRendering = GetPrivateProfileInt( "Visual", "GRASSRENDERING", KSetting::op.m_nGrassRendering, "./setting.ini");
		KSetting::op.m_nShadow = GetPrivateProfileInt( "Visual", "SHADOW", KSetting::op.m_nShadow, "./setting.ini");
		KSetting::op.m_nResolutionWidth = GetPrivateProfileInt( "Visual", "RESOLUTIONWIDTH", KSetting::op.m_nResolutionWidth, "./setting.ini");
		KSetting::op.m_nResolutionHeight = GetPrivateProfileInt( "Visual", "RESOLUTIONHEIGHT", KSetting::op.m_nResolutionHeight, "./setting.ini");
		KSetting::op.m_nTerrain = GetPrivateProfileInt( "Visual", "TERRAINLOD", KSetting::op.m_nTerrain, "./setting.ini");
		KSetting::op.m_nGamma = GetPrivateProfileInt( "Visual", "GAMMA", KSetting::op.m_nTerrain, "./setting.ini");
		KSetting::op.m_nCharFOV = GetPrivateProfileInt( "Visual", "CHARFOV", KSetting::op.m_nCharFOV, "./setting.ini");
		KSetting::op.m_nEffect = GetPrivateProfileInt( "Visual", "EFFECT", KSetting::op.m_nEffect, "./setting.ini");
		KSetting::op.m_nPostProcess = GetPrivateProfileInt( "Visual", "POSTPROCESS", KSetting::op.m_nPostProcess, "./setting.ini");
		KSetting::op.m_nPostProcessBrightness = GetPrivateProfileInt( "Visual", "POSTPROCESS_BRIGHTNESS", -1, "./setting.ini");
		if (KSetting::op.m_nPostProcessBrightness == -1)
		{
			KSetting::op.m_nPostProcessBrightness = 32;
			WritePrivateProfileInt( "Visual", "POSTPROCESS_BRIGHTNESS", KSetting::op.m_nPostProcessBrightness, "./setting.ini");
		}
		KSetting::op.m_nShowName = GetPrivateProfileInt( "Visual", "SHOWNAME", KSetting::op.m_nShowName, "./setting.ini");
		KSetting::op.m_nObjectLoadtype = GetPrivateProfileInt( "Visual", "OBJECTLOADTYPE", KSetting::op.m_nObjectLoadtype, "./setting.ini");
		KSetting::op.m_nHigh_Effect = GetPrivateProfileInt( "Visual", "HIGH_EFFECT", -1, "./setting.ini");
		if( KSetting::op.m_nHigh_Effect == -1) {
			KSetting::op.m_nHigh_Effect = 0;
			WritePrivateProfileInt( "Visual", "HIGH_EFFECT", KSetting::op.m_nHigh_Effect, "./setting.ini");
		}
		KSetting::op.m_nHigh_Effect2 = GetPrivateProfileInt( "Visual", "HIGH_EFFECT2", -1, "./setting.ini");
		if( KSetting::op.m_nHigh_Effect2 == -1) {
			KSetting::op.m_nHigh_Effect2 = 0;
			WritePrivateProfileInt( "Visual", "HIGH_EFFECT2", KSetting::op.m_nHigh_Effect2, "./setting.ini");
		}				

		KSetting::op.m_nEffectVolume = GetPrivateProfileInt( "SOUND", "EFFECT", KSetting::op.m_nEffectVolume, "./setting.ini");
		KSetting::op.m_nBgmVolume = GetPrivateProfileInt( "SOUND", "BGM", KSetting::op.m_nBgmVolume, "./setting.ini");

		KSetting::op.m_nSoundType = GetPrivateProfileInt( "SOUND", "SOUNDTYPE", KSetting::op.m_nSoundType, "./setting.ini");

		KSetting::op.m_nTip = GetPrivateProfileInt( "ETC", "TIP", KSetting::op.m_nTip, "./setting.ini");

		//		KSetting::op.m_nTip = GetPrivateProfileInt( "ETC", "GUIDE", KSetting::op.m_nGuide, "./setting.ini");	// sea 2006-02-09 초보자 가이드 기타 게임 설정에 추가분 

		KSetting::op.m_nChattingType = GetPrivateProfileInt( "ETC", "CHATTINGTYPE", KSetting::op.m_nChattingType, "./setting.ini");
		KSetting::op.m_nFilterOnOff = GetPrivateProfileInt( "ETC", "FILTERONOFF", -1, "./setting.ini");
		if( KSetting::op.m_nFilterOnOff == -1)	{
			KSetting::op.m_nFilterOnOff = 0;
			WritePrivateProfileInt( "ETC", "FILTERONOFF", KSetting::op.m_nFilterOnOff, "./setting.ini");
		}
		KSetting::op.m_nTrade_Refusal = GetPrivateProfileInt( "ETC", "TRADEREFUSAL", -1, "./setting.ini");
		KSetting::op.m_nParty_Refusal = GetPrivateProfileInt( "ETC", "PARTYREFUSAL", -1, "./setting.ini");
		KSetting::op.m_nPVP_Refusal = GetPrivateProfileInt( "ETC", "PVPREFUSAL", -1, "./setting.ini");
		if( KSetting::op.m_nTrade_Refusal == -1) {		
			KSetting::op.m_nTrade_Refusal = KSetting::op.m_nParty_Refusal = KSetting::op.m_nPVP_Refusal = 1;
		}

		KSetting::op.m_ShowHelmet = GetPrivateProfileInt( "ETC", "SHOWMELMET", -1, "./setting.ini");
		if( KSetting::op.m_ShowHelmet == -1)	{
			KSetting::op.m_ShowHelmet = 0;
			WritePrivateProfileInt( "ETC", "SHOWMELMET", KSetting::op.m_ShowHelmet, "./setting.ini");
		}



		if( !KSetting::op.m_nTrade_Refusal)
			KUset_bMsgAccept[0] = false;
		if( !KSetting::op.m_nParty_Refusal)
			KUset_bMsgAccept[1] = false;
		if( !KSetting::op.m_nPVP_Refusal)
			KUset_bMsgAccept[2] = false;

		KSetting::op.Validate();
		ResetCharFOV();
	}

	void Save()
	{
		WritePrivateProfileInt( "Visual", "TEXTURELOD", KSetting::op.m_nTextureLOD, "./setting.ini");
		WritePrivateProfileInt( "Visual", "WATEREFFECT", KSetting::op.m_nWaterEffect, "./setting.ini");
		WritePrivateProfileInt( "Visual", "GRASSRENDERING", KSetting::op.m_nGrassRendering, "./setting.ini");
		WritePrivateProfileInt( "Visual", "SHADOW", KSetting::op.m_nShadow, "./setting.ini");
		WritePrivateProfileInt( "Visual", "RESOLUTIONWIDTH", KSetting::op.m_nResolutionWidth, "./setting.ini");
		WritePrivateProfileInt( "Visual", "RESOLUTIONHEIGHT", KSetting::op.m_nResolutionHeight, "./setting.ini");
		WritePrivateProfileInt( "Visual", "TERRAINLOD", KSetting::op.m_nTerrain, "./setting.ini");
		WritePrivateProfileInt( "Visual", "GAMMA", KSetting::op.m_nGamma, "./setting.ini");
		WritePrivateProfileInt( "Visual", "CHARFOV", KSetting::op.m_nCharFOV, "./setting.ini");
		WritePrivateProfileInt( "Visual", "EFFECT", KSetting::op.m_nEffect, "./setting.ini");
		WritePrivateProfileInt( "Visual", "POSTPROCESS", KSetting::op.m_nPostProcess, "./setting.ini");
		WritePrivateProfileInt( "Visual", "POSTPROCESS_BRIGHTNESS", KSetting::op.m_nPostProcessBrightness, "./setting.ini");
		WritePrivateProfileInt( "Visual", "SHOWNAME", KSetting::op.m_nShowName, "./setting.ini");
		WritePrivateProfileInt( "Visual", "OBJECTLOADTYPE", KSetting::op.m_nObjectLoadtype, "./setting.ini");		

		WritePrivateProfileInt( "SOUND", "EFFECT", KSetting::op.m_nEffectVolume, "./setting.ini");
		WritePrivateProfileInt( "SOUND", "BGM", KSetting::op.m_nBgmVolume, "./setting.ini");

		WritePrivateProfileInt( "SOUND", "SOUNDTYPE", KSetting::op.m_nSoundType, "./setting.ini");

		WritePrivateProfileInt( "ETC", "TIP", KSetting::op.m_nTip, "./setting.ini");
		WritePrivateProfileInt( "ETC", "GUIDE", KSetting::op.m_nGuide, "./setting.ini");	// sea 2006-02-09 초보자 가이드 기타 게임 설정에 추가분 
		WritePrivateProfileInt( "ETC", "CHATTINGTYPE", KSetting::op.m_nChattingType, "./setting.ini");
		WritePrivateProfileInt( "ETC", "FILTERONOFF", KSetting::op.m_nFilterOnOff, "./setting.ini");

		WritePrivateProfileInt( "ETC", "TRADEREFUSAL", KSetting::op.m_nTrade_Refusal, "./setting.ini");
		WritePrivateProfileInt( "ETC", "PARTYREFUSAL", KSetting::op.m_nParty_Refusal, "./setting.ini");
		WritePrivateProfileInt( "ETC", "PVPREFUSAL", KSetting::op.m_nPVP_Refusal, "./setting.ini");
		WritePrivateProfileInt( "ETC", "SHOWMELMET", KSetting::op.m_ShowHelmet, "./setting.ini");


        XSoundSystem::PlayMusic("bgm003");
 	}

	void OnChangeOp( KSetting::t_op& rop) {

		HCURSOR hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));
		rop.Validate();

		// 감마
		if( op.m_nGamma != rop.m_nGamma) {		
			SetGammaTable( rop.m_nGamma);
			op.m_nGamma = rop.m_nGamma;
		}
		// 물효과
		if( op.m_nWaterEffect != rop.m_nWaterEffect) {
			op.m_nWaterEffect = rop.m_nWaterEffect;
			CWaterSystem::Reset();
		}

		// 풀효과
		op.m_nGrassRendering = rop.m_nGrassRendering;

		// 지형 LOD
		if( op.m_nTerrain != rop.m_nTerrain) {
			op.m_nTerrain = rop.m_nTerrain;
			Terrain::Reset();			
		}

		// TEXTURE LOD
		if( op.m_nTextureLOD != rop.m_nTextureLOD) {
			op.m_nTextureLOD = rop.m_nTextureLOD;
			XSystem::ResetAllTextureLOD();
		}

		// SHADOW
		if( op.m_nShadow != rop.m_nShadow) {
			op.m_nShadow = rop.m_nShadow;
			XSystem::ResetShadow();
		}

		// 캐릭터 시야
		if( op.m_nCharFOV != rop.m_nCharFOV) {
			op.m_nCharFOV = rop.m_nCharFOV;
			ResetCharFOV();
		}

		// Effect
		if( op.m_nEffect != rop.m_nEffect) {
			op.m_nEffect = rop.m_nEffect;


		}

		// Tip
		if( op.m_nTip != rop.m_nTip) {
			op.m_nTip = rop.m_nTip;
		}

		// 초보자 가이드 // sea 2006-02-09 초보자 가이드 기타 게임 설정에 추가분 
		if( op.m_nGuide != rop.m_nGuide) {	
			op.m_nGuide = rop.m_nGuide;
		}

		// ChattingType
		if( op.m_nChattingType != rop.m_nChattingType) {
			op.m_nChattingType = rop.m_nChattingType;
		}

		// FilterOnOff
		if( op.m_nFilterOnOff != rop.m_nFilterOnOff) {
			op.m_nFilterOnOff = rop.m_nFilterOnOff;
		}

		// Trade_Refusal
		if( op.m_nTrade_Refusal != rop.m_nTrade_Refusal) {
			op.m_nTrade_Refusal = rop.m_nTrade_Refusal;
		}

		// Party_Refusal
		if( op.m_nParty_Refusal != rop.m_nParty_Refusal) {
			op.m_nParty_Refusal = rop.m_nParty_Refusal;
		}

		// PVP_Refusal
		if( op.m_nPVP_Refusal != rop.m_nPVP_Refusal) {
			op.m_nPVP_Refusal = rop.m_nPVP_Refusal;
		}

		// ShowName
		if( op.m_nShowName != rop.m_nShowName) {
			op.m_nShowName = rop.m_nShowName;
		}

		// 동기/비동기
		if( op.m_nObjectLoadtype != rop.m_nObjectLoadtype) {
			op.m_nObjectLoadtype = rop.m_nObjectLoadtype;
		}

		// 블룸이펙트
		if( op.m_nPostProcess != rop.m_nPostProcess) {
			op.m_nPostProcess = rop.m_nPostProcess;
			g_pMyD3DApp->RestartPostProcess();
		}

		// 블룸이펙트
		if( op.m_nPostProcessBrightness != rop.m_nPostProcessBrightness) {
			op.m_nPostProcessBrightness = rop.m_nPostProcessBrightness;
		}

		// 효과음 배경음
		if( op.m_nEffectVolume != rop.m_nEffectVolume || op.m_nBgmVolume != rop.m_nBgmVolume
			|| op.m_nSoundType != rop.m_nSoundType) {
				XSoundSystem::Terminate();
				op.m_nEffectVolume = rop.m_nEffectVolume;
				op.m_nBgmVolume = rop.m_nBgmVolume;
				op.m_nSoundType = rop.m_nSoundType;
				XSoundSystem::Initialize(XSoundSystem::m_hWnd);
				XSoundSystem::SetPosition(XSystem::m_vCenter);
			}

			// 투구 착용 모습
			if( op.m_ShowHelmet != rop.m_ShowHelmet) {
				op.m_ShowHelmet = rop.m_ShowHelmet;
				KGameSys::ChangeHelmetOption();
			}


			SetCursor(hCursor);
	}

	void SetLowest(){ 
		// Visual
		op.m_nTextureLOD = 2;
		op.m_nWaterEffect = 1;
		op.m_nGrassRendering = 1;
		op.m_nShadow = 3;
		op.m_nTerrain = 2;
		op.m_nCharFOV = 3;
		op.m_nEffect = 2;
		op.m_nTip = 0;
		op.m_nShowName = 1;
		op.m_nObjectLoadtype = 0;
		op.m_nSoundType = 1;
		op.m_nChattingType = 0;
		op.m_nFilterOnOff = 0;

		op.m_nTrade_Refusal = 1;
		op.m_nParty_Refusal = 1;
		op.m_nPVP_Refusal = 1;
		op.m_ShowHelmet = 0;
		op.m_nShow_honorGrade = 0;

		op.Validate();
	}

};

namespace KPartySystem // DEF_S34_DIOB_080424_11
{
	t_party m_vParty;


	PartyMember* GetPartyMemberInfo( int id){
		t_party::iterator it = find( m_vParty.begin(), m_vParty.end(), id);
		if( it != m_vParty.end())
			return &(*it);

		return NULL;
	}

	BOOL ProcessPartyMessage( BYTE byType, char* p)
    {
		switch( byType)
        {
		case MSG_NORIGHTOFPARTYHEAD:
			KGameSys::AddInfoMessage( KMsg::Get( 240),TEXTCOLOR_INFOMSG);
			return TRUE;
		case MSG_JOINEDINPARTY:
			KGameSys::AddInfoMessage( KMsg::Get( 259),TEXTCOLOR_INFOMSG);
			return TRUE;
		case MSG_PARTYISFULL:
			KGameSys::AddInfoMessage( KMsg::Get( 244),TEXTCOLOR_INFOMSG);
			return TRUE;
		case MSG_LEFTPARTY:
			{
				KGameSys::AddInfoMessage( KMsg::Get( 250),TEXTCOLOR_INFOMSG);
				m_vParty.clear();
				std::vector< PartyMember>().swap( m_vParty);

				SAFE_FINDUPDATE( party);
                SAFE_FINDUPDATE( partysmall);
			}
			return TRUE;
		case MSG_EXILEDFROMPARTY:
			{
				KGameSys::AddInfoMessage( KMsg::Get( 245),TEXTCOLOR_INFOMSG);
				m_vParty.clear();
				std::vector< PartyMember>().swap( m_vParty);

				SAFE_FINDUPDATE( party);
				SAFE_FINDUPDATE( partysmall);
			}
			return TRUE;
		case MSG_BECOMEPARTYHEAD:
			KGameSys::AddInfoMessage( KMsg::Get( 246),TEXTCOLOR_INFOMSG);
			return TRUE;
		case MSG_ENDPARTY:
			{
				KGameSys::AddInfoMessage( KMsg::Get( 247),TEXTCOLOR_INFOMSG);
				m_vParty.clear();
				std::vector< PartyMember>().swap( m_vParty);

				SAFE_FINDUPDATE( party);
				SAFE_FINDUPDATE( partysmall);
			}
			return TRUE;
		case MSG_OFFLINE_OUTOFRANGE:
			KGameSys::AddInfoMessage( KMsg::Get( 257),TEXTCOLOR_INFOMSG);
			return TRUE;
		}

		return FALSE;
	}

	BOOL ProcessPartyMessageV( BYTE byType, char* p)
    {
		std::string s;
		switch( byType)
        {
		case MSG_JOINEDINPARTY:
			{
				p = UpdatePartyMember( p, TRUE);
				SAFE_FINDUPDATE( party);
				SAFE_FINDUPDATE( partysmall);
			}
			return TRUE;
		case MSG_LEFTPARTY:
		case MSG_EXILEDFROMPARTY:
			{
				int nID;
				p = ReadPacket( p, "d", &nID);
				t_party::iterator it = find( m_vParty.begin(), m_vParty.end(), nID);
				if( it != m_vParty.end()){
					KGameSys::AddInfoMessage( KMsg::Make( (byType == MSG_LEFTPARTY)?249:248, (*it).name.c_str() ).c_str(), TEXTCOLOR_INFOMSG);
					m_vParty.erase( it);
				}
				SAFE_FINDUPDATE( party);
				SAFE_FINDUPDATE( partysmall);
			}
			return TRUE;

		case MSG_REJECTJOINPARTY:
			{
				char* pName;
				p = ReadPacket( p, "s", &pName);
				KGameSys::AddInfoMessage( KMsg::Make( 242, pName).c_str(), TEXTCOLOR_INFOMSG);
			}
			return TRUE;
		case MSG_ASKJOINPARTY:
			{
				char* pName;
				p = ReadPacket( p, "s", &pName);
				KGameSys::AddInfoMessage( KMsg::Make( 256, pName).c_str(), TEXTCOLOR_INFOMSG);
			}
			return TRUE;
		case MSG_JOINEDINOTHERPARTY:
			{
				char* pName;
				p = ReadPacket( p, "s", &pName);
				KGameSys::AddInfoMessage( KMsg::Make( 239, pName).c_str(), TEXTCOLOR_INFOMSG);
			}
			return TRUE;
		}

		return FALSE;
	}
}

char* KPartySystem::UpdatePartyMember( char* p, BOOL bMessage)
{
	int nID;
	char* pName;
	BYTE byLevel, byClass;
	WORD wHpCur = 0, wHpMax = 0, wMpCur = 0, wMpMax = 0;

	p = ReadPacket( p, "dsbbww", &nID, &pName, &byClass, &byLevel, &wHpCur, &wHpMax );

	PartyMember* pMember = GetPartyMemberInfo( nID);

	if( pMember)
	{
		pMember->name = pName;
		pMember->hp = float( wHpCur) / float( wHpMax);
		pMember->job = byClass;

		std::strstream s;
		s << wHpCur << "/" << wHpMax << std::ends;
		pMember->szhp = s.str();

		pMember->level = byLevel;
	}
	else
	{
		if( bMessage
            )
			KGameSys::AddInfoMessage( KMsg::Make( 243, pName).c_str(), TEXTCOLOR_INFOMSG);

		m_vParty.push_back( PartyMember( nID, pName, byClass, byLevel, float( wHpCur) / float( wHpMax)));

		std::strstream s;
		s << wHpCur << "/" << wHpMax << std::ends;
		m_vParty[ m_vParty.size()-1].szhp = s.str();

		SAFE_FINDUPDATE( party);
		SAFE_FINDUPDATE( partysmall);
	}

	return p;
}

char* KPartySystem::UpdatePartyMemberPosition( char* p)
{
	int nID, x, y;
	p = ReadPacket( p, "ddd", &nID, &x, &y);
	PartyMember* pMember = GetPartyMemberInfo( nID);

	if( pMember){
		pMember->x = x;
		pMember->y = y;
	} 

	return p;
}

char* KPartySystem::UpdatePartyMemberInfo( char* p)
{
	int nID;
	BYTE byKind;
	p = ReadPacket( p, "db", &nID, &byKind);
	PartyMember* pMember = GetPartyMemberInfo( nID);

	if ( pMember )
	{
		switch( byKind )
		{
		case P_CURHP:
			{
				int cur, max;
				p = ReadPacket( p, "dd", &cur, &max);

				pMember->hp = float( cur) / float( max);
				std::strstream s;
				s << cur << "/" << max << std::ends;
				pMember->szhp = s.str();
			}
			break;
		case P_LEVEL:
			{
				int level;
				p = ReadPacket( p, "d", &level);
				pMember->level = level;

			}
			break;
		}

		SAFE_FINDUPDATE( party);
		SAFE_FINDUPDATE( partysmall);
	} 

	return p;
}

void KPartySystem::OnChangeCount()
{
	if ( m_vParty.empty()
        )
		KWindowCollector::CloseReservation( "partysmall");
	else
	{
		if( !KWindowCollector::Find( "partysmall"))
			KWindowCollector::Load( "partysmall");
	}
}


BOOL KPartySystem::IsParty()
{
	for( t_party::iterator it = m_vParty.begin(); it != m_vParty.end(); ++it) {
		if( it != m_vParty.end())
			return TRUE;
	}
	return FALSE;
}

BOOL KPartySystem::Chk_PartyMember( char* szName)
{
	for( t_party::iterator it = m_vParty.begin(); it != m_vParty.end(); ++it) {
		if( !strcmp( (*it).name.c_str(), szName))
			return TRUE;
	}
	return FALSE;
}

namespace KGuildSystem
{
	v_GuildMember	m_GuildMember;
	v_GuildMember	m_GuildMemberTemp;
	CGuildInfo		m_GuildInfo;	
	v_GuildAlliance m_GuildAlliance;
	v_GuildWarGID m_GuildWarGID;

	// 군주만 받는 정보 각 직급마다 '위임' 정보를 받는다
	char* SetAdminGuildInfo( char* p)
	{
		int nSubLeaderAble, nCenturionAble, nTenAble, nRegularAble, nTempAble;
		p=ReadPacket( p,
			"ddddd",
			&nSubLeaderAble,
			&nCenturionAble,
			&nTenAble,
			&nRegularAble, 
			&nTempAble);

		m_GuildInfo.m_nSubLeaderAble = nSubLeaderAble;
		m_GuildInfo.m_nCenturionAble = nCenturionAble;
		m_GuildInfo.m_nTenAble = nTenAble;
		m_GuildInfo.m_nRegularAble = nRegularAble;
		m_GuildInfo.m_nTempAble = nTempAble;		

		return p;
	}

	// 부 정보를 받는다.
	char* SetBasicGuildInfo( char* p)
	{
		BYTE byPenaltyLevel;
		int nPoint, nExp, nMoney, nFlag=0;

		p=ReadPacket( p, "bdddd", &byPenaltyLevel, &nPoint, &nExp, &nMoney, &nFlag);	

		m_GuildInfo.m_byPenaltyLevel = byPenaltyLevel;
		m_GuildInfo.m_nPoint = nPoint;
		m_GuildInfo.m_nExp = nExp;
		m_GuildInfo.m_nMoney = nMoney;
		m_GuildInfo.m_dwGuildflag = nFlag;

		KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildmain");
		if( pView)
			pView->UpdateData();

		return p;
	}

	// 부 구성원 정보를 받는다.
	char* InsertGuildMember( char* p)
	{
		int i;
		BYTE bySize;
		char* szName=NULL;
		int nGID=0;

		p=ReadPacket( p, "d", &nGID);
		KMainCharInfo::m_nGID = nGID;

		p=ReadPacket( p, "s", &szName);
		m_GuildInfo.m_strGuildName = szName;

		for( i=0; i<6; i++)
		{
			char* szClass=NULL;
			p=ReadPacket( p, "s", &szClass);
			if( !strcmp( szClass, ""))
			{
				m_GuildInfo.SetClass( 0, i, szClass);
			}
			else
			{
				m_GuildInfo.SetClass( 1, i, szClass);
			}
		}

		m_GuildMember.clear();
		p=ReadPacket( p, "b", &bySize);
		for(int i=0; i<bySize; i++)
		{
			char* szName=NULL;
			BYTE byClass;
			BYTE byLevel;
			p=ReadPacket( p, "sbb", &szName, &byClass, &byLevel);

			CGuildMember Gm;
			Gm.m_strName = szName;
			Gm.m_byClass = byClass;
			Gm.m_byLevel = byLevel;

			m_GuildMember.insert( m_GuildMember.end(), Gm);	

			// 내가 군주다
			if( !strcmp( szName, KMainCharInfo::m_szName.c_str()))
			{
				KMainCharInfo::m_nGuildClass = byClass;
				if( byClass == 1)
					KMainCharInfo::m_bGuildMaster = TRUE;
			}			
		}	
		Sort_InGuildMember( 0);
		SetMemberNumber();
        KSocket::WritePacketAutoCrc(C2S_GUILD, "b", G_BASICINFO);
		return p;
	}

	// 부 구성원 추가
	char* Conflux_InGuild( char* p)
	{
		char* szName=NULL;
		BYTE byLevel=0;
		p=ReadPacket( p, "sb", &szName, &byLevel);	

		CGuildMember Gm;
		Gm.m_strName = szName;
		Gm.m_byClass = 6;
		Gm.m_byLevel = byLevel;

		BOOL bFlag = TRUE;
		KGuildSystem::v_GuildMember::iterator it;
		for( it = KGuildSystem::m_GuildMember.begin(); it != KGuildSystem::m_GuildMember.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), Gm.m_strName.c_str()))
			{
				bFlag = FALSE;
				break;
			}
		}

		if( bFlag)
		{
			m_GuildMember.insert( m_GuildMember.end(), Gm);	
			Sort_InGuildMember( 0);
			SetMemberNumber();
		}

		KWindowCollector::MBox( KMsg::Make( 447, Gm.m_strName.c_str()).c_str(), MB_OK);

		return p;
	}

	// 부 직급명 변경
	char* TitleChange_InGuild( char* p)
	{
		char* szTitle=NULL;
		BYTE byClass=0;
		p=ReadPacket( p, "bs", &byClass, &szTitle);
		KGameSys::AddInfoMessage( KMsg::Make(463, KGuildSystem::m_GuildInfo.m_strClass[byClass-1].c_str(), szTitle).c_str(), TEXTCOLOR_INFOMSG);
		m_GuildInfo.SetClass( 1, byClass-1, szTitle);

		return p;
	}

	// 부 직급 변경(임명)
	char* ClassChange_InGuild( char* p)
	{
		char* szName=NULL;
		BYTE byClass=0;
		p=ReadPacket( p, "sb", &szName, &byClass);	

		for( KGuildSystem::v_GuildMember::iterator it = m_GuildMember.begin(); it != m_GuildMember.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), szName))
			{
				if( !strcmp( szName, KMainCharInfo::m_szName.c_str()))
					KMainCharInfo::m_nGuildClass = byClass;

				KMainCharInfo::m_nGuildClass = byClass;
				(*it).m_byClass = byClass;	
				KGameSys::AddInfoMessage( KMsg::Make(459, szName, KGuildSystem::m_GuildInfo.m_strClass[byClass-1].c_str()).c_str(), TEXTCOLOR_INFOMSG);				
				break;
			}
		}

		return p;
	}

	// 부 추방
	char* Banish_InGuild( char* p)
	{
		char* szName=NULL;		
		p=ReadPacket( p, "s", &szName);	

		for( KGuildSystem::v_GuildMember::iterator it = m_GuildMember.begin(); it != m_GuildMember.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), szName))
			{
				KWindowCollector::MBox( KMsg::Make( 453, szName).c_str(), MB_OK);

				if( !strcmp( (*it).m_strName.c_str(), KMainCharInfo::m_szName.c_str()))
				{
					m_GuildMember.clear();
					KMainCharInfo::m_bGuildMaster = FALSE;
					KMainCharInfo::m_nGID = 0;
					KGuildSystem::m_GuildInfo.m_strGuildName = "";
					KMainCharInfo::m_szGuildName = "";
					KMainCharInfo::m_szGuildClass = "";
					KMainCharInfo::m_nGuildClass = -1;
				}
				else
					KGuildSystem::m_GuildMember.erase( it);				

				break;
			}
		}
		SetMemberNumber();

		return p;
	}

	// 부 탈퇴
	char* Secession_InGuild( char* p)
	{
		char* szName=NULL;		
		p=ReadPacket( p, "s", &szName);	

		for( KGuildSystem::v_GuildMember::iterator it = m_GuildMember.begin(); it != m_GuildMember.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), szName))
			{
				KWindowCollector::MBox( KMsg::Make( 449, szName).c_str(), MB_OK);

				if( !strcmp( (*it).m_strName.c_str(), KMainCharInfo::m_szName.c_str()))
				{
					m_GuildMember.clear();
					KMainCharInfo::m_bGuildMaster = FALSE;
					KMainCharInfo::m_nGID = 0;
					KGuildSystem::m_GuildInfo.m_strGuildName = "";
					KMainCharInfo::m_szGuildName = "";
					KMainCharInfo::m_szGuildClass = "";
					KMainCharInfo::m_nGuildClass = -1;
				}
				else
					KGuildSystem::m_GuildMember.erase( it);

				break;
			}
		}
		SetMemberNumber();


		return p;
	}

	// 내가 탈퇴 당했다
	void Secession_IsMe_InGuild()
	{	
		m_GuildMember.clear();
		KMainCharInfo::m_bGuildMaster = FALSE;
		KMainCharInfo::m_nGID = 0;
		KGuildSystem::m_GuildInfo.m_strGuildName = "";
		KMainCharInfo::m_szGuildName = "";
		KMainCharInfo::m_szGuildClass = "";
		KMainCharInfo::m_nGuildClass = -1;

		KGuildSystem::m_GuildInfo.m_byPenaltyLevel = 0;
		KGuildSystem::m_GuildInfo.m_nPoint = 0;
		KGuildSystem::m_GuildInfo.m_nExp = 0;
		KGuildSystem::m_GuildInfo.m_nMemberNumber = 0;

		KWindowCollector::MBox( 450, MB_OK);
	}

	// 부 구성원의 접속 여부
	char* Connect_InGuild( char* p)
	{
		char* szName=NULL;		
		BYTE byLevel;									
		p=ReadPacket( p, "sb", &szName, &byLevel);

		for( KGuildSystem::v_GuildMember::iterator it = m_GuildMember.begin(); it != m_GuildMember.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), szName))
			{
				(*it).m_byLevel = byLevel;			
				KGameSys::AddInfoMessage( KMsg::Make( 427, szName).c_str(), TEXTCOLOR_GENERAL);					
				break;
			}
		}


		return p;
	}

	// 부 구성원의 종료 여부
	char* DisConnect_InGuild( char* p)
	{
		char* szName=NULL;												
		p=ReadPacket( p, "s", &szName);

		for( KGuildSystem::v_GuildMember::iterator it = m_GuildMember.begin(); it != m_GuildMember.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), szName))
			{
				(*it).m_byLevel = 0;				
				break;
			}
		}
		KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildname");
		if( pView )						
			pView->OnSetType( 8);

		if( m_GuildMember.size() > 0)
			KGameSys::AddInfoMessage( KMsg::Make( 428, szName).c_str(), TEXTCOLOR_GENERAL);
		else
			KGameSys::AddInfoMessage( KMsg::Make( 509, szName).c_str(), TEXTCOLOR_GENERAL);


		return p;
	}

	// 부 구성원 레벨 변경
	char* LevelUp_InGuild( char* p)
	{
		BYTE byLevel;
		char* szName=NULL;												
		p=ReadPacket( p, "bs", &byLevel, &szName);

		for( KGuildSystem::v_GuildMember::iterator it = m_GuildMember.begin(); it != m_GuildMember.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), szName))
			{
				(*it).m_byLevel = byLevel;
				break;
			}
		}

		return p;
	}

	BOOL SortChk(CGuildMember* fir, CGuildMember* sec) 
	{
		return (fir->m_byClass > sec->m_byClass)? TRUE : FALSE; 
	} 

	BOOL Chk_GuildSort_Level( CGuildMember s, CGuildMember e)
	{
		return s.m_byLevel > e.m_byLevel;
	}

	BOOL Chk_GuildSort_Class( CGuildMember s, CGuildMember e)
	{
		return s.m_byClass < e.m_byClass;
	}

	BOOL Chk_GuildSort_Login( CGuildMember s, CGuildMember e)
	{
		return s.m_byLevel > 0;
	}

	// 부 구성원 정보 Sort
	void Sort_InGuildMember( BYTE byType)
	{
		m_GuildMemberTemp.clear();
		std::vector< CGuildMember>().swap( m_GuildMemberTemp);

		if( byType == 0)
		{
			std::sort( m_GuildMember.begin(), m_GuildMember.end(), Chk_GuildSort_Class);
			return;
		}
		else if( byType == 1)
		{
			// 최고 레벨을 100으로 잡자
			std::sort( m_GuildMember.begin(), m_GuildMember.end(), Chk_GuildSort_Login);
			return;			
		}
		else if( byType == 2)
		{
			// 최고 레벨을 100으로 잡자
			std::sort( m_GuildMember.begin(), m_GuildMember.end(), Chk_GuildSort_Level);
			return;
		}
	}

	// 부 구성원 수
	void SetMemberNumber()
	{
		m_GuildInfo.m_nMemberNumber = m_GuildMember.size();
	}

	// 부 해체
	void GuildDissolution()
	{
		m_GuildMember.clear();
		KMainCharInfo::m_nGID = 0;
		KMainCharInfo::m_szGuildName = "";
		KMainCharInfo::m_szGuildClass = "";
		KMainCharInfo::m_bGuildMaster = FALSE;
		KMainCharInfo::m_nGuildClass = -1;

		if( CGame_Character::m_Master)
		{		
			CGameTarget* pTarget = CGame_Character::FindCharacter( CGame_Character::m_Master->m_CharaterID);
			if( pTarget)	
			{
				sprintf( pTarget->m_pCharaterGuildName, "");
				sprintf( pTarget->m_pCharaterGuildClassName, "");				
			}
		}
	}

	// 부에서 내 직급
	char* GetMyGuildClass()
	{
		for( KGuildSystem::v_GuildMember::iterator it = KGuildSystem::m_GuildMember.begin(); it != KGuildSystem::m_GuildMember.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), KMainCharInfo::m_szName.c_str()))						
				return (char*)KGuildSystem::m_GuildInfo.m_strClass[ (*it).m_byClass-1].c_str();			
		}	

		return NULL;
	}

	// 부 공지
	char* SetGuildNotice( char* p)
	{
		char* pInfoStr=NULL;												
		p=ReadPacket( p, "s", &pInfoStr);

		m_GuildInfo.m_strGuildNotice = pInfoStr;

		KHyperView* pView = (KHyperView*) KWindowCollector::Find( "guildnotice");
		if( pView )
			pView->UpdateData();

		return p;
	}

	// 부 구성원인지 확인
	BOOL Chk_GuildMember( char* szName)
	{
		for( v_GuildMember::iterator it = m_GuildMember.begin(); it != m_GuildMember.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), szName))						
				return TRUE;			
		}

		return FALSE;
	}

	// 부 구성원인지 확인(해당 클레스는 제외)
	int Chk_GuildMember_Case( char* szName, BYTE byClass)
	{
		for( v_GuildMember::iterator it = m_GuildMember.begin(); it != m_GuildMember.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), szName))
			{
				if( (*it).m_byClass != byClass)
					return 1;
				else
					return 0;
			}
		}

		return -1;
	}

	// 부 구성원 클래스 확인
	int Get_GuildMemberClass( char* szName)
	{
		for( v_GuildMember::iterator it = m_GuildMember.begin(); it != m_GuildMember.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), szName))						
				return (*it).m_byClass;			
		}

		return -1;
	}

	BOOL SetSelect_GuildMember( LPCTSTR szName)
	{
		for( v_GuildMember::iterator it = m_GuildMember.begin(); it != m_GuildMember.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), szName))						
			{
				(*it).m_bSel = !(*it).m_bSel;
				return TRUE;			
			}
		}

		return FALSE;
	}

	void SetSelectAll_GuildMember( BOOL bFlag)
	{
		for( v_GuildMember::iterator it = m_GuildMember.begin(); it != m_GuildMember.end(); ++it)
			(*it).m_bSel = bFlag;
	}

	// 부 동맹 받자
	char* InsertAllianceGuild( char* p)
	{
		BYTE bySize;
		int nDate;		

		p=ReadPacket( p, "d", &nDate);
		m_GuildInfo.m_nAllianceDate = nDate;

		p=ReadPacket( p, "b", &bySize);
		m_GuildAlliance.clear();
		std::vector< CGuildAlliance>().swap( m_GuildAlliance);

		for(int i=0; i<bySize; i++)
		{
			char* szGuildName=NULL;
			char* szMasterName=NULL;
			int nGID;
			p=ReadPacket( p, "dss", &nGID, &szGuildName, &szMasterName);

			CGuildAlliance Ga;
			Ga.m_nGID = nGID;
			Ga.m_strGuildName = szGuildName;
			Ga.m_strMasterName = szMasterName;		

			m_GuildAlliance.insert( m_GuildAlliance.end(), Ga);	
		}	

		m_GuildInfo.m_bAlliance = TRUE;

		return p;
	}

	// 부 동맹 추가
	char* AddAllianceGuild( char* p)
	{
		int nGID, nDate;
		char* szNameA=NULL;
		char* szNameB=NULL;
		char* szMasterName=NULL;
		p=ReadPacket( p, "sdssd", &szNameA, &nGID, &szNameB, &szMasterName, &nDate);

		BOOL bFlag = TRUE;
		for( v_GuildAlliance::iterator it = m_GuildAlliance.begin(); it != m_GuildAlliance.end(); ++it)
		{
			if( (*it).m_nGID == nGID)	
			{
				bFlag = FALSE;
				break;
			}
		}

		if( bFlag)
		{
			CGuildAlliance Ga;
			Ga.m_nGID = nGID;
			Ga.m_strGuildName = szNameB;
			Ga.m_strMasterName = szMasterName;		

			m_GuildAlliance.insert( m_GuildAlliance.end(), Ga);			
		}

		return p;
	}

	char* ChangeGuildName( char* p)
	{
		char* szName=NULL;
		p=ReadPacket( p, "s", &szName);

		CGame_Character::ChangeCharacter_GuildName( (char*)KGuildSystem::m_GuildInfo.m_strGuildName.c_str(), szName);

		KGuildSystem::m_GuildInfo.m_strGuildName = szName;
		KMainCharInfo::m_szGuildName = szName;

		if( CGame_Character::m_Master)		
			sprintf( CGame_Character::m_Master->m_pCharaterGuildName, "%s", szName);

		return p;
	}

	// 동맹부 인지 확인
	BOOL Chk_AllianceGuildMember( char* szName)
	{
		if( strlen( szName) <= 0)
			return FALSE;

		for( v_GuildAlliance::iterator it = m_GuildAlliance.begin(); it != m_GuildAlliance.end(); ++it)
		{
			if( !strcmp( (*it).m_strGuildName.c_str(), szName))						
				return TRUE;			
		}

		if( CGame_Character::m_Master)
		{
			if( !strcmp( CGame_Character::m_Master->m_pCharaterGuildName, szName))
				return TRUE;
		}

		return FALSE;
	}

	// 동맹부 인지 확인
	BOOL Chk_AllianceGuildMember_ID( int nGID)
	{
		for( v_GuildAlliance::iterator it = m_GuildAlliance.begin(); it != m_GuildAlliance.end(); ++it)
		{
			if( (*it).m_nGID == nGID)
				return TRUE;			
		}

		if( CGame_Character::m_Master)
		{
			if( CGame_Character::m_Master->m_dwGID == nGID)
				return TRUE;
		}

		return FALSE;
	}

	// 부 동맹 끝
	void AllianceGuild_Clear()
	{
		m_GuildAlliance.clear();
		std::vector< CGuildAlliance>().swap( m_GuildAlliance);

		m_GuildInfo.m_nAllianceDate = 0;
		m_GuildInfo.m_bAlliance = FALSE;
	}

	char* AddGuildWarGID( char* p)
	{
		m_GuildWarGID.clear();
		std::vector< int>().swap( m_GuildWarGID);

		int nCount;
		p=ReadPacket( p, "d", &nCount);
		for( ;nCount; nCount--)
		{
			int nGID=0;
			p=ReadPacket( p, "d", &nGID);
			m_GuildWarGID.push_back( nGID);
		}		

		return p;
	}

	BOOL Chk_GuildWarGID( int nGID)
	{
		for( v_GuildWarGID::iterator it = m_GuildWarGID.begin(); it != m_GuildWarGID.end(); ++it)
		{
			if( *it == nGID)
				return TRUE;			
		}

		return FALSE;
	}

	DWORD Get_GuildFlagInfo()
	{
		return m_GuildInfo.m_dwGuildflag;
	}

	void LinkPage( POINT pt, int nIndex)
	{
		KHyperView* pView = NULL;
		switch( nIndex)
		{
		case 1:
			{
				pView = (KHyperView*) KWindowCollector::Find( "guildmain");
				if( !pView ) 
					pView = (KHyperView*) KWindowCollector::Load( "guildmain");				
			}
			break;
		case 2:
			{
				pView = (KHyperView*) KWindowCollector::Find( "guildpeople");
				if( !pView ) 
					pView = (KHyperView*) KWindowCollector::Load( "guildpeople");					
			}
			break;
		case 3:
			{
				pView = (KHyperView*) KWindowCollector::Find( "guildalliance");
				if( !pView ) 
					pView = (KHyperView*) KWindowCollector::Load( "guildalliance");
			}
			break;
		case 4:
			{
				pView = (KHyperView*) KWindowCollector::Find( "guildcommission");
				if( !pView ) 
					pView = (KHyperView*) KWindowCollector::Load( "guildcommission");	
			}
			break;
		case 5:
			{
				pView = (KHyperView*) KWindowCollector::Find( "guildnotice");
				if( !pView )
					pView = (KHyperView*) KWindowCollector::Load( "guildnotice");
			}
			break;
		}

		if( pView)
		{
			pView->OnMove( pt);
			pView->UpdateData();
		}
	}
}

namespace KMasterSystem
{
	v_MasterList m_MasterList;
	v_MasterList m_MasterListTemp;
	std::string m_strMaterNoticeA;
	std::string m_strMaterNoticeB;

	char* Insert_MasterList( char* p)
	{
		m_MasterList.clear();
		std::vector< CMasterList>().swap( m_MasterList);

		if( p == NULL)
			return NULL;

		BYTE byCount;
		p = ReadPacket( p, "b", &byCount);

		for( int i=0; i<byCount; i++)
		{
			CMasterList MList;
			BYTE byType, byConnect;
			BYTE byJob=0, byLevel=0;
			int nPID;
			char* szName=NULL;

			p = ReadPacket( p, "bdsbbb", &byType, &nPID, &szName, &byConnect, &byJob, &byLevel);

			MList.m_byType = byType;
			MList.m_nPID = nPID;
			MList.m_strName = szName;
			MList.m_byConnect = byConnect;
			MList.m_byLevel = byLevel;
			MList.m_byJob = byJob;

			m_MasterList.insert( m_MasterList.end(), MList);
		}

		return p;
	}

	void Delete_MasterMember( char* szName)
	{
		for( v_MasterList::iterator it = m_MasterList.begin(); it != m_MasterList.end(); ++it)
		{
			if( (*it).m_strName.c_str() == szName)
			{
				m_MasterList.erase( it);
				break;
			}
		}

		KHyperView* pView = (KHyperView*) KWindowCollector::Find( "masterpeople");
		if( pView )
			pView->UpdateData();
	}

	BOOL Chk_MasterList_ID( int nPID)
	{
		for( v_MasterList::iterator it = m_MasterList.begin(); it != m_MasterList.end(); ++it)
		{
			if( (*it).m_nPID == nPID)
				return TRUE;
		}
		return FALSE;
	}

	BOOL Chk_MasterList_Name( char* szName)
	{
		for( v_MasterList::iterator it = m_MasterList.begin(); it != m_MasterList.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), szName))
				return TRUE;
		}
		return FALSE;
	}

	BOOL Chk_MasterList_Type( BYTE byType)
	{
		for( v_MasterList::iterator it = m_MasterList.begin(); it != m_MasterList.end(); ++it)
		{
			if( (*it).m_byType == byType)
				return TRUE;
		}
		return FALSE;
	}

	int Find_MasterList_PID( char* szName)
	{
		for( v_MasterList::iterator it = m_MasterList.begin(); it != m_MasterList.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), szName))
				return (*it).m_nPID;
		}

		return 0;
	}

	CMasterList* Find_MasterMember( char* szName)
	{		
		for( v_MasterList::iterator it = m_MasterList.begin(); it != m_MasterList.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), szName))			
				return &(*it);			
		}

		return NULL;
	}

	int Get_MasterMemberCount()
	{
		BOOL bMoney = FALSE;
		for( v_MasterList::iterator it = m_MasterList.begin(); it != m_MasterList.end(); ++it)
		{
			if( (*it).m_byType == 3)
			{
				bMoney = TRUE;
				break;
			}
		}
		if( bMoney)
			return ( m_MasterList.size()-1);

		return m_MasterList.size();
	}

	// 부 구성원 정보 Sort
	void Sort_InMasterMember( BYTE byType)
	{
		m_MasterListTemp.clear();
		std::vector< CMasterList>().swap( m_MasterListTemp);

		if( byType == 0)
		{
			for( int i=0; i<3; i++)
			{
				for( v_MasterList::iterator it = m_MasterList.begin(); it != m_MasterList.end(); ++it)
				{
					if( (*it).m_byJob == i)
					{
						CMasterList Mm = (*it);
						m_MasterListTemp.insert( m_MasterListTemp.end(), Mm);						
					}
				}
			}
		}
		else if( byType == 1)
		{	
			for( v_MasterList::iterator it = m_MasterList.begin(); it != m_MasterList.end(); ++it)
			{
				if( (*it).m_byConnect != 0)
				{
					CMasterList Mm = (*it);
					m_MasterListTemp.insert( m_MasterListTemp.end(), Mm);					
				}
			}

			for( v_MasterList::iterator it = m_MasterList.begin(); it != m_MasterList.end(); ++it)
			{
				if( (*it).m_byConnect == 0)
				{
					CMasterList Mm = (*it);	
					m_MasterListTemp.insert( m_MasterListTemp.end(), Mm);						
				}
			}			
		}
		else if( byType == 2)
		{
			// 최고 레벨을 100으로 잡자
			for( int i=100; i>=0; i--)
			{
				for( v_MasterList::iterator it = m_MasterList.begin(); it != m_MasterList.end(); ++it)
				{
					if( (*it).m_byLevel == i)
					{
						CMasterList Mm = (*it);
						m_MasterListTemp.insert( m_MasterListTemp.end(), Mm);						
					}
				}
			}
		}

		m_MasterList.clear();
		std::vector< CMasterList>().swap( m_MasterList);
		for( v_MasterList::iterator it = m_MasterListTemp.begin(); it != m_MasterListTemp.end(); ++it)
		{
			CMasterList Mm = (*it);
			m_MasterList.insert( m_MasterList.end(), Mm);
		}
	}

	void GetMasterList()
	{
        KSocket::WritePacketAutoCrc(C2S_MLM, "b", MLM_M_INFORELATION);  // 리스트 요청
        KSocket::WritePacketAutoCrc(C2S_MLM, "bb", MLM_M_GETMSG, 0);	// 내 공지
        KSocket::WritePacketAutoCrc(C2S_MLM, "bb", MLM_M_GETMSG, 1);	// 스승 공지

		KMasterSystem::m_strMaterNoticeA = "";							// 공지 초기화
		KMasterSystem::m_strMaterNoticeB = "";
		KMasterSystem::m_MasterList.clear();							// 리스트 Clear
		std::vector< KMasterSystem::CMasterList>().swap( KMasterSystem::m_MasterList);
	}

	char* SetMasterNotice( char* p)
	{
		BYTE byType;
		char* szNotice=NULL;
		p = ReadPacket( p, "bs", &byType, &szNotice);
		if( byType == 0)
			m_strMaterNoticeB = szNotice;
		else
			m_strMaterNoticeA = szNotice;

		KHyperView* pView = (KHyperView*) KWindowCollector::Find( "masternotice");
		if( pView)
			pView->UpdateData();

		return p;
	}

	void LinkPage( POINT pt, int nIndex)
	{
		KHyperView* pView = NULL;
		switch( nIndex)
		{
		case 1:
			{
				pView = (KHyperView*) KWindowCollector::Find( "masterpeople");
				if( !pView )
				{
					pView = (KHyperView*) KWindowCollector::Load( "masterpeople");
					pView->OnSetType( 3);
				}
				else
					pView->OnSetType( 3);
			} break;
		case 2:
			{
				pView = (KHyperView*) KWindowCollector::Find( "masterpeople");
				if( !pView )
				{
					pView = (KHyperView*) KWindowCollector::Load( "masterpeople");
					pView->OnSetType( 4);
				}
				else
					pView->OnSetType( 4);
			} break;
		case 3:
			{
				pView = (KHyperView*) KWindowCollector::Find( "masternotice");
				if( !pView )
				{
					pView = (KHyperView*) KWindowCollector::Load( "masternotice");
					pView->OnSetType( 0);
				}
				else
					pView->OnSetType( 0);

			} break;
		case 4:
			{
				pView = (KHyperView*) KWindowCollector::Find( "masternotice");
				if( !pView ) 
				{
					pView = (KHyperView*) KWindowCollector::Load( "masternotice");
					pView->OnSetType( 1);
				}
				else
					pView->OnSetType( 1);

			} break;
		case 5:
			{
				pView = (KHyperView*) KWindowCollector::Find( "masterkick");
				if( !pView )
					pView = (KHyperView*) KWindowCollector::Load( "masterkick");
			} break;
		}

		if( pView)
		{
			pView->OnMove( pt);
			pView->UpdateData();
		}
	}
}


namespace KWorldMapSystem
{
	CTexture*	m_pTexture = NULL;
	int nX = 0;
	int nY = 88;

	void InitWorldMap()
	{
		XSystem::SetPath( 0, "");
		char szFileName[MAX_PATH];
		if( KGameSys::m_nACP == 949)
			sprintf( szFileName, "Data\\HyperText\\MiniMap\\worldmap.GTX");
		else if( KGameSys::m_nACP == 936 || KGameSys::m_nACP == 950)
			sprintf( szFileName, "Data\\HyperText\\MiniMap\\worldmap-C.GTX");
		else
			sprintf( szFileName, "Data\\HyperText\\MiniMap\\worldmap-E.GTX");

		m_pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);
	}

	void WorldMapTexturClear()
	{	
		SAFE_RELEASE( m_pTexture);
	}

	void DrawWorldMap()
	{
		CTexture*	pTexture = m_pTexture;

		FillRectWithD3D( 
			0.0f,
			0.0f,
			float( KWindowCollector::GetViewWidth()),
			float( KWindowCollector::GetViewHeight()),
			D3DCOLOR_ARGB( 120, 255, 255, 255),			
			pTexture->m_pTexture);	
	}
}

namespace KMiniMapSystem
{

	class CMinimapTile
	{
	public:
		CMinimapTile() : m_pTexture( NULL){}
		~CMinimapTile() {}

		CTexture*	m_pTexture;
		RECT		m_rc;
	};

	typedef std::vector< CMinimapTile> v_MiniMapTile;
	v_MiniMapTile m_MMapTile;
	v_MiniMapTile m_MMapTile_EX;
	std::string m_strMapName;
	int m_nSizeX;
	int m_nSizeY;
	int m_nTileWidht;
	int m_nTileHeight;
	int m_nMap_left;
	int m_nMap_bottom;
	int m_nCorrection;
	BOOL m_bDungeon;

	void MiniMapTexturClear()
	{		
		v_MiniMapTile::iterator it;
		for( it = m_MMapTile.begin(); it != m_MMapTile.end(); ++it)		
			SAFE_RELEASE( (*it).m_pTexture);

		for( it = m_MMapTile_EX.begin(); it != m_MMapTile_EX.end(); ++it)		
			SAFE_RELEASE( (*it).m_pTexture);

		m_MMapTile.clear();
		std::vector< CMinimapTile>().swap( m_MMapTile);

		m_MMapTile_EX.clear();
		std::vector< CMinimapTile>().swap( m_MMapTile_EX);
	}

	void MiniMapEXTexturClear()
	{		
		for( v_MiniMapTile::iterator it = m_MMapTile_EX.begin(); it != m_MMapTile_EX.end(); ++it)		
			SAFE_RELEASE( (*it).m_pTexture);

		m_MMapTile_EX.clear();
		std::vector< CMinimapTile>().swap( m_MMapTile_EX);
	}

	void InitMiniMap()
	{
		// 기본 미니맵(월드)을 가져오자.
		m_strMapName = "";		
		SetMiniMapInfo( m_strMapName.c_str());

		m_MMapTile.clear();
		std::vector< CMinimapTile>().swap( m_MMapTile);

		int X=0, Y=0;

		// 켄신 수정전
		XSystem::SetPath( 0, "");
		for( int i=0; ; i++)
		{
			CMinimapTile MMT;
			char szFileName[MAX_PATH];

			if( KGameSys::m_nACP == 949)
				sprintf( szFileName, "Data\\HyperText\\MiniMap\\minimap_n_%03d.GTX", i);
			else if( KGameSys::m_nACP == 950 || KGameSys::m_nACP == 936)
				sprintf( szFileName, "Data\\HyperText\\MiniMap\\c\\minimap_n_c_%03d.GTX", i);
			else
				sprintf( szFileName, "Data\\HyperText\\MiniMap\\e\\minimap_n_e_%03d.GTX", i);

			MMT.m_pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);	

			if( MMT.m_pTexture && !strcmp( MMT.m_pTexture->m_szName, szFileName))
			{				
				MMT.m_rc.left = X;
				MMT.m_rc.top = Y;
				MMT.m_rc.right = MMT.m_rc.left + m_nTileWidht;
				MMT.m_rc.bottom = MMT.m_rc.top + m_nTileHeight;

				X = MMT.m_rc.right;
				if (X >= m_nSizeX)
				{
					X = 0;
					Y += m_nTileHeight;
				}	
				m_MMapTile.insert( m_MMapTile.end(), MMT);
			}
			else
			{
				SAFE_RELEASE( MMT.m_pTexture);
				break;
			}

		}
	}

	void InitMiniMapEX( LPCTSTR lpMapName)
	{
		// 던전용 미니맵을 가져오자.
		m_MMapTile_EX.clear();
		std::vector< CMinimapTile>().swap( m_MMapTile_EX);

		int X=0, Y=0;
		XSystem::SetPath( 0, "");
		for( int i=0; ; i++)
		{
			CMinimapTile MMT;
			char szFileName[MAX_PATH];

			sprintf( szFileName, "Data\\HyperText\\MiniMap\\minimap_Dungeon_%s_%03d.GTX", lpMapName, i);

			// 미니맵용 텍스처 로드
			MMT.m_pTexture = CTexture::Load( szFileName, CTexture::NO_MIPMAP);	
			if( MMT.m_pTexture && !strcmp( MMT.m_pTexture->m_szName, szFileName))
			{
				MMT.m_rc.left = X;
				MMT.m_rc.top = Y;
				MMT.m_rc.right = MMT.m_rc.left + m_nTileWidht;
				MMT.m_rc.bottom = MMT.m_rc.top + m_nTileHeight;

				X = MMT.m_rc.right;
				if (X >= m_nSizeX)
				{
					X = 0;
					Y += m_nTileHeight;
				}		

				m_MMapTile_EX.insert( m_MMapTile_EX.end(), MMT);
			}
			else
			{
				SAFE_RELEASE( MMT.m_pTexture);
				break;
			}		
		}		
	}

	void SetMiniMapInfo( LPCTSTR lpMapName)
	{	
		// 맵 변경용 변수
		BOOL bChange=FALSE;

		// 넘겨진 맵 이름이 가지고 있는 맵과 다르다면 변경 시킨다. 던전 일 때 일듯
		if( strcmp( m_strMapName.c_str(), lpMapName))
		{
			bChange = TRUE;
			MiniMapEXTexturClear();
		}

		// 새로운 미니맵 정보를 가져오자.
		KMacro::CMiniMapSize* mmSize = KMacro::FindMiniMapSize( lpMapName);

		// 미니맵 정보 삽입
		if( mmSize != NULL)
		{
			m_strMapName = lpMapName;

			m_nSizeX = mmSize->m_nSizeX;
			m_nSizeY = mmSize->m_nSizeY;
			m_nTileWidht = mmSize->m_nTileWidht;
			m_nTileHeight = mmSize->m_nTileHeight;
			m_nMap_left = mmSize->m_nMap_left;
			m_nMap_bottom = mmSize->m_nMap_bottom;
			m_nCorrection = mmSize->m_nCorrection;
		}	

		// 미내맵 정보의 던전 유무 확인
		// 이름이 있다면 던전이다.
		if( strlen( lpMapName) > 0)
			m_bDungeon = TRUE;
		else
			m_bDungeon = FALSE;

		if( bChange)
		{
			// 만약 바뀐 맵이 던전이면 새로운 미니맵을 불러와 셋팅하자
			if( strlen( m_strMapName.c_str()) > 0)
				InitMiniMapEX( m_strMapName.c_str());
		}

		// 내 위치가 바뀌었으니 미니맵에 내 위치를 갱신한다.
		KHyperView* pView = ( KHyperView*)( KWindowCollector::Find( "map") );
		if ( pView )
		{
			pView->InvalidateRect();
		}
		else
		{
			pView = ( KHyperView*)( KWindowCollector::Find( "map2") );
			if ( pView )
			{
				pView->InvalidateRect();
			}
		}
	}

	/**
	*  가지고 있는 미니맵 정보로 미니맵을 화면에 출력
		* \param rcViewr 현재 미니맵을 뿌려야 하는 영역
		* \param x 캐릭터의 현재 미니맵상의 위치X(미니맵 좌표임, 일반 클라이언트나 서버 좌표 아님 주의)
		* \param y 캐릭터의 현재 미니맵상의 위치Y(미니맵 좌표임, 일반 클라이언트나 서버 좌표 아님 주의)
		* \param byZoom 미니맵 줌 상태
		*/
		void DrawMiniMap( RECT rcViewr, int x, int y, BYTE byZoom)
	{
		// 이게 뭐야...~_~ 나중에 꼭 바꾸자... 지금은 시간이 없다...

		int ntest = m_nSizeY;

		y = m_nSizeY * byZoom - y;
		v_MiniMapTile::iterator it;
		if( !m_bDungeon)		it = m_MMapTile.begin();
		else					it = m_MMapTile_EX.begin();

		RECT rc;
		rc.left = x - (rcViewr.right - rcViewr.left)/2;
		rc.right = x + (rcViewr.right - rcViewr.left)/2;
		rc.top = y - (rcViewr.bottom - rcViewr.top)/2;
		rc.bottom = y + (rcViewr.bottom - rcViewr.top)/2;

		//if( rc.left <= 0)		rc.left = 0;
		//if( rc.right <= rcViewr.right - rcViewr.left)	rc.right = rcViewr.right - rcViewr.left;
		//if( rc.top <= 0)		rc.top = 0;
		//if( rc.bottom <= rcViewr.bottom - rcViewr.top)	rc.bottom = rcViewr.bottom - rcViewr.top;

		if( rc.right - rc.left < rcViewr.right - rcViewr.left)	rc.left -= (rcViewr.right - rcViewr.left)-(rc.right - rc.left);
		if( rc.bottom - rc.top < rcViewr.bottom - rcViewr.top)	rc.top -= (rcViewr.bottom - rcViewr.top)-(rc.bottom - rc.top);

		for( int nTest = 0; ;nTest++, ++it)
		{
			if( !m_bDungeon && it == m_MMapTile.end())
				break;
			else if( m_bDungeon &&it == m_MMapTile_EX.end())
				break;

			CTexture* pTexture = (*it).m_pTexture;

			RECT rcDraw = rcViewr;
			RECT rcTemp = (*it).m_rc;
			rcTemp.left = rcTemp.left*byZoom;
			rcTemp.right = rcTemp.right*byZoom;
			rcTemp.top = rcTemp.top*byZoom;
			rcTemp.bottom = rcTemp.bottom*byZoom;

			if( rcTemp.right < rc.left || rcTemp.bottom < rc.top ||
				rcTemp.left > rc.right || rcTemp.top > rc.bottom)
			{
				;// 화면에 없음				
			}
			else
			{
				// 타일이 미니맵 창보다 왼쪽에 걸쳐 있는지 오른쪽에 걸쳐 있는지 확인해서
				// 그에 맞게 위치를 수정한다.
				if( rcTemp.left <= rc.left && rcTemp.right < rc.right)
					rcDraw.right = rcViewr.left + (rcTemp.right - rc.left);
				if( rcTemp.left >= rc.left && rcTemp.right > rc.right)
					rcDraw.left = rcViewr.right - (rc.right - rcTemp.left);

				if( rcTemp.left >= rc.left && rcTemp.right <= rc.right)
				{
					rcDraw.right = rcViewr.left + (rcTemp.right - rc.left);
					rcDraw.left = rcViewr.right - (rc.right - rcTemp.left);
				}

				// 타일이 미니맵 창보다 위쪽에 걸쳐 있는지 아래쪽에 걸쳐 있는지 확인해서
				// 그에 맞게 위치를 수정한다.
				if( rcTemp.top <= rc.top && rcTemp.bottom < rc.bottom)
					rcDraw.bottom = rcViewr.top + (rcTemp.bottom - rc.top);

				if( rcTemp.top >= rc.top && rcTemp.bottom > rc.bottom)
					rcDraw.top = rcViewr.bottom - (rc.bottom - rcTemp.top);

				if( rcTemp.top >= rc.top && rcTemp.bottom <= rc.bottom)
				{
					rcDraw.bottom = rcViewr.top + (rcTemp.bottom - rc.top);
					rcDraw.top = rcViewr.bottom - (rc.bottom - rcTemp.top);
				}

				RECT rcTv;
				if( rc.left > rcTemp.left)				rcTv.left = (rc.left - rcTemp.left);
				else if( rc.left <= rcTemp.left)			rcTv.left = 0;

				if( rc.right < rcTemp.right)			rcTv.right = ( rc.right - rcTemp.left);
				else if( rc.right >= rcTemp.right)		rcTv.right = 1;


				if( rc.top > rcTemp.top)				rcTv.top = (rc.top - rcTemp.top);
				else if( rc.top <= rcTemp.top)			rcTv.top = 0;	

				if( rc.bottom < rcTemp.bottom)			rcTv.bottom = ( rc.bottom - rcTemp.top);
				else if( rc.bottom >= rcTemp.bottom)	rcTv.bottom = 1;

				//
				float fLeft=0.0f, fTop=0.0f, fRight=0.0f, fBottom=0.0f;
				if( rcTv.left != 0)		fLeft = ((float)rcTv.left * (float)( 100.0f/(float)( rcTemp.right - rcTemp.left)))/100.0f;
				else					fLeft = 0.0f;

				if( rcTv.right != 1)	fRight = ((float)rcTv.right * (float)( 100.0f/(float)( rcTemp.right - rcTemp.left)))/100.0f;
				else					fRight = 1.0f;

				if( rcTv.top != 0)		fTop = ((float)rcTv.top * (float)( 100.0f/(float)( rcTemp.bottom - rcTemp.top)))/100.0f;
				else					fTop = 0.0f;

				if( rcTv.bottom != 1)	fBottom = ((float)rcTv.bottom * (float)( 100.0f/(float)( rcTemp.bottom - rcTemp.top)))/100.0f;
				else					fBottom  = 1.0f;

				FillRectClipWithD3D( 
					(float)rcDraw.left,
					(float)rcDraw.top,
					(float)rcDraw.right+1.0f,
					(float)rcDraw.bottom,
					(float)fLeft,
					(float)fTop,
					(float)fRight,
					(float)fBottom,
					D3DCOLOR_ARGB( 255, 255, 255, 255),
					pTexture->m_pTexture);
			}
		}
	}
}


namespace KChattingSystem
{
	t_table	m_vTable[MAX_CHATTING_OPTION]=
	{ 
		"c_common", true,	"c_party", true,	"c_guild", true,	"c_ear", true,	"c_ally", true,	"c_classmate", true,	"c_pupil", true, "c_shout", true, 
			"p_common", false,	"p_party", true,	"p_guild", false,	"p_ear", true,	"p_ally", true,	"p_classmate", true,	"p_pupil", true, "p_shout", true, 
			"g_common", false,	"g_party", false,	"g_guild", true,	"g_ear", true,	"g_ally", true,	"g_classmate", true,	"g_pupil", true, "g_shout", true, 

			"a_common", false,	"a_party", false,	"a_guild", true,	"a_ear", true,	"a_ally", true,	"a_classmate", false,	"a_pupil", false, "a_shout", true, 
			"cm_common", false,	"cm_party", false,	"cm_guild", false,	"cm_ear", true,	"cm_ally", false,"cm_classmate", true,	"cm_pupil", false,"cm_shout", true, 
			"pp_common", false,	"pp_party", false,	"pp_guild", false,	"pp_ear", true,	"pp_ally", false,"pp_classmate", false,	"pp_pupil", true, "pp_shout", true, 
	};

	t_table	m_vMessageTable[MAX_MESSAGE_OPTION]=
	{ 
		"msg_damage", true,		"msg_skill", true,
			"msg_hp", true,			"msg_mp", true,			"msg_rage", true,	"msg_exp", true, "msg_transformexp", true,
			"msg_itemuse", true,	"msg_itemget", true,
	};

	t_table	m_vTable_default[MAX_CHATTING_OPTION];
	t_table	m_vMessageTable_default[MAX_MESSAGE_OPTION];

	t_chattinglist m_chattinglist[CHATTING_TYPE_COUNT];
	t_chattinglist m_Messagelist;

	void LoadSetting()
	{
		int i;
		int n = KChattingSystem::MAX_CHATTING_OPTION;
		for( i = 0; i < n; ++i)
		{
			m_vTable_default[i] = m_vTable[i];
			m_vTable[ i].check = ( 1 == GetPrivateProfileInt( KMainCharInfo::m_szName.c_str(), KChattingSystem::m_vTable[ i].name, KChattingSystem::m_vTable[ i].check, "./setting.ini"));		
		}

		n = KChattingSystem::MAX_MESSAGE_OPTION;
		for( i = 0; i < n; ++i)
		{
			m_vMessageTable_default[i] = m_vMessageTable[i];
			m_vMessageTable[ i].check = ( 1 == GetPrivateProfileInt( KMainCharInfo::m_szName.c_str(), KChattingSystem::m_vMessageTable[ i].name, KChattingSystem::m_vMessageTable[ i].check, "./setting.ini"));
			KGameSys::m_bShowMsg[ i] = m_vMessageTable[ i].check;
		}
	}

	void DefaultSetting( BYTE byType)
	{
		if( byType == 0)
		{
			int n = KChattingSystem::MAX_CHATTING_OPTION;
			for( int i = 0; i < n; ++i)
				m_vTable[i] = m_vTable_default[i];
		}
		else if( byType == 1)
		{
			int n = KChattingSystem::MAX_MESSAGE_OPTION;
			for( int i = 0; i < n; ++i)
				m_vMessageTable[i] = m_vMessageTable_default[i];
		}
	}

	BOOL AddLine( int nPage, int offset, LPCSTR pChatting, int nColor)
	{
		BOOL bAddLine=FALSE;
		for( int i=0; i<CHATTING_TYPE_COUNT; i++)
		{
			// 각 창마다 해당 메세지 종류가 체크 되어 있는지 확인한다.
			if( m_vTable[ CHATTING_TYPE_NUM*i + offset].check){
				m_chattinglist[ i].push_back( CListString( pChatting, nColor));
				if( int ( m_chattinglist[ i].size() ) > 100)
					m_chattinglist[ i].erase( m_chattinglist[ i].begin());

				if( nPage == i)	bAddLine = TRUE;
			}		
		}
		return bAddLine;
	}

	void GetLastLine( int nPage, LPCTSTR &szText, int &nColor)
	{
		t_chattinglist::iterator it = m_chattinglist[ nPage].end();
		--it;

		szText = (*it).GetText();
		nColor = (*it).GetColor();
	}

	int GetLineCount( int nPage)
	{
		return m_chattinglist[ nPage].size();
	}

	void AddChattingString( int nPage)
	{
		for( t_chattinglist::iterator it = m_chattinglist[ nPage].begin(); it != m_chattinglist[ nPage].end(); ++it)
			KGameSys::AddChattingString( (*it).GetText(), (*it).GetColor());
	}

	void AddMessage( LPCSTR pChatting, int nColor)
	{
		m_Messagelist.push_back( CListString( pChatting, nColor));
		if( int ( m_Messagelist.size() ) > 50)
			m_Messagelist.erase( m_Messagelist.begin());
	}

	void AddMessageString()
	{
		for( t_chattinglist::iterator it = m_Messagelist.begin(); it != m_Messagelist.end(); ++it)
			KGameSys::AddMessageString( (*it).GetText(), (*it).GetColor());
	}

	void GetLastLine_Msg( LPCTSTR &szText, int &nColor)
	{
		t_chattinglist::iterator it = m_Messagelist.end();
		--it;

		szText = (*it).GetText();
		nColor = (*it).GetColor();
	}

	void ChattingClear()
	{
		for(int i=0; i<CHATTING_TYPE_COUNT; i++)
		{
			m_chattinglist[i].clear();
			std::vector< CListString>().swap( m_chattinglist[i]);
		}
	}
	void MessageClear()
	{
		m_Messagelist.clear();
		std::vector< CListString>().swap( m_Messagelist);
	}
}

namespace KBStateSystem
{
	t_BStateInfo m_BStateInfo;


	void Insert_BState( __int64 n64BState, int sec)
	{
		CBStateInfo BSI;
		BSI.m_n64BState	= n64BState;

		// 타입이 0 이면 시간단위 툴팁에 출력을
		// 타입이 1 이면 개수를 툴팁에 출력
		// 기본적으로 0 이므로 특별한 일 없으며 건들 필요 없다.
		BSI.m_byType = GetType_BState(n64BState);

		// 버프 지속 타입(시간, 개수)
		if (BSI.m_byType == 0)
		{
				BSI.m_n64Time = (sec*1000)+GetTickCount();

		}
		else if (
			BSI.m_byType == 1 
			)
		{
			// 개수를 저장
			BSI.m_n64Time = sec;
		}


		//////////////////////////////////////////////////////////////////////////
		// 같은 버프가 있으면 갱신한다.

		BOOL bFlag = FALSE;
		for (t_BStateInfo::iterator it = m_BStateInfo.begin(); it != m_BStateInfo.end(); ++it)
		{
			if( (*it).m_n64BState == n64BState)
			{
				// 남은 시간이 입력된 시간보다 많다면
				if( (*it).m_n64Time > BSI.m_n64Time)
				{
					switch( n64BState)
					{
					case CBS_PAY_PERFECTDEF:
						KGameSys::AddInfoMessage( KMsg::Get( 950), TEXTCOLOR_INFOMSG);
						break;
					case CBS_PAY_DRAINHP:
						KGameSys::AddInfoMessage( KMsg::Get( 951), TEXTCOLOR_INFOMSG);
						break;
					}
				}

				(*it).m_n64Time	= BSI.m_n64Time;
				(*it).m_byType	= BSI.m_byType;
				bFlag = TRUE;
				break;
			}
		}


		//////////////////////////////////////////////////////////////////////////
		// 출력 메시지 정의 앞으로 이부분은 사용하지 않는다. 아래는 기존것을 유지하기 위한

		if (!bFlag)
		{
			int nMsg=-1;
			if (BSI.m_n64BState & CBS_CUTEXPHALF)		nMsg = 628;
			if (BSI.m_n64BState & CBS_KILLEDNOCOUNT)	nMsg = 629;

			if (nMsg != -1)
				KGameSys::AddInfoMessage(KMsg::Make( 127, KMsg::Get( nMsg)).c_str(), TEXTCOLOR_BLUE);

			m_BStateInfo.insert(m_BStateInfo.end(), BSI);
		}

		//////////////////////////////////////////////////////////////////////////
		// 캐릭터 정보창이 열려있으면 업데이트하자

		KHyperView* pView = (KHyperView*) KWindowCollector::Find("info");
		if (pView)
			pView->OnSetType(0);

		// 시작시 화면에 표시하는 CBS도 있다.
		if (BSI.m_n64BState & CBS_PKPENALTY)
			KGameSys::InsertBuff(0, 0, 0, 0, n64BState, 18);	// 자객 시스템 디 버프
		else 
			KGameSys::InsertBuff(0, 0, n64BState, 0, 0, 9);

	}


	void Delete_BState(__int64 n64BState)
	{
		__int64 time = 0;

		for( t_BStateInfo::iterator it = m_BStateInfo.begin(); it != m_BStateInfo.end(); ++it)
		{
			if( (*it).m_n64BState == n64BState)
			{
				time = it->m_n64Time;
				m_BStateInfo.erase( it);
				break;
			}
		}

		// 캐릭터 정보창이 열려있으면 정보창에서 삭제
		KHyperView* pView = (KHyperView*) KWindowCollector::Find( "info");
		if( pView)
			pView->OnSetType( 0);

		KGameSys::InsertBuff( 0, 0, n64BState, 0, 0, 10);
	}

	// 해당 버프타입에서 버프인덱스를 리턴하지 않으면 표시가 안될거다
	int GetBuffIndex( __int64 n64BState, BYTE byGetType, __int64 extension_)
	{
		int nIndex = 0;

		// 캐릭터 정보창에서 버프 인덱스를 호출하면...
		if( byGetType == CHARINFO)
		{
			switch( n64BState)
			{
			case CBS_PCROOM:		nIndex = 0;		break;
			case CBS_EXPADD130:		nIndex = 42;	break;		// 경험치 습득
			case CBS_MONEYADD120:	nIndex = 43;	break;		// 돈 습득
			case CBS_FISHADD200:	nIndex = 41;	break;		// 통발
			case CBS_LUCKYKEY:		nIndex = 107;	break;		// 행운의 열쇠
			case CBS_LUCKYSTONE2:	nIndex = 109;	break;		// 행운의 돌
			default:
				break;
			}
		}
		// 게임 화면에서 버프 인덱스를 호출하면...
		else if( byGetType == SCREEN)
		{
			switch( n64BState)
			{
				// 눈내리기 이벤트
				case CBS_DROPUPCHARMARMOR:		nIndex = 47;	break;		// 아이템 드롭 확률 상승(보호의 부적)
				case CBS_DROPUPCHARMORNAMENT:	nIndex = 48;	break;		// 아이템 드롭 확률 상승(경이의 부적)
				case CBS_DROPUPCHARMWEAPON:		nIndex = 49;	break;		// 아이템 드롭 확률 상승(강화의 부적)
				case CBS_CUTEXPHALF:			nIndex = 26;	break;		// 축복
				case CBS_KILLEDNOCOUNT:			nIndex = 27;	break;		// 가호

				case CBS_PAY_UPATTACK:			nIndex = 60;	break;		// 공격력향상의 주문서
				case CBS_PAY_CUTDAMAGE:			nIndex = 61;	break;		// 피해감소의 주문서
				case CBS_PAY_UPXBLOW3:			nIndex = 62;	break;		// 일반참격 향상의 주문서
				case CBS_PAY_UPXBLOW5:			nIndex = 63;	break;		// 고급참격 향상의 주문서
				case CBS_PAY_UPHIT:				nIndex = 64;	break;		// 명중향상의 주문서
				case CBS_PAY_UPDODGE:			nIndex = 65;	break;		// 회피향상의 주문서
				case CBS_PAY_PERFECTDEF:		nIndex = 66;	break;		// 완벽한 방어의 주문서
				case CBS_PAY_UPSTR:				nIndex = 67;	break;		// 호랑이발톱의 물약
				case CBS_PAY_UPHTH:				nIndex = 68;	break;		// 곰가죽의 물약
				case CBS_PAY_UPINT:				nIndex = 69;	break;		// 현명함의 물약
				case CBS_PAY_UPWIS:				nIndex = 70;	break;		// 예지의 물약
				case CBS_PAY_UPDEX:				nIndex = 71;	break;		// 독수리날개의 물약
				case CBS_PAY_DRAINHP:			nIndex = 72;	break;		// 일반체력 흡수의 주문서

				case CBS_LUCKYSTONE1:			nIndex = 108;	break;		// 행운의 돌 파편
				case CBS_UPSTR:					nIndex = 118;	break;		// 3 증가
				case CBS_UPHTH:					nIndex = 119;	break;		// 5 증가
				case CBS_UPINT:					nIndex = 120;	break;		// 3 증가
				case CBS_UPWIS:					nIndex = 121;	break;		// 5 증가
				case CBS_UPDEX:					nIndex = 122;	break;		// 3 증가
				case CBS_UPHIT:					nIndex = 123;	break;		// 최종명중점수 상승
				case CBS_UPATTACK:				nIndex = 124;	break;		// 공격력(물리/마법) 상승
				case CBS_CUTDAMAGE:				nIndex = 125;	break;		// 모든 최종피해 감소
				case CBS_UPXBLOW5:				nIndex = 126;	break;		// 참격발동 확률 증가
				case CBS_GUNNERY:				nIndex = 127;	break;		// 점령전 포병 깃발 버프 
				case CBS_POWER_UP:				nIndex = 137;	break;		// 공격력 상승 이벤트 
				case CBS_EXP_UP:				nIndex = 138;	break;		// 경험치 상승 이벤트 
				case CBS_BLOW_UP:				nIndex = 143;	break;		//크리스마스 이벤트 참격 발동 확률 3% 
				case CBS_PKPENALTY:				nIndex = 146;	break;		// 자객 시스템 디 버프 
					//#if defined(DEF_2007_CRISMAS_OEN_071112) || defined(DEF_SUNGNYEMUN_OEN_080213)
					//                #define CBS_CHRISTMAS 0
					//                case CBS_CHRISTMAS:				nIndex = 174;	break;		// #mas-3 2007년 크리스마스 및 숭례문 이벤트용                
					//#endif
/*kj*/
/*kj*/
			}
		}

		return nIndex;
	}	 


	BOOL Chk_BState( __int64 n64BState)
	{
		for( t_BStateInfo::iterator it = m_BStateInfo.begin(); it != m_BStateInfo.end(); ++it)
		{
			if( (*it).m_n64BState == n64BState) return TRUE;			
		}

		return FALSE;
	}




	//! 해당 버프의 남은 시간을 출력한다.
	__int64 GetTime_BState( __int64 n64BState)
	{

		for( t_BStateInfo::iterator it = m_BStateInfo.begin(); it != m_BStateInfo.end(); ++it)
		{
			if( (*it).m_n64BState == n64BState)
			{				
				switch( (*it).m_byType)
				{
				case KMacro::CSkillBuff::TYPE_TIME:
					{
						int nTick = GetTickCount();
						if( (*it).m_n64Time <= nTick)
						{
							(*it).m_n64Time = GetTickCount();
							return 0;
						}
						else
							return (*it).m_n64Time - nTick;
					} 
					break;

				case KMacro::CSkillBuff::TYPE_NUMBER:
					{
						return (*it).m_n64Time;
					} 
					break;

				}
			}
		}
		return -1;
	}

	//! 상태값으로 부터 버프의 타입을 얻는다.
	BYTE GetType_BState(__int64 n64BState)
	{
		BYTE byType = KMacro::CSkillBuff::TYPE_TIME;

		switch( n64BState)
		{
		case CBS_PAY_PERFECTDEF:
		case CBS_PAY_DRAINHP:

			// 몇몇 버프는 시간이 아니라 횟수를 알려준다.
			byType = KMacro::CSkillBuff::TYPE_NUMBER;
			break;
		}


		return byType;
	}


	//! 인덱스로 부터 버프의 시간을 얻는다.
	__int64 GetTime2BuffIndex(int nBuffIndex_, __int64 extension_)
	{
		switch(nBuffIndex_)
		{
			// 연 버프는 클라이언트에서 강제로 시간을 설정해 주었다.
		case 175:
		case 176:
		case 177:
			return 3600000;

		}

		// 나머지는 그대로 시간을 리턴한다.
		return extension_;
	}

	//! 버프를 출력할 때 사용할 메시지를 정의 메시지를 정의하지 않을 경우 없음
	//! 툴팁이 아니라 채팅창 에 표시메시지이다.
	int GetBuffMsg(int nBuffIndex_)
	{
		switch(nBuffIndex_)
		{
		case 174:
		case 175: return 1601;
		case 176: return 1602;
		case 177: return 1603;

			//#ifdef DEF_HAPPY_TIME_OEN_080507
			//        // 해피 타임 버프
			//        case 182:case 183:case 184:case 185:case 186:case 187:case 188:
			//        case 189:case 190:case 191:case 192:case 193:case 194:case 195:
			//            return 1650;
			//#endif
		}

		return 0;
	}



	// sea 20061226 자객 시스템 디 버프 (메세지를 단계별루 다르게 뿌리기 위해서 ) 	
	void Set_MsgChangeMode(__int64 n64BState, int sec, int nCount)
	{
		CBStateInfo BSI;
		BSI.m_n64BState	= n64BState;
		BSI.m_byType	= GetType_BState( n64BState);

		// 버프 지속 타입(시간, 개수)
		if( BSI.m_byType == 0)
		{
			BSI.m_n64Time = (sec*1000)+GetTickCount();		// 1/1000초 단위로
		}
		else if( BSI.m_byType == 1)
			BSI.m_n64Time = sec;							// 개수를 저장

		BSI.m_bMsg_ChageMode = nCount;

		BOOL bFlag = FALSE;
		for( t_BStateInfo::iterator it = m_BStateInfo.begin(); it != m_BStateInfo.end(); ++it)
		{
			if( (*it).m_n64BState == n64BState)
			{
				// 갱신(값이 깍여지면)
				if( (*it).m_n64Time > BSI.m_n64Time)
				{
					switch( n64BState)
					{
					case CBS_PAY_PERFECTDEF:
						KGameSys::AddInfoMessage( KMsg::Get( 950), TEXTCOLOR_INFOMSG);
						break;
					case CBS_PAY_DRAINHP:
						KGameSys::AddInfoMessage( KMsg::Get( 951), TEXTCOLOR_INFOMSG);
						break;
					}
				}

				(*it).m_n64Time	= BSI.m_n64Time;
				(*it).m_byType	= BSI.m_byType;
				bFlag = TRUE;
				break;
			}
		}
		if( !bFlag)
		{
			int nMsg=-1;
			if( BSI.m_n64BState & CBS_CUTEXPHALF)		nMsg = 628;
			if( BSI.m_n64BState & CBS_KILLEDNOCOUNT)	nMsg = 629;

			if( nMsg != -1)
				KGameSys::AddInfoMessage( KMsg::Make( 127, KMsg::Get( nMsg)).c_str(), TEXTCOLOR_BLUE);

			m_BStateInfo.insert( m_BStateInfo.end(), BSI);
		}
	}

	BYTE Get_MsgChangeMode( __int64 n64BState)
	{
		for( t_BStateInfo::iterator it = m_BStateInfo.begin(); it != m_BStateInfo.end(); ++it)
		{
			if( (*it).m_n64BState == n64BState)
			{
				return (*it).m_bMsg_ChageMode;
			}
		}
		return 0;		// 예외처리는 다시 하기 
	}
}

namespace KSavePosSystem
{
	t_SavePos	m_SavePos;
	std::string	m_strTempName;

	char* Insert_SavePos( char *p)
	{	
		m_SavePos.clear();
		std::vector< CSavePos>().swap( m_SavePos);

		m_strTempName = "";

		BYTE byCount=0;		
		p = ReadPacket( p, "b", &byCount);

		for( int i=1; i<=byCount; i++)
		{
			char* szName=NULL;
			p = ReadPacket( p, "s", &szName);

			CSavePos SavePos;
			SavePos.m_strName = szName;
			SavePos.m_nIndex = i;

			m_SavePos.insert( m_SavePos.end(), SavePos);
		}

		return p;
	}

	char* Add_SavePos( char *p)
	{
		BYTE byType;
		char* szName=NULL;
		p = ReadPacket( p, "bs", &byType, &szName);

		if( strlen( szName) > 0)
		{
			if( byType == 0)
			{				
				CSavePos SavePos;
				SavePos.m_strName = szName;
				SavePos.m_nIndex = m_SavePos.size() +1;				

				m_SavePos.insert( m_SavePos.end(), SavePos);
			}
		}
		else
			KWindowCollector::MBox( 845, MB_OK);


		KHyperView* pView = (KHyperView*) KWindowCollector::Find( "saveposition");
		if( pView)
			pView->UpdateData();

		return p;
	}

	void Delete_SavePos( LPCTSTR pName)
	{
		for( t_SavePos::iterator it = m_SavePos.begin(); it != m_SavePos.end(); ++it)
		{
			if( !strcmp( (*it).m_strName.c_str(), pName))
			{
				m_SavePos.erase( it);
				break;
			}
		}

		KHyperView* pView = (KHyperView*) KWindowCollector::Find( "saveposition");
		if( pView)
			pView->UpdateData();
	}

	void ChangeName_SavePos( LPCTSTR pName)
	{
		for( t_SavePos::iterator it = m_SavePos.begin(); it != m_SavePos.end(); ++it)
		{	
			if( !strcmp( (*it).m_strName.c_str(), m_strTempName.c_str()))		
				(*it).m_strName = pName;
		}
	}

	BOOL ChkName_SavePos( LPCTSTR pName)
	{
		for( t_SavePos::iterator it = m_SavePos.begin(); it != m_SavePos.end(); ++it)
		{
			if( !strcmp((*it).m_strName.c_str(), pName))
				return TRUE;
		}

		return FALSE;
	}
}

namespace KWeaponUpgradeSystem
{
	int m_nActivityPer[LEVEL_COUNT];

	t_table	m_vCor_WeaponLevel_Table[ITEM_LEVEL_COUNT]=
	{ 
		40,5,  41,6,  42,6,  43,7,  44,7,  45,8,  46,8,  47,9,  48,10, 49,11, 50,13,
			51,15, 52,18, 53,21, 54,24, 55,24, 56,24, 57,24, 58,24, 59,24, 60,24
	};

	t_table	m_vCor_WeaponEnchantLevel_Table[WEAPONENCHANTLEVEL_COUNT]=
	{
		1,0,   2,0,   3,1,   4,1,	5,2,    6,2,	7,3,    8,4,	9,5,    10,6,
			11,10, 12,18, 13,29, 14,74,	15,100,	16,100,	17,100,	18,100,	19,100,	20,100
	};

	t_table	m_vCor_DefenseLevel_Table[ITEM_LEVEL_COUNT]=
	{
		40,1,  41,2,  42,3,	 43,4,	44,4,  45,5,  46,6,	 47,7,	48,8,  49,10, 50,12,
			51,14, 52,16, 53,18, 54,20,	55,20, 56,20, 57,20, 58,20,	59,20, 60,20
	};

	t_table	m_vCor_DefenseEnchantLevel_Table[DEFENSECHANTLEVEL_COUNT]=
	{
		1,0, 2,0, 3,1, 4,3, 5,5, 6,8, 7,14, 8,29, 9,50, 10,100
	};

	t_table	m_vCor_ShieldLevel_Table[ITEM_LEVEL_COUNT]=
	{
		40,0, 41,0, 42,0, 43,0,	44,2, 45,2, 46,2, 47,2,	48,3, 49,3, 50,3,
			51,3, 52,4, 53,4, 54,4,	55,4, 56,4, 57,4, 58,4,	59,4, 60,4
	};

	int m_nSuccessPer[LEVEL_COUNT]=
	{
		50,46,42,38,34,30,26,22,18,14,10,8,6,4,2,1,1,1,1,1
	};

	int m_nGradeAddPer[LEVEL_COUNT]=
	{
		50,40,30,20,15,10,8,6,4,3,2,1,1,1,1,1,1,1,1,1
	};

	int m_nPerToCorrectionNum[LEVEL_COUNT]=
	{
		1,1,1,1,1,1,1,1,1,1,1,1,2,2,2,3,3,4,5,6
	};

	int GetCorrectionNum( KMacro::CItem* pItem, CItemInfo* pItemInfo)
	{
		if( pItem && pItemInfo)
		{
			// 보정석 개수
			int n=0, i, nLevel;			
			if( pItem->m_nSmallClass == ISC_SWORD || pItem->m_nSmallClass == ISC_BOW || pItem->m_nSmallClass == ISC_SWORD2HAND
				)
			{	
				// 한손검, 양손검, 활
				// 만약 무기등급이 테이블에 있는 한계레벨보다 높으면
				if( m_vCor_WeaponLevel_Table[ITEM_LEVEL_COUNT-1].byLevel < pItem->m_nLevel)
					nLevel = m_vCor_WeaponLevel_Table[ITEM_LEVEL_COUNT-1].byLevel;
				else
					nLevel = pItem->m_nLevel;

				for(i=0; i<ITEM_LEVEL_COUNT; i++)
				{
					// 무기레벨에 맞는 보정석 개수를 구한다.
					if( m_vCor_WeaponLevel_Table[i].byLevel == nLevel)
					{
						n = m_vCor_WeaponLevel_Table[i].byNum;						
						break;
					}
				}

				// 만약 인첸트등급이 테이블에 있는 한계레벨보다 높으면
				if( m_vCor_WeaponEnchantLevel_Table[WEAPONENCHANTLEVEL_COUNT-1].byLevel < pItemInfo->byXAttack)
					nLevel = m_vCor_WeaponEnchantLevel_Table[WEAPONENCHANTLEVEL_COUNT-1].byLevel;
				else
					nLevel = pItemInfo->byXAttack;

				for(i=0; i<WEAPONENCHANTLEVEL_COUNT; i++)
				{
					// 무기에 인첸트등급에 맞는 보정석 개수를 구한다.
					if( m_vCor_WeaponEnchantLevel_Table[i].byLevel == nLevel)
					{
						n += m_vCor_WeaponEnchantLevel_Table[i].byNum;						
						break;
					}
				}				
			}
			else if( pItem->m_nSmallClass == ISC_WAND)
			{
				if( m_vCor_WeaponLevel_Table[ITEM_LEVEL_COUNT-1].byLevel < pItem->m_nLevel)
					nLevel = m_vCor_WeaponLevel_Table[ITEM_LEVEL_COUNT-1].byLevel;
				else
					nLevel = pItem->m_nLevel;

				for(i=0; i<ITEM_LEVEL_COUNT; i++)
				{
					if( m_vCor_WeaponLevel_Table[i].byLevel == nLevel)
					{
						n = m_vCor_WeaponLevel_Table[i].byNum;					
						break;
					}
				}

				if( m_vCor_WeaponEnchantLevel_Table[WEAPONENCHANTLEVEL_COUNT-1].byLevel < pItemInfo->byXMagic)
					nLevel = m_vCor_WeaponEnchantLevel_Table[WEAPONENCHANTLEVEL_COUNT-1].byLevel;
				else
					nLevel = pItemInfo->byXMagic;

				for(i=0; i<WEAPONENCHANTLEVEL_COUNT; i++)
				{
					if( m_vCor_WeaponEnchantLevel_Table[i].byLevel == nLevel)
					{
						n += m_vCor_WeaponEnchantLevel_Table[i].byNum;						
						break;
					}
				}			
			}
			else if( pItem->m_nBigClass == IC_DEFENSE)
			{
				// 방어구중에서 방패는 보정석 개수가 다른 방어구와 틀리다.
				if( pItem->m_nSmallClass == ISC_SHIELD)
				{
					if( m_vCor_ShieldLevel_Table[ITEM_LEVEL_COUNT-1].byLevel < pItem->m_nLevel)
						nLevel = m_vCor_ShieldLevel_Table[ITEM_LEVEL_COUNT-1].byLevel;
					else
						nLevel = pItem->m_nLevel;

					for(i=0; i<ITEM_LEVEL_COUNT; i++)
					{
						if( m_vCor_ShieldLevel_Table[i].byLevel == nLevel)
						{
							n = m_vCor_ShieldLevel_Table[i].byNum;						
							break;
						}
					}

					return n;
				}
				else
				{
					n = ( pItem->m_nSell + 1000)/10000;	
				}

				if( m_vCor_DefenseEnchantLevel_Table[DEFENSECHANTLEVEL_COUNT-1].byLevel < pItemInfo->byXDefense)
					nLevel = m_vCor_DefenseEnchantLevel_Table[DEFENSECHANTLEVEL_COUNT-1].byLevel;
				else
					nLevel = pItemInfo->byXDefense;

				for(i=0; i<DEFENSECHANTLEVEL_COUNT; i++)
				{
					if( m_vCor_DefenseEnchantLevel_Table[i].byLevel == nLevel)
					{
						n += m_vCor_DefenseEnchantLevel_Table[i].byNum;						
						break;
					}
				}			
			}
			else if( pItem->m_nBigClass == IC_ORNAMENT)
				n = 1;

			return n;
		}

		return 0;
	}

	void Init()
	{
		int i, nCount=11;
		// 발동확률		
		m_nActivityPer[0] = 10;		
		for( i=1; i<LEVEL_COUNT; i+=2)
		{			
			m_nActivityPer[i] = nCount;

			if( i+1 >= LEVEL_COUNT)
				break;

			m_nActivityPer[i+1] = nCount;
			nCount++;
		}	
	}

	int GetSuccessPer( BYTE byLevel)
	{
		if( LEVEL_COUNT <= byLevel)
			return m_nSuccessPer[ LEVEL_COUNT-1];

		return m_nSuccessPer[ byLevel];
	}

	int GetPerToCorrectionNum( BYTE byLevel)
	{
		if( LEVEL_COUNT <= byLevel)
			return m_nPerToCorrectionNum[ LEVEL_COUNT-1];

		return m_nPerToCorrectionNum[ byLevel];
	}

	int GetActivityPer( BYTE byLevel)
	{
		if( LEVEL_COUNT <= byLevel)
			return m_nActivityPer[ LEVEL_COUNT-1];

		return m_nActivityPer[ byLevel-1];
	}

	int GetGradeAddPer( BYTE byLevel)
	{
		if( LEVEL_COUNT <= byLevel)
			return m_nGradeAddPer[ LEVEL_COUNT-1];

		return m_nGradeAddPer[ byLevel];
	}
}


namespace KFriendSystem
{
	t_FriendInfo	m_FriendList;

	char* Insert_Friend( char* p)
	{
		m_FriendList.clear();
		std::vector< CFriendInfo>().swap( m_FriendList);

		if( p == NULL)
			return NULL;

		BYTE byCount;
		p = ReadPacket( p, "b", &byCount);

		for( int i=0; i<byCount; i++)
		{
			CFriendInfo FList;
			char* szName=NULL;
			int nPID;

			p = ReadPacket( p, "ds", &nPID, &szName);

			FList.m_strName = szName;
			FList.m_nPID = nPID;
			FList.m_bSel = 0;
			FList.m_byState = 0;

			m_FriendList.insert( m_FriendList.end(), FList);
		}

		return p;
	}

	char* RefreshList_Friend( char* p)
	{
		BYTE byCount;
		p = ReadPacket( p, "b", &byCount);

		for( int i=0; i<byCount; i++)
		{			
			int nPID;
			BYTE byState;

			p = ReadPacket( p, "db", &nPID, &byState);
			for( t_FriendInfo::iterator it = m_FriendList.begin(); it != m_FriendList.end(); ++it)
			{
				if( (*it).m_nPID == nPID)
				{
					(*it).m_byState = byState;
					break;
				}
			}
		}

		return p;
	}

	char* Add_Friend( char* p)
	{
		CFriendInfo FList;
		char* szName=NULL;
		int	nPID;
		BYTE byState = 0;

		p = ReadPacket( p, "ds", &nPID, &szName );

		FList.m_strName = szName;
		FList.m_nPID = nPID;
		FList.m_bSel = 0;
		FList.m_byState = 0;

		m_FriendList.insert( m_FriendList.end(), FList);

		KGameSys::Friend_Post_UpdateList();

		KGameSys::AddInfoMessage( KMsg::Make( 901, szName).c_str(), TEXTCOLOR_INFOMSG);
		KWindowCollector::MBox( KMsg::Make( 901, szName).c_str(), MB_OK);

		return p;
	}

	char* Del_Friend( char* p)
	{
		BYTE byCount;
		int nPID;
		std::strstream s;

		p = ReadPacket( p, "b", &byCount);
		for( int i=0; i<byCount; i++)
		{
			p = ReadPacket( p, "d", &nPID);
			for( t_FriendInfo::iterator it = m_FriendList.begin(); it != m_FriendList.end(); ++it)
			{
				if( (*it).m_nPID == nPID)
				{
					s << (*it).m_strName.c_str() << " ";
					it = m_FriendList.erase( it);
					break;
				}
			}
		}

		s << KMsg::Get( 894) << " " << std::ends;
		KGameSys::AddInfoMessage( s.str(), TEXTCOLOR_INFOMSG);
		KWindowCollector::MBox( s.str(), MB_OK);

		KGameSys::Friend_Post_UpdateList();

		return p;
	}

	BOOL Chk_Friend( LPCTSTR pName)
	{
		for( t_FriendInfo::iterator it = m_FriendList.begin(); it != m_FriendList.end(); ++it)
		{
			if( !strcmp((*it).m_strName.c_str(), pName))
				return TRUE;
		}

		return FALSE;
	}

	BOOL SetSelect_Friend( LPCTSTR pName)
	{
		for( t_FriendInfo::iterator it = m_FriendList.begin(); it != m_FriendList.end(); ++it)
		{
			if( !strcmp((*it).m_strName.c_str(), pName))
			{
				(*it).m_bSel = !(*it).m_bSel;
				return TRUE;
			}
		}

		return FALSE;
	}

	void SetSelectAll_Friend( BOOL bFlag)
	{
		for( t_FriendInfo::iterator it = m_FriendList.begin(); it != m_FriendList.end(); ++it)		
			(*it).m_bSel = bFlag;
	}

	int Get_FriendPID( LPCTSTR pName)
	{
		for( t_FriendInfo::iterator it = m_FriendList.begin(); it != m_FriendList.end(); ++it)
		{
			if( !strcmp((*it).m_strName.c_str(), pName))			
				return (*it).m_nPID;			
		}

		return -1;
	}

	int Get_ListSize_Friend()
	{
		return m_FriendList.size();
	}
}

namespace KMailSystem
{
	t_Mailinfo	m_MailList;
	t_Mailinfo	m_MailListTemp;
	t_RecvName	m_RecvNameList;
	BYTE		m_bySortType;
	BYTE		m_bySortName;
	BYTE		m_bySortTime;
	static int m_mailRecipientId = 0;

	void ResetMailSession(int recipientId)
	{
		m_mailRecipientId = recipientId;
		KGameSys::m_nMailListUpdateTime = 0;
		ClearMailList();
	}

	void ClearMailList()
	{
		m_MailList.clear();
		m_MailListTemp.clear();
		KGameSys::Friend_Post_UpdateMailList();
	}

	void RequestMailList()
	{
		KSocket::WritePacketAutoCrc(C2S_MAIL, "b", MAIL_M_REFRESH);
	}

	void SetMailList(char* payload, int size)
	{
		if (m_mailRecipientId <= 0 || size < 1)
			return;

		const char* const end = payload + size;
		BYTE count;
		char* p = ReadPacket(payload, "b", &count);
		t_Mailinfo received;
		received.reserve(count);

		for (int i = 0; i < count; ++i)
		{
			CMailinfo mail;
			if (end - p < 11)
				return;
			p = ReadPacket(p, "dbbbd", &mail.m_nIndex, &mail.m_byPrity,
				&mail.m_byType, &mail.m_byStatus, &mail.m_nSPID);
			const char* senderEnd = static_cast<const char*>(memchr(p, 0, end - p));
			if (!senderEnd || end - senderEnd - 1 < 4)
				return;
			char* sender;
			p = ReadPacket(p, "sd", &sender, &mail.m_nRPID);
			if (mail.m_nRPID != m_mailRecipientId)
				return;

			const char* recipientEnd = static_cast<const char*>(memchr(p, 0, end - p));
			if (!recipientEnd || end - recipientEnd - 1 < 23)
				return;
			char* recipient;
			p = ReadPacket(p, "sdddwbdd", &recipient, &mail.m_dwSendTime, &mail.m_dwDelTime,
				&mail.m_nIID, &mail.m_wItemIndex, &mail.m_byPrefix, &mail.m_nNum, &mail.m_nPay);
			mail.m_strSName = sender;
			mail.m_strRName = recipient;
			received.push_back(mail);
		}

		if (p != end)
			return;

		m_MailList.swap(received);
		m_bySortType = 0;
		m_bySortName = 0;
		m_bySortTime = 0;
		KGameSys::Friend_Post_UpdateMailList();
	}

	char* UpdateInfo_Mail( char* p)
	{
		int nIndex;
		BYTE byType;
		BYTE byStatus;
		p = ReadPacket( p, "dbb", &nIndex, &byType, &byStatus);
		for( t_Mailinfo::iterator it = m_MailList.begin(); it != m_MailList.end(); ++it)
		{
			if( nIndex == (*it).m_nIndex)
			{
				(*it).m_byType = byType;
				(*it).m_byStatus = byStatus;
				if( byType == MAIL_T_GENERAL || byType == MAIL_T_NOTICE)
				{
					(*it).m_nIID=0;
					(*it).m_nPay=0;				
					(*it).m_wItemIndex=0;
					(*it).m_byPrefix=0;
					(*it).m_nNum=0;
				}
				break;
			}
		}

		// 쪽지 보관함 업데이트
		KGameSys::Friend_Post_UpdateMailList();

		// 첨부된 아이템을 가져왔으니 슬롯과 지불금은 초기화
		KGameSys::Friend_Post_ReSetMailInfo( byType);

		return p;
	}

	char* Del_Mail( char* p)
	{	
		int nIndex;
		p = ReadPacket( p, "d", &nIndex);
		for( t_Mailinfo::iterator it = m_MailList.begin(); it != m_MailList.end(); ++it)
		{
			if( nIndex == (*it).m_nIndex)
			{
				m_MailList.erase( it);
				break;
			}
		}

		// 쪽지 보관함 업데이트
		KGameSys::Friend_Post_UpdateMailList();

		// 쪽지 보관함 업데이트
		KGameSys::Friend_Post_OnCancel();

		return p;
	}

	void ChangeState_Mail( int nIndex)
	{	
		for( t_Mailinfo::iterator it = m_MailList.begin(); it != m_MailList.end(); ++it)
		{
			if( nIndex == (*it).m_nIndex)
			{
				(*it).m_byStatus = 1;
				break;
			}
		}

		// 쪽지 보관함 업데이트
		KGameSys::Friend_Post_UpdateMailList();
	}

	BOOL Chk_MailSort_Name( CMailinfo s, CMailinfo e)
	{
		int n = strcmp( s.m_strSName.c_str(), e.m_strSName.c_str());
		if( m_bySortName)
			return  n > 0;

		return  n < 0;
	}

	BOOL Chk_MailSort_Time( CMailinfo s, CMailinfo e)
	{
		if( m_bySortTime)
			return s.m_dwSendTime > e.m_dwSendTime;

		return s.m_dwSendTime < e.m_dwSendTime;
	}

	void  SortMail( BYTE byType)
	{
		m_MailListTemp.clear();
		std::vector< CMailinfo>().swap( m_MailListTemp);

		switch( byType)
		{
		case 0:	// 종류별로 
			{
				m_bySortType++;
				if( m_bySortType > 4)					
					m_bySortType = 0;

				for( t_Mailinfo::iterator it = m_MailList.begin(); it != m_MailList.end(); ++it)
				{
					if( (*it).m_byType == m_bySortType)
					{
						CMailinfo MList = (*it);
						m_MailListTemp.insert( m_MailListTemp.end(), MList);							
					}
				}

				for( int i=0; i<5; i++)
				{
					if( i != m_bySortType)
					{
						for( t_Mailinfo::iterator it = m_MailList.begin(); it != m_MailList.end(); ++it)
						{
							if( (*it).m_byType == i)
							{
								CMailinfo MList = (*it);
								m_MailListTemp.insert( m_MailListTemp.end(), MList);
							}
						}
					}
				}

				m_MailList.clear();
				for( t_Mailinfo::iterator it = m_MailListTemp.begin(); it != m_MailListTemp.end(); ++it)
				{
					CMailinfo MList = (*it);
					m_MailList.insert( m_MailList.end(), MList);
				}
			} break;
		case 1:	// 이름순
			{
				std::sort( m_MailList.begin(), m_MailList.end(), Chk_MailSort_Name);
				m_bySortName = !m_bySortName;
			} break;
		case 2: // 날짜순
			{
				std::sort( m_MailList.begin(), m_MailList.end(), Chk_MailSort_Time);
				m_bySortTime = !m_bySortTime;
			} break;

		}
	}

	BOOL ChkNoReadMail()
	{
		for( t_Mailinfo::iterator it = m_MailList.begin(); it != m_MailList.end(); ++it)
		{
			// 반송이나 지불금은 유저에게 알려주지 않는다.
			if( (*it).m_byStatus == 0 && (*it).m_byType != MAIL_T_RETURN && (*it).m_byType != MAIL_T_PAY)
				return TRUE;
		}

		return FALSE;
	}

	BOOL ChkParcelMail( int nIndex)
	{
		for( t_Mailinfo::iterator it = m_MailList.begin(); it != m_MailList.end(); ++it)
		{
			if( nIndex == (*it).m_nIndex && ( (*it).m_wItemIndex != 0 || (*it).m_nIID != 0) )
				return TRUE;
		}

		return FALSE;
	}

	WORD GetItemIndex( int nIndex)
	{
		for( t_Mailinfo::iterator it = m_MailList.begin(); it != m_MailList.end(); ++it)
		{
			if( nIndex == (*it).m_nIndex)
				return (*it).m_wItemIndex;
		}

		return 0;
	}

	int GetItemNum( int nIndex)
	{
		for( t_Mailinfo::iterator it = m_MailList.begin(); it != m_MailList.end(); ++it)
		{
			if( nIndex == (*it).m_nIndex)
				return (*it).m_nNum;
		}

		return 0;
	}
}

namespace KLoadingSystem
{
	CTexture*	m_pTexture_BG;
	CTexture*	m_pTexture_Text;


	void InitLoadingTexture()
	{
		LoadingTextureClear();

		XSystem::SetPath( 0, "");
		char szFileName[MAX_PATH]={0,};

		// 0 ~ 4까지 로딩 이미지 중 골라 쓴다.
		int nRand = rand()%5;

		if( !KGameSys::ChkCountryCode( KGameSys::CHI))
		{
			sprintf( szFileName, "data\\HyperText\\Loadbg%d.GTX", nRand);
		}
		else
		{
			sprintf( szFileName, "data\\HyperText\\Loadbg_c%d.GTX", nRand);
		}
		m_pTexture_BG = CTexture::Load( szFileName, CTexture::NO_MIPMAP);
	}

	void LoadingTextureClear()
	{
		SAFE_RELEASE( m_pTexture_BG);
		//		SAFE_RELEASE( m_pTexture_Text);
	}

	void DrawLoadingTexture()	
	{
		CTexture*	pTexture = m_pTexture_BG;
		if( pTexture)
		{
			FillRectWithD3D_AnisotropicFiltering(
				0.0f,
				0.0f,
				float( KWindowCollector::GetViewWidth()),
				float( KWindowCollector::GetViewHeight()),
				D3DCOLOR_ARGB( 255, 255, 255, 255),
				pTexture->m_pTexture);
		}
		/*
		#ifdef DEF_UI_RENEWALL_081016
		pTexture = m_pTexture_Progress;
		if( pTexture )
		{
		FillRectWithD3D(
		160.0f,
		658.0f,
		866.0f,
		698.0f,
		D3DCOLOR_ARGB( 255, 255, 255, 255),
		pTexture->m_pTexture);				

		};
		#endif
		*/
		/*
		pTexture = m_pTexture_Text;		
		if( pTexture)
		{
		float fWidth = 664.0f;
		float fHeight = 48.0f;	
		float fAddHeight = 60.0f;	

		// 해상도에 따른 좌표 교정
		if ( KSetting::op.m_nResolutionWidth == 1024)			
		fWidth = fWidth * 1.28f;			
		else if ( KSetting::op.m_nResolutionWidth == 1280)		
		fWidth = fWidth * 1.6f;	

		if ( KSetting::op.m_nResolutionHeight == 768)			
		{
		fHeight = fHeight * 1.28f;
		fAddHeight = fAddHeight * 1.28f;
		}
		else if ( KSetting::op.m_nResolutionHeight == 960)			
		{
		fHeight = fHeight * 1.6f;			
		fAddHeight = fAddHeight * 1.6f;
		}
		else if ( KSetting::op.m_nResolutionHeight == 1024)		
		{
		fHeight = fHeight * 1.7f;
		fAddHeight = fAddHeight * 1.7f;
		}

		float x	= float( KWindowCollector::GetViewWidth())/2 -(fWidth/2);
		float y = float( KWindowCollector::GetViewHeight()) -fAddHeight;
		FillRectWithD3D(
		x,
		y,
		(float)x+fWidth,
		(float)y+fHeight,
		D3DCOLOR_ARGB( 255, 255, 255, 255),
		pTexture->m_pTexture);
		}
		*/
	}
}

namespace ReactBattleSystem
{
	BOOL m_bLock;
	BYTE m_byStart;
	int  m_nTickCount;

	void InitReactBattle()
	{
		m_byStart = 0;
		m_bLock = FALSE;
		m_nTickCount = 0;
	}

	void SetTarget( int nID)
	{
		if( m_bLock || m_byStart != 1)
			return;

		CGameTarget* pTarget = CGame_Character::FindCharacter(nID);

		if( pTarget && pTarget->m_byKind == CK_MONSTER )
		{			
			m_bLock = TRUE;

			KGameSys::SelUID( pTarget->m_CharaterID, CK_MONSTER, SK_LBUTTON );

			if( KGameSys::SendAttack())		
				return;			

			D3DXVECTOR3 vPick = pTarget->m_vPosi;
			CGame_Character::m_Master->SetMove(vPick);			
		}		
	}

	void SetTarget()
	{
		if( CGame_Character::m_bGetItemFailed && m_byStart != 0)
		{
			KMacro::CSystem* pSys = KMacro::FindSystem( 8);
			if( pSys) pSys->OnLButtonClk();

			return;
		}

		if( m_bLock || m_byStart != 2)
			return;

		if( GetTickCount() - m_nTickCount < 1500)
			return;

		CGameTarget* pTarget = NULL;
		float fL = -1;
		int nID=-1;

		for( CGame_Character::t_TargetInfoMap::iterator it = CGame_Character::m_TargetInfoMap.begin(); it != CGame_Character::m_TargetInfoMap.end(); ++it)
		{
			pTarget = (*it).second.m_pTarget;

			if( pTarget && pTarget->m_byKind == CK_MONSTER )
			{
				float dx, dz, dRange;
				dx = fabs(CGame_Character::m_Master->m_vPosi.x - pTarget->m_vPosi.x);
				dz = fabs(CGame_Character::m_Master->m_vPosi.z - pTarget->m_vPosi.z);
				dRange = sqrtf(dx*dx + dz*dz);
				if( (fL == -1 || fL > dRange) && pTarget->m_nCurHP > 0)
				{
					nID = pTarget->m_CharaterID;
					fL = dRange;
				}			
			}
		}

		if( fL >= 250)
			return;

		pTarget = NULL;
		if( nID != -1)
		{
			pTarget = CGame_Character::FindCharacter( nID);
			if( pTarget)
			{
				KGameSys::SelUID( pTarget->m_CharaterID, CK_MONSTER, SK_LBUTTON );

				if( KGameSys::SendAttack())
					return;
				D3DXVECTOR3 vPick = pTarget->m_vPosi;
				CGame_Character::m_Master->SetMove(vPick);

				m_bLock = TRUE;
			}
		}
	}

	void TargetUnLock()
	{
		if( GetPrivateProfileInt( "CLIENTVERSION", "AUTO_BATTLE", 0, "./system.ini") && m_byStart != 0)
		{
			m_bLock = FALSE;
			m_nTickCount = GetTickCount();

			KMacro::CSystem* pSys = KMacro::FindSystem( 8);
			if( pSys) pSys->OnLButtonClk();
		}
	}

	void SetReactBattle( BYTE byFlag)
	{
		if( GetPrivateProfileInt( "CLIENTVERSION", "AUTO_BATTLE", 0, "./system.ini"))
		{
			m_bLock = FALSE;
			m_byStart = byFlag;
			m_nTickCount = GetTickCount();
		}
		else
			return;
	}
}

namespace CharSelSystem
{
	t_info m_vInfo[ MAXCOUNT];
	int m_nCount;
	BOOL m_bLogin;

	char* ProcessPacket( char* p)
	{		
		BYTE byCount=0;
		p = ReadPacket( p, "b", &byCount);
		m_nCount = byCount;

		int i;
		for( i = 0 ; i < MAXCOUNT; ++i)
		{			
			CGame_Character::DeleteCharacter( m_vInfo[ i].nPID);
			m_vInfo[ i].nPID = 0;
		}		

		if( m_nCount == 0)
		{
			if( !KWindowCollector::Find( "chargen"))
			{
				KWindowCollector::CloseAll();
				KWindowCollector::Load( "chargen");
			}

			return p;
		}

		BOOL bAdmin=FALSE;
		for( i = 0 ; i < m_nCount; ++i)
		{
			int nPID;
			char* pName;
			BYTE byJob;
			BYTE byLevel;
			int  nGID=0;
            BYTE byStr;
            BYTE byHth;
            BYTE byInt;
            BYTE byWis;
            BYTE byDex;
			BYTE byFace;
			BYTE byHair;	


            p = ReadPacket( p, "dsbbdbbbbbbb"
				,&nPID
				,&pName
				,&byJob
				,&byLevel
				,&nGID
                ,&byStr
                ,&byHth
                ,&byInt
                ,&byWis
                ,&byDex
				,&byFace
				,&byHair
				);

			m_vInfo[ i].nPID = nPID;
			m_vInfo[ i].byJob = byJob;
			m_vInfo[ i].name = pName;
            m_vInfo[ i].byStr = byStr;
            m_vInfo[ i].byHth = byHth;
            m_vInfo[ i].byInt = byInt;
            m_vInfo[ i].byWis = byWis;
            m_vInfo[ i].byDex = byDex;

			m_vInfo[ i].byLevel = byLevel;
			m_vInfo[ i].nGID = nGID;
			m_vInfo[ i].byFace = byFace;
			m_vInfo[ i].byHair = byHair;


			int nSize = strlen( pName);
			if( !strncmp( &pName[ nSize-1], ">", 1)) //diob= 어드민: 계정 인증 ">" 허용
			{
				bAdmin = TRUE;
			}

			CHARDESC desc;
			desc.bySpecies = desc.byJob = CharSelSystem::m_vInfo[ i].byJob;
			desc.nPID = CharSelSystem::m_vInfo[ i].nPID;			

			MMap::Load("Map\\login_map", 0, 6);
			XSystem::m_originPatchX = 0;
			XSystem::m_originPatchY = 6;

			D3DXVECTOR3 vCenter(ToClient( 150, 0), 3010, ToClient( 153, 0));
			D3DXVECTOR3 vPos;

			switch (i)
			{
			case 0:					
				vPos = D3DXVECTOR3(182.14f, 3030.27f, 191.303f);
				break;
			case 1:
				vPos = D3DXVECTOR3(199.241f, 3022.27f, 161.683f);
				break;
			case 2:
				vPos = D3DXVECTOR3(150, 3022.27f, 203);
				break;
			case 3:
				vPos = D3DXVECTOR3(201.965f, 3022.27f, 123.000f);
				break;
			case 4:
				vPos = D3DXVECTOR3(111.433f, 3022.27f, 198.963f);
				break;
			}

			//----------------------------------------------
			//       5   4                   8   6 
			//    6         3			  7         4
			//							              
			//   7           2     ->    5           2  
			//							              
			//     8       1	 		   3       0
			//         0				       1
			//-----------------------------------------------
			for (int j = 0; j < 9; j++)
			{
				vPos = D3DXVECTOR3(ToClient( 150, 0), 3010, ToClient( 153, 0));

				vPos.x += (sinf(j * D3DX_PI * 2 / 9) * 60.0f);
				vPos.z += (cosf(j * D3DX_PI * 2 / 9) * 60.0f);

				//TRACE("%d: %.3f %.3f %.3f\n", j, vPos.x, vPos.y, vPos.z);
			}

			vPos.y = XEngine::GetFloor( vPos.x, vPos.z);

			CGameTarget * pTarget = CGame_Character::CreateUser( &desc, vPos); // DEF_THIEF_DIOB_081002
			pTarget->m_Rotate = CGame_Character::CalcRotateYaw(vPos, vCenter);
			pTarget->ModelPosition();


			BYTE byWearItemCount;
			p = ReadPacket( p, "b", &byWearItemCount);

			KMacro::CItem::BeginBatch( (CGameUser*)pTarget );
			((CGameUser*)pTarget)->m_ClothesItem[ 4] = byFace; // face
			((CGameUser*)pTarget)->m_ClothesItem[ 5] = byHair; // helmet
			((CGameUser*)pTarget)->m_byFace = byFace;
			((CGameUser*)pTarget)->m_byHair = byHair;

			BOOL bMask=FALSE;
			for( ;byWearItemCount; byWearItemCount--) {
				WORD wIndex;
				p = ReadPacket( p, "w", &wIndex);

				KMacro::CItem* pItem= KMacro::FindItem( wIndex);
				if( pItem)
				{
					// '탈'아이템을 착용하고 있으면 투구는 착용하지 않는다.
					if( pItem->m_nSmallClass == ISC_HELMET)
					{					
						if( pTarget && !bMask)					
							((CGameUser*)pTarget)->WearItem( wIndex);
					}
					else
					{
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
						if( pItem->IsWeapon())
						{
							//CItemInfo* r;
							//r = KMainCharInfo::FindItemFromIID(m_vInfo[ i].nPID );

							((CGameUser*)pTarget)->SetWeaponItemIndex( wIndex);
							//							((CGameUser*)pTarget)->SetWeaponItemInfo(*r);
						}
#else
						if( pItem->IsWeapon())
							((CGameUser*)pTarget)->SetWeaponItemIndex( wIndex);
#endif 

						if( pItem->m_nSmallClass == ISC_MASK)
							bMask = TRUE;

						if( pTarget)					
							((CGameUser*)pTarget)->WearItem( wIndex);
					}
				}
			}
			KMacro::CItem::EndBatch();
		}

		if( bAdmin) //diob= 어드민: 계정 인증 [CLIENTVERSION] MODE_KALADMIN_KIN=1 system.ini
		{
			if( GetPrivateProfileInt( "CLIENTVERSION", "MODE_KALADMIN_KIN", 0, "./system.ini"))
				;
			else
			{
				KWindowCollector::GameExit();
				return p;
			}
		}

		if( !KWindowCollector::Find( "charsel_info"))
			KWindowCollector::Load( "charsel_info");

		KWorldEffectSystem::ChkStateKey( 0, 0);

		return p;
	}
}

namespace CharDelSystem
{
	deletedCharInfo_t	m_deletedCharInfo[MAX_COUNT];
	int					m_numDeletedCharInfo;

	char* ProcessPacket( char* p)
	{		
		BYTE byCount;
		int i;

		p = ReadPacket( p, "b", &byCount);
		m_numDeletedCharInfo = byCount;

		if (m_numDeletedCharInfo > MAX_COUNT)
			m_numDeletedCharInfo = MAX_COUNT;

		for (i = 0 ; i < m_numDeletedCharInfo; ++i)
		{
			int nPID;
			char* pName;
			BYTE byJob;
			BYTE byLevel;
			BYTE byRemainDays;

			p = ReadPacket(p, "dsbbb"
				,&nPID
				,&pName
				,&byLevel
				,&byJob
				,&byRemainDays);

			m_deletedCharInfo[i].nPID = nPID;
			m_deletedCharInfo[i].name = pName;
			m_deletedCharInfo[i].byLevel = byLevel;
			m_deletedCharInfo[i].byJob = byJob;
			m_deletedCharInfo[i].byRemainDays = byRemainDays;
		}		

		return p;
	}
}

namespace KBoxMonsterSystem
{
	int m_nPID;
	BOOL m_bUse;

	int Get_BoxPID()
	{
		return m_nPID;
	}

	BOOL IsUseBox()	
	{
		return m_bUse;
	}

	void Set_UseBox( int nPID)
	{
		m_nPID = nPID;
		if( nPID != -1)
			m_bUse = TRUE;
		else
			m_bUse = FALSE;
	}
}
// sea 2006-01-09----------------------------------------------------------------------------------
// 공성포 추가
namespace KSiegeGunSystem
{
	int m_nPID;
	BOOL m_bUse;

	int Get_SiegeGunPID()
	{
		return m_nPID;
	}

	BOOL IsUseSiegeGun()	
	{
		return m_bUse;
	}

	void Set_UseSiegeGun( int nPID)
	{
		m_nPID = nPID;
		if( nPID != -1)
			m_bUse = TRUE;
		else
			m_bUse = FALSE;
	}
}

namespace KGameSystemChk
{
	int m_nSystemKey=0;
	BYTE m_byVer=0;

	void KGameSystemChk::InitSystemKey()
	{
		char szPath[MAX_PATH+1];
		HANDLE	hFile = INVALID_HANDLE_VALUE;
		BOOL bDecode = TRUE;

		XSystem::SetPath( 0, "");
#ifdef _DEBUG
		wsprintf(szPath, "config\\KGameSystem.txt");
		hFile = CreateFile( szPath, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, 0);
		if (hFile != INVALID_HANDLE_VALUE)
		{
			bDecode = FALSE;
		}
		else
#endif
		{
			if( hFile == INVALID_HANDLE_VALUE)
			{
				wsprintf(szPath, "data\\config\\KGameSystem.dat");
				hFile = CreateFile( szPath, GENERIC_READ, 0, NULL, OPEN_EXISTING, 0, 0);
				if (hFile == INVALID_HANDLE_VALUE)
					return;
			}
		}

		DWORD size = GetFileSize(hFile, NULL);
		char *buffer = (char *) _alloca(size);
		DWORD dwRead;
		ReadFile(hFile, buffer, size, &dwRead, NULL);
		CloseHandle(hFile);

		if( bDecode)
			Decode( KAL_CONFIG_DECODE_NUMBER, ( BYTE*) buffer, size);

		while(1)
		{
			char szLine[MAX_PATH]={0,};
			char szTemp[MAX_PATH]={0,};
			sscanf( buffer, "%[^\n]", szLine);

			if( strlen(buffer) <= 0) 
				break;
			else
				buffer += strlen( szLine)+1;

			if( !strncmp( szLine, "*KGameSystemVER", strlen( "*KGameSystemVER")))
			{
				sscanf( szLine, "%s %d", szTemp, &m_byVer);				
			}
			else if( !strncmp( szLine, "*", 1) && m_byVer != 0 && strlen( szLine) > 0)
			{				
				int nKey;
				sscanf( szLine, "%s%d", szTemp, &nKey);
				m_nSystemKey |= nKey;
			}
		}
	}

	BOOL KGameSystemChk::ChkSystemKey( int nKey)
	{
		if( !KGameSys::ChkCountryCode( KGameSys::CHI))
			return TRUE;

		if( m_byVer == 0)
			return FALSE;

		if( m_nSystemKey & nKey)
			return TRUE;

		return FALSE;
	}
}

namespace KCommaSeting
{
	char* Set( INT64 n64Number)
	{
		ASSERT( n64Number < 100000000000);
		if( n64Number >= 100000000000)
			return NULL;

		char	chBuffer[16] = {0,};
		static char	chComma[20] = {0,};
		char	chTemp[20] = {0,};
		int		j=0;

		_i64toa( n64Number, chBuffer, 10);

		for( unsigned int i=0; i<strlen( chBuffer); i++)
		{
			int nlen = strlen( chBuffer)-i;
			float fsub = nlen/3.0f;
			if( j == 3 && fsub != 0.0f)
			{
				sprintf( chComma, ",%s", chTemp);
				sprintf( chTemp, "%s", chComma);
				j = 0;
			}
			sprintf( chComma, "%c%s", chBuffer[ strlen( chBuffer)-1-i], chTemp);		
			sprintf( chTemp, "%s", chComma);				
			j+=1;
		}
		return chComma;
	}
}

namespace KSkillChkSystem
{
    char* KSkillChkSystem::ReadSkillPacket( char* p) // 스킬 레벨
	{
		BYTE bySkill;
		BYTE bySkillLevel;
		BYTE b;
		int nID;
		int targetID;

		// NOTE: 자기 자신에게 쓰면 targetID == nID
		ReadPacket( p, "bddbb", &bySkill, &nID, &targetID, &b, &bySkillLevel);

		//if (nID == targetID)
		//	TRACE("%d\n", bySkill);
		//TRACE("SKILL = %d\n", bySkill);

		if (targetID == 0) // 항전복술같은 경우 타겟은 0 이 넘어온다
			targetID = nID;

		CGameTarget* pUser = CGame_Character::FindCharacter(nID);
		if ( pUser && CGame_Character::m_Master)
		{
			// Buff설정
			KGameSys::InsertBuff( nID, targetID, bySkill, bySkillLevel, 0, 1);	
			KGameSys::UseSkillMSG( pUser, bySkill, b);

			switch( pUser->m_byKind)
			{
			case CK_PLAYER:
				{
					if (b)
					{
						WORD wCurHP=0xffff;
						WORD wCurHP_ADD=0;
						BYTE bSuccess=0;
						p = ReadPacket( p, "bddbbwwb", &bySkill, &nID, &targetID, &b, &bySkillLevel, &wCurHP, &wCurHP_ADD, &bSuccess);

						if ( pUser == CGame_Character::m_Master)						
							CGame_Character::m_Master->m_bSkillAttackSuccess = 1;						

						pUser->ModelSkill(bySkill, targetID, 1, wCurHP, wCurHP_ADD, bSuccess);
						if (targetID && targetID != nID && !(bSuccess & 1) && wCurHP == 0 && wCurHP_ADD == 0)
							KGameSys::ShowAttackAvoided(targetID, (bSuccess & 4) != 0);

					}
					else
					{
						// 대쉬 기술이면 대쉬기술 끝
						if( pUser->Chk_DashSkill( bySkill))
						{
							if( pUser == CGame_Character::m_Master)
							{
								pUser->ModelSkill(bySkill, targetID, 1, 0, 0, 0);
								pUser->End_DashSkill();
							}
							else
								pUser->Set_DashSkillCast( bySkill, targetID, 0, 0, 0);
						}
						else
						{
							pUser->ModelSkill(bySkill, targetID, 1, 0, 0, 0);
						}

						// 소생 기술이면...
						if ( ChkReviveSkill( ((CGameUser*)pUser)->m_JobNo, bySkill) &&
							CGame_Character::m_Master->m_CharaterID == targetID)							
							p = KGameSys::OpenReviveWindow( p);
					}
				}
				break;
			case CK_MONSTER:
				{

					pUser->ModelSkill(bySkill, targetID, 1, 0, 0, 1);
				}
				break;
			} //switch
		}
		return p;
	}

	BOOL KSkillChkSystem::ChkReviveSkill( int nJob, BYTE bySkill)
	{
		// 소생술 기술인지 확인
		switch( nJob)
		{
		case PC_MAGE:
			{							
				if( bySkill == 16 || bySkill == 34)
					return TRUE;
			} break;
		case PC_KNIGHT:
			{
				if( bySkill == 35)
					return TRUE;
			} break;
		}

		return FALSE;
	}
}

namespace KWorldEffectSystem
{
	BYTE m_byState;
	int m_hParticle = -1;

	char* KWorldEffectSystem::SetStateKey( char* p)
	{
		BYTE byStateKey;
		BYTE byMsg;
		p = ReadPacket( p, "bb", &byStateKey, &byMsg);

		ChkStateKey( byStateKey, byMsg);		

		return p;
	}

	void KWorldEffectSystem::ChkStateKey( BYTE byKey, BYTE byMsg)
	{
		// 삭제
		g_pMyD3DApp->EndEarthQuake();
		if (m_hParticle != -1)
		{
			g_particleEntityManager.RemoveParticle(m_hParticle, true);
			m_hParticle = -1;
		}

		// 추가
		switch( byKey)
		{
		case MS_QUAKE1:
			g_pMyD3DApp->BeginEarthQuake( EQ_INTENSITY_0);				
			m_hParticle = g_particleEntityManager.AddParticleToCameraCenter("quakedust1", false);
			break;
		case MS_QUAKE2:
			g_pMyD3DApp->BeginEarthQuake( EQ_INTENSITY_1);				
			m_hParticle = g_particleEntityManager.AddParticleToCameraCenter("quakedust1", false);
			break;
		case MS_QUAKE3:
			g_pMyD3DApp->BeginEarthQuake( EQ_INTENSITY_2);
			m_hParticle = g_particleEntityManager.AddParticleToCameraCenter("quakedust2", false);
			break;
		case MS_QUAKE4:
			g_pMyD3DApp->BeginEarthQuake( EQ_INTENSITY_3);
			m_hParticle = g_particleEntityManager.AddParticleToCameraCenter("quakedust2", false);
			break;
		default:
			break;				
		}

		// 메세지 표시
		switch( byMsg)
		{
		case MSG_TB_CREATE0:
			KGameSys::SetScreeninfo( 1, KMsg::Get( 1026));
			break;
		case MSG_TB_CREATE1:
			KGameSys::SetScreeninfo( 1, KMsg::Get( 1027));
			break;
		case MSG_TB_CREATE2:
			KGameSys::SetScreeninfo( 1, KMsg::Get( 1028));
			break;
		case MSG_TB_CREATE3:
			KGameSys::SetScreeninfo( 1, KMsg::Get( 1029));
			break;
		case MSG_TB_CREATE4:
			KGameSys::SetScreeninfo( 1, KMsg::Get( 1030));
			break;
		}

		m_byState = byKey;
	}
}

namespace KFileLogSystem
{
	FILE* fp=NULL;
	BOOL bStart=FALSE;
	void KFileLogSystem::BeginFileLog()
	{
		XSystem::SetPath( 0, "");
		fp = fopen( "FileLog.txt", "w");
		bStart = TRUE;		
	}
	void KFileLogSystem::WriteFileLog( char* p)
	{
		if( bStart && fp)
			fwrite( p, sizeof( char), strlen( p), fp);
	}
	void KFileLogSystem::EndFileLog()
	{
		if( bStart && fp)
			fclose( fp);
	}
}

namespace KNoticeSystem
{
	BOOL m_bShowNotice = TRUE;
	int  m_nVer = -1;

	void KNoticeSystem::ReadNoticeVer()
	{
		XSystem::SetPath( 0, "");
		FILE* fp=NULL;

		switch( KGameSys::GetClientCountryCode())
		{
		case 1:
			{
				if( KGameSys::m_byTestClient & KGameSys::KOR_TEST)
					fp = fopen( "NoticeB.dat", "r");
				else
					fp = fopen( "NoticeA.dat", "r");
			} break;
		case 2:
			fp = fopen( "NoticeE.dat", "r");
			break;
		case 3:
			fp = fopen( "NoticeC.dat", "r");
			break;
		} 

		if( !fp)		
			return;		

		// 처음 버전을 읽는다.
		while(1)
		{
			char szLine[256] = {0,};
			char szTemp[256] = {0,};		
			int nVer;
			if(!fgets(szLine, 256, fp)) 
				break;

			if( !strncmp( szLine, "*VER", 4))
			{
				sscanf( szLine, "%s %d", szTemp, &nVer);
				m_nVer=nVer;
				break;
			}			
		}

		fclose( fp);

		// 공지 버전을 체크한다.
		int nNoticeVer = GetPrivateProfileInt( "ETC", "NOTICE_VER", -1, "./setting.ini");

		if( nNoticeVer == -1) {
			nNoticeVer = 0;	
			WritePrivateProfileInt( "ETC", "NOTICE_VER", nNoticeVer, "./setting.ini");
		}

		int nNoticeShow = GetPrivateProfileInt( "ETC", "NOTICE_SHOW", -1, "./setting.ini");

		if( nNoticeShow == -1) {
			nNoticeShow = 1;
			WritePrivateProfileInt( "ETC", "NOTICE_SHOW", nNoticeShow, "./setting.ini");
		}

		m_bShowNotice = nNoticeShow;
	}

	BOOL KNoticeSystem::ChkShowNotice()
	{
		if( m_nVer == -1)
			return FALSE;

		int nNoticeVer = GetPrivateProfileInt( "ETC", "NOTICE_VER", -1, "./setting.ini");
		if( m_nVer != nNoticeVer)
		{
			WritePrivateProfileInt( "ETC", "NOTICE_VER", m_nVer, "./setting.ini");
			WritePrivateProfileInt( "ETC", "NOTICE_SHOW", 1, "./setting.ini");
			return TRUE;
		}

		if( m_bShowNotice)
			return TRUE;

		return FALSE;
	}

	void KNoticeSystem::OpenNoticeWindow()
	{
		ReadNoticeVer();

		if( ChkShowNotice())
		{
			KWindowCollector::Load( "notice_window");
		}
		else
		{
			if( !KGameSys::m_bDebugClient)
			{
				if( !( KGameSys::m_byTestClient & KGameSys::KOR_TEST))
					KWindowCollector::Load( "selserver");
				else
					KWindowCollector::Load( "login");
			}
			else
				KWindowCollector::Load( "selserver");
		}
	}
}


namespace KDebugingSystem
{
	BOOL m_bShowMonsterName = FALSE;
	void KDebugingSystem::SetShowMonsterName()
	{
		int nChk = GetPrivateProfileInt( "CLIENTVERSION", "MODE_SHOWMONSTERNAME", 0, "./system.ini");
		if( nChk == 1)
			m_bShowMonsterName = TRUE;
	}

	void KDebugingSystem::ChkShowMonsterName( CGameTarget* pTarget)
	{
		if( m_bShowMonsterName && pTarget && pTarget->m_byKind == CK_MONSTER )
		{			
			if( KGameSys::ChkEventBoxMonster( pTarget))
			{
				if( strlen( pTarget->m_pCharaterGuildName) > 0)
					pTarget->SetTip( pTarget->m_pCharaterGuildName, RGB(255,255,255), 5000);
				else
					pTarget->SetTip( pTarget->m_pCharaterName, RGB(255,255,255), 5000);
				pTarget->m_bShowName = TRUE;
			}
			else
			{
				DWORD dwColor = KGameSys::GetMonsterNameColor( pTarget);
				pTarget->SetTip( pTarget->m_pCharaterName, dwColor, 5000);
				pTarget->m_bShowName = TRUE;
			}
		}
	}

}


namespace KMyBillingInfo
{
	int m_nDay=0;
	int m_nHour=0;
	int m_nMin=0;

	BYTE m_byType=0;
}
