
#include "stdafx.h"
#include "S2C_CREATENPC.h"

struct
{
    DWORD id;                   // 1. 캐릭터 id
    LPCTSTR name;               // 2. 캐릭터 name
    BYTE job;                   // 3. 캐릭터 직업 + hero 정보(나자신정보)
    DWORD x, y, z;              // 4. 위치
    WORD dir;                   // 5. 방향
    __int64 gState;             // 6. 상태값
    WORD wearItem[7];           // 7. 입은 아이템
    BYTE face;                  // 8. 얼굴 정보
    BYTE hair;                  // 9. 머리정보
    __int64 mState64;           // 10. 마법상태
    LPCTSTR guildClass;         // 11. 길드종류
    LPCTSTR guildName;          // 12. 길드명
    DWORD guildID;              // 13. 길드id
    BYTE flag;                  // 14. ?
    DWORD flagItem;             // 15. 깃발아이템정보
    DWORD honorGrade;           // 16. 명예등급
    DWORD honorOption;          // 17. 명예옵션



}structCreatePlayer;


static bool HasClassicCreatePlayerLayout(const char* payload, int size)
{
    const int idSize = sizeof(DWORD);
    const int appearanceSize = 3 * sizeof(BYTE) + 4 * sizeof(DWORD) +
        8 * sizeof(WORD) + sizeof(__int64);
    const int guildFieldsSize = 2 * sizeof(DWORD) + sizeof(BYTE);
    if (size < idSize + 3 + appearanceSize + guildFieldsSize)
        return false;

    const char* const stringsEnd = payload + size - guildFieldsSize;
    const char* const name = payload + idSize;
    const char* const nameEnd = static_cast<const char*>(
        memchr(name, 0, stringsEnd - name - appearanceSize - 2));
    if (!nameEnd || nameEnd - name >= MAX_PATH)
        return false;

    const char* guild = nameEnd + 1 + appearanceSize;
    for (int i = 0; i < 2; ++i)
    {
        const char* end = static_cast<const char*>(memchr(guild, 0, stringsEnd - guild));
        if (!end || end - guild >= MAX_PATH)
            return false;
        guild = end + 1;
    }
    return guild == stringsEnd;
}

void MSG_S2C_CREATEPLAYER::run(char startPoint_...)
{
    //////////////////////////////////////////////////////////////////////////

    va_list	vaList;
    va_start(vaList, startPoint_);

    // read argv
    char* p = 0;
    _argvProcess("p", (char*)&p, vaList);    // packet data
    const int payloadSize = va_arg(vaList, int);

    va_end(vaList);

    //////////////////////////////////////////////////////////////////////////


    if (!HasClassicCreatePlayerLayout(p, payloadSize))
        return;

    int nPID, nX, nY, nZ, nGID;
    BYTE byJob, byFace, byHair, tflag;
    WORD wDir, wearItems[7];
    DWORD dwGState, dwFlagItem;
    __int64 n64MState;
    LPCTSTR pName, szGamerGuildClass, szGamerGuildName;

    // The classic packet uses a 32-bit game state before the seven item indices.
    ReadPacket(p, "dsbdddwdmbbIssdbd", &nPID, &pName, &byJob, &nX, &nY, &nZ,
        &wDir, &dwGState, wearItems, static_cast<int>(sizeof(wearItems)),
        &byFace, &byHair, &n64MState, &szGamerGuildClass, &szGamerGuildName,
        &nGID, &tflag, &dwFlagItem);

    CGameUser* pMaster = CGame_Character::m_Master;

    if( pMaster && pMaster->m_CharaterID == nPID)	
    {
        //	#ifdef DEF_CANNON_TEST02_KENSHIN_2006_01_06  //대포 시스템
        if(CGame_Character::m_nCannonID != -1)
        {
            CGame_Character::m_nCannonID = -1;
        }
        //	#endif
    }

    // 캐릭터 묘사 정보
    CHARDESC desc;

    // 정보 삽입
    desc.byKind = CK_PLAYER;
    desc.byJob = (byJob & ~0x80) & 0x0f ;
    desc.bySpecies = desc.byJob;
    desc.byArmor = (byJob & ~0x80) >> 4 ;
    desc.dwGState = dwGState;
    desc.n64MState = n64MState;			
    desc.byHero = ( byJob & 0x80 )? 1 : 0;
    desc.nPID = nPID;
    desc.byMetamoType = (tflag & 0xf0) >> 4;
    desc.byMetamoLevel = (tflag & 0x0f);

    // 캐릭터 위치 정보
    D3DXVECTOR3 vPos(ToClient(nX, XSystem::m_originPatchX),ToClientY(nZ), ToClient(nY, XSystem::m_originPatchY));

    // 타켓을 통해 유저 생성
    CGameTarget* pTarget = CGame_Character::CreateUser(&desc, vPos);
    
    // 캐릭터가 존재한다면
    if (pTarget)
    {
        // 타켓을 유저로 변경
        CGameUser* pUser = (CGameUser*)pTarget;

        // 유저 이름 삽입
        strcpy(pUser->szGamerName, pName);

        // 유저 방향 회전 설정
        pUser->m_Pitch = 0;
        pUser->m_Rotate = CGame_Character::CalcRotateYawDir( wDir);
        pUser->ModelPosition();

        // 유저 펫 설정(현재 사용 안함)

        // 시나리오 3-2 군주

        // 아이템 정보 삽입
        pTarget->SetWeaponItemInfo(dwGState);
        pTarget->SetDefenscItemInfo(dwGState);


        // 정보가 자신일 때
        if ( CGame_Character::m_Master == pUser && desc.byHero == 1)
        {
            // 커서 변경
            HCURSOR hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));

            // 상태값 설정
            XSystem::m_fYaw = 21 * D3DX_PI / 180.f;
            XSystem::m_fPitch = -17 * D3DX_PI / 180.f;
            XSystem::m_fZoom = 93;
            XSystem::SetCenter(pUser->m_vPosi);
            KCamera::SetCameraState( KCamera::CAMERA_FOLLOW_PLAYER);

            XSystem::m_dwFlags |= XSystem::RESET_RENDER | XSystem::SET_TERRAIN;

            XSystem::WaitLoading();

            SetCursor(hCursor);					

            // sea 2006-02-23 초보자 가이드 ( 본인 일때만 뜰수 있게 )
            KGameSys::UpdateGuide();		
        }

        // 자기 자신 일 때
        if( desc.byHero == 1)
        {
            pUser->m_byFace = KMainCharInfo::m_byFace;
            pUser->m_byHair = KMainCharInfo::m_byHair;
            pUser->m_n64MState = n64MState;
            pUser->m_dwGState = dwGState;
            KMainCharInfo::m_dwGState = dwGState;
            KMainCharInfo::m_n64MState = n64MState;

            // 입힘
            KMainCharInfo::OnWearAllItem();
        } // end if( desc.byHero == 1)        
        else // 자기 자신 외 유저 일때
        {
            // 패치 시작 (새로운 아이템 을 엮기 위해서인듯)
            KMacro::CItem::BeginBatch( pUser);

            // ?
            pUser->m_ClothesItem[ 5] = -1;

            // 아이템 로딩
            for( int i = 0; i < 7; ++i) {

                const WORD w = wearItems[i];

                if( w != 0) {

                    // 아이템 웨어링(wearing)
                    KMacro::CItem* pItem = KMacro::FindItem( w);
                    if( pItem)
                    {								
                        if( pItem->m_nSmallClass == ISC_HELMET)
                        {
                            pTarget->SetHelmetItemIndex( w);
                            if( !(dwGState & CGS_ONPK))
                                pItem->WearItem( pUser);					
                        }		
                        else								
                            pItem->WearItem( pUser);
#ifdef DEF_ITEMMIXING_CHANGECODE_2006_SEA_04_13
                        //								CItemInfo r = KMainCharInfo::FindItemFromIID()
                        if( pItem->IsWeapon())
                        {
                            pUser->SetWeaponItemIndex( w);
                        }
#else
                        if( pItem->IsWeapon())
                            pUser->SetWeaponItemIndex( w);
#endif 							
                    }
                }
            } // end for

            // 상태가 PK이면 투구 대신 직업에 맞는 '탈' 아이템을 착용한다.
            if( dwGState & CGS_ONPK)
            {
                KMacro::CItem* pItemMask = NULL;
                if( byJob == PC_KNIGHT)
                    pItemMask = KMacro::FindItem( 363);
                else if( byJob == PC_ARCHER)
                    pItemMask = KMacro::FindItem( 364);
                else if( byJob == PC_MAGE)
					pItemMask = KMacro::FindItem( 365);

                if( pItemMask)
                    pItemMask->WearItem( pUser);
            }

            // 머리 얼굴 상태 설정
            pUser->m_byFace = byFace;
            pUser->m_byHair = byHair;
            pUser->m_ClothesItem[ 4] = byFace;

            if( pUser->m_ClothesItem[ 5] == -1)
                pUser->m_ClothesItem[ 5] = byHair;

            // 패치 끝
            KMacro::CItem::EndBatch();
        } // endl else


        // 명예 점수 및 기타 설정

        pTarget->m_nHonorGrade = 0;
        pTarget->m_nHonorOpt = 0;

        if( strlen( szGamerGuildName) > 0)
        {
            strcpy( pUser->m_pCharaterGuildName, szGamerGuildName);
            strcpy( pUser->m_pCharaterGuildClassName, szGamerGuildClass);
        }
        pUser->m_dwGID = nGID;

        // 자기 자신 일때 자신한테 설정
        if (desc.byHero == 1)
        {				
            KMainCharInfo::m_szGuildName = szGamerGuildName;
            KMainCharInfo::m_szGuildClass = szGamerGuildClass;
        }

        // 깃발 아이템을 착용 했을 때
        if (dwFlagItem)
        {
            // 깃발 색깔,문장
            pTarget->m_flagMarkIndex = dwFlagItem & 0xff;
            pTarget->m_flagInnerColorIndex = (dwFlagItem & 0xf00) >> 8;
            pTarget->m_flagOuterColorIndex = (dwFlagItem & 0xf000) >> 12;

            DWORD dwItemIndex = dwFlagItem >> 16;
            KMacro::CItem* pItem = KMacro::FindItem( dwItemIndex);
            if( pItem)					
                pItem->WearItem( pUser);
        }

        // 좌판 상태 일때
        if( dwGState & CGS_ONSTALL)
        {
            KSocket::WritePacketAutoCrc(C2S_GETSTALLINFO, "bd", 1, pTarget->m_CharaterID);
        }

        // 타켓의 팁 상태 삭제?
        pTarget->DeleteSetTip();
        pTarget->DeleteSetTipEX();

        // 할로윈 이펙트용 ?

        // gstate에 따른 모델 바꿈
        pTarget->GStateModelChange( 0, dwGState);

        // 기타 값 설정
        pTarget->m_n64MState = n64MState;
        pTarget->m_dwGState = dwGState;				
    } // end if (pTarget)

    // 마스터가 존재하지 않고 캐릭터 마스터가 존재 할 때
    // 가장 처음 시작시 마스터는 존재하지만 게임 내 자신의 캐릭터에 대한 유저는 존재하지 않는다.
    if( pMaster == NULL && CGame_Character::m_Master) {
        KGameSys::BeginPlay();
        KCamera::SetCameraState( KCamera::CAMERA_FOLLOW_PLAYER);
        KWindowCollector::CloseReservation( "loading");
        XSoundSystem::PlayMusic("bgm003");

        // Buff설정
        KGameSys::InsertBuff(0, 0, 0, 0, 0, 3);
        KGameSys::InsertBuff(0, 0, 0, 0, 0, 4);
        KGameSys::InsertBuff(0, 0, 0, 0, 0, 6);		
        KGameSys::InsertBuff(0, 0, 0, 0, 0, 21);	

        if (dwGState & CGS_KO)
        {
            KHyperView *pView = (KHyperView*) KWindowCollector::Load( "revive");
            if( pView) 
                pView->OnSetType( 0);
        }
    }

}

void MSG_S2C_CREATEPLAYER::changeProcess()
{
    CHARDESC desc;                  // 캐릭터 묘사 정보
    KMacro::CItem* pItem = NULL;    // 아이템 정보
    CGameUser* pUser = NULL;        // 캐릭터 유저

    // 자기 자신이 현재 만들어 져 있는지 체크하기 위한 변환
    //CGameUser* bStartMaster = CGame_Character::m_Master;
    bool bStart = CGame_Character::m_Master ? 1 : 0;

    // 넘어온 정보가 캐릭터 정보일 때
    if( CGame_Character::m_Master && 
        CGame_Character::m_Master->m_CharaterID == structCreatePlayer.id)	
    {
        if(CGame_Character::m_nCannonID != -1)
        {
            CGame_Character::m_nCannonID = -1;
        }
    }

    // 유저 생성 정보 삽입
    desc.byKind = CK_PLAYER;                                    // 캐릭터 종류
    desc.byJob = (structCreatePlayer.job & ~0x80) & 0x0f ;      // 캐릭터 종류 (최상위 비트는 자기자신을 알리므로 ff가 아니라 7f이다)    
    desc.bySpecies = desc.byJob;                                // 캐릭터 특징?
    desc.byArmor = (structCreatePlayer.job & ~0x80) >> 4 ;      // 캐릭터 아머? (최상위 비트를 사용한다.?)
    desc.dwGState = structCreatePlayer.gState;                  // 캐릭터 상태
    desc.n64MState = structCreatePlayer.mState64;			    // 캐릭터 마법상태
    desc.byHero = ( structCreatePlayer.job & 0x80 )? 1 : 0;     // 캐릭터 영웅성 (자기 자신 유무)
    desc.nPID = structCreatePlayer.id;                          // 캐릭터 id
    desc.byMetamoType = (structCreatePlayer.flag & 0xf0) >> 4;  // 캐릭터 메타모 타입?
    desc.byMetamoLevel = (structCreatePlayer.flag & 0x0f);      // 캐릭터 메타모 레벨?


    //캐릭터 위치 정보
    D3DXVECTOR3 vPos(ToClient(structCreatePlayer.x, XSystem::m_originPatchX),
                     ToClientY(structCreatePlayer.z), 
                     ToClient(structCreatePlayer.y, XSystem::m_originPatchY));

    // 타켓을 통해 유저 생성
    CGameTarget* pTarget = CGame_Character::CreateUser(&desc, vPos);

    // 캐릭터가 존재한다면
    if (pTarget)
    {
        // 타켓을 유저로 변경
        pUser = (CGameUser*)pTarget;

        // 유저 이름 삽입
        strcpy(pUser->szGamerName, structCreatePlayer.name);

        // 유저 방향 회전 설정
        pUser->m_Pitch = 0;
        pUser->m_Rotate = CGame_Character::CalcRotateYawDir(structCreatePlayer.dir);
        pUser->ModelPosition();

        // 시나리오 3-2 군주

       
		// 아이템 정보 삽입
        pTarget->SetWeaponItemInfo(structCreatePlayer.gState);
        pTarget->SetDefenscItemInfo(structCreatePlayer.gState);

        // 자신의 캐릭터 상태 설정
        if (CGame_Character::m_Master->m_CharaterID == pUser->m_CharaterID && desc.byHero == 1)
        {
            // 커서 변경
            HCURSOR hCursor = SetCursor(LoadCursor(NULL, IDC_WAIT));

            // 상태값 설정
            XSystem::m_fYaw = 21 * D3DX_PI / 180.f;
            XSystem::m_fPitch = -17 * D3DX_PI / 180.f;
            XSystem::m_fZoom = 93;
            XSystem::SetCenter(pUser->m_vPosi);
            KCamera::SetCameraState( KCamera::CAMERA_FOLLOW_PLAYER);

            XSystem::m_dwFlags |= XSystem::RESET_RENDER | XSystem::SET_TERRAIN;

            XSystem::WaitLoading();

            SetCursor(hCursor);					

            // sea 2006-02-23 초보자 가이드 ( 본인 일때만 뜰수 있게 )
            KGameSys::UpdateGuide();		

            // 설정
            pUser->m_byFace = KMainCharInfo::m_byFace;
            pUser->m_byHair = KMainCharInfo::m_byHair;
            pUser->m_n64MState = structCreatePlayer.mState64;
            pUser->m_dwGState = structCreatePlayer.gState;

            KMainCharInfo::m_dwGState = structCreatePlayer.gState;
            KMainCharInfo::m_n64MState = structCreatePlayer.mState64;

            // 입힘
            KMainCharInfo::OnWearAllItem();

            // 자기 자신 일때 자신한테 설정
            if (structCreatePlayer.guildID)
            {
                KMainCharInfo::m_szGuildName = structCreatePlayer.guildName;
                KMainCharInfo::m_szGuildClass = structCreatePlayer.guildClass;
            }
        }
        else // 타 유저 일때
        {
            // 패치 시작 (새로운 아이템 을 엮기 위해서인듯)
            KMacro::CItem::BeginBatch(pUser);

            // ?
            pUser->m_ClothesItem[ 5] = -1;            

            // 아이템 웨어링(wearing)
            for( int i = 0; i < 7; ++i) 
            {
                if (
                    structCreatePlayer.wearItem[i] != 0 &&
                    (pItem = KMacro::FindItem(structCreatePlayer.wearItem[i]))
                    )
                {
                    // 뚜껑 일때
                    if (pItem->m_nSmallClass == ISC_HELMET)
                    {
                        pTarget->SetHelmetItemIndex(structCreatePlayer.wearItem[i]);

                        if (!(structCreatePlayer.gState & CGS_ONPK))
                            pItem->WearItem( pUser);				
                    }
                    else // 나머지							
                        pItem->WearItem(pUser);

                    // 무기 일때 특수 조치
                    if (pItem->IsWeapon())
                        pUser->SetWeaponItemIndex(structCreatePlayer.wearItem[i]);
                }
            } // end for

            // 상태가 PK이면 투구 대신 직업에 맞는 '탈' 아이템을 착용한다.
            if (structCreatePlayer.gState & CGS_ONPK)
            {
                KMacro::CItem* pItemMask = NULL;

                if (structCreatePlayer.job == PC_KNIGHT)
                    pItemMask = KMacro::FindItem( 363);
                else if (structCreatePlayer.job == PC_ARCHER)
                    pItemMask = KMacro::FindItem( 364);
                else if (structCreatePlayer.job == PC_MAGE)
					pItemMask = KMacro::FindItem( 365);

                if( pItemMask)
                    pItemMask->WearItem(pUser);
            }

            pUser->m_byFace = structCreatePlayer.face;
            pUser->m_byHair = structCreatePlayer.hair;
            pUser->m_ClothesItem[ 4] = structCreatePlayer.face;

            if( pUser->m_ClothesItem[ 5] == -1)
                pUser->m_ClothesItem[ 5] = structCreatePlayer.hair;

            // 패치 끝
            KMacro::CItem::EndBatch();
        } // endl else

        // 명예 점수 및 기타 설정
        pTarget->m_nHonorGrade = structCreatePlayer.honorGrade;
        pTarget->m_nHonorOpt = structCreatePlayer.honorOption;   

        // 길드 관련 삽입
        if (structCreatePlayer.guildID)
        {
            strcpy(pUser->m_pCharaterGuildName, structCreatePlayer.guildName);
            strcpy(pUser->m_pCharaterGuildClassName, structCreatePlayer.guildClass);

            pUser->m_dwGID = structCreatePlayer.guildID;
        }

        // 깃발 아이템을 착용 했을 때
        if (structCreatePlayer.flagItem)
        {
            // 깃발 색깔,문장
            pTarget->m_flagMarkIndex = structCreatePlayer.flagItem & 0xff;
            pTarget->m_flagInnerColorIndex = (structCreatePlayer.flagItem & 0xf00) >> 8;
            pTarget->m_flagOuterColorIndex = (structCreatePlayer.flagItem & 0xf000) >> 12;            

            KMacro::CItem* pItem = KMacro::FindItem((structCreatePlayer.flagItem >> 16));
            if( pItem)					
                pItem->WearItem( pUser);
        }

        // 좌판 상태 일때
        if (structCreatePlayer.gState & CGS_ONSTALL)
        {
            KSocket::WritePacketAutoCrc(C2S_GETSTALLINFO, "bd", 1, pTarget->m_CharaterID);
        }

        // 타켓의 팁 상태 삭제?
        pTarget->DeleteSetTip();
        pTarget->DeleteSetTipEX();
        

        // gstate에 따른 모델 바꿈
        




        pTarget->GStateModelChange( 0, structCreatePlayer.gState);

        // 기타 값 설정
        pTarget->m_n64MState = structCreatePlayer.mState64;
        pTarget->m_dwGState = structCreatePlayer.gState;				
    } // end if (pTarget)

    // 마스터가 존재하고 유저는 존재하지 않을 때
    // 가장 처음 로딩 후 게임 시작시
    if (!bStart) 
    {
        KGameSys::BeginPlay();
        KCamera::SetCameraState( KCamera::CAMERA_FOLLOW_PLAYER);
        KWindowCollector::CloseReservation( "loading");

        XSoundSystem::PlayMusic("bgm003");

        // Buff설정
        KGameSys::InsertBuff(0, 0, 0, 0, 0, 3);
        KGameSys::InsertBuff(0, 0, 0, 0, 0, 4);
        KGameSys::InsertBuff(0, 0, 0, 0, 0, 6);		
        KGameSys::InsertBuff(0, 0, 0, 0, 0, 21);	

        if (structCreatePlayer.gState & CGS_KO)
        {
            KHyperView *pView = (KHyperView*) KWindowCollector::Load( "revive");
            if( pView)
                pView->OnSetType( 0);
        }
    }
}