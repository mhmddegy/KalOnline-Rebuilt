
#include "stdafx.h"
#include "S2C_CREATENPC.h"

void MSG_S2C_CREATENPC::run(char startPoint_...)
{
    //////////////////////////////////////////////////////////////////////////

    va_list	vaList;
    va_start(vaList, startPoint_);
    
    // read argv
    char* p = 0;
    _argvProcess("p", (char*)&p, vaList);    // packet data

    va_end(vaList);
    
    //////////////////////////////////////////////////////////////////////////

    // contents
    int nID, nX, nY, nZ;
    BYTE  nShape;
    WORD wDir, wIndex;

    __int64  dwGState;
    DWORD dwFlagItem;

    // 캐릭터 고유 넘버
    // npc 인덱스(이름인덱스)
    // 외관 인덱스
    // x, y, z, 방향, 
    // 상태 기본적인 상태 CGS NPC는 무조건 0인것 같다
    // 아이템 상태값??? 현재 사용하지 않는다. 처음 설계시에 사용한듯
    p=ReadPacket( p, "dwbdddwId", &nID, &wIndex, &nShape, &nX, &nY, &nZ, &wDir, &dwGState, &dwFlagItem);

    D3DXVECTOR3 vPos(ToClient(nX, XSystem::m_originPatchX), ToClientY(nZ), ToClient(nY, XSystem::m_originPatchY));
    CGameTarget* pTarget = CGame_Character::CreateNpc(nID, nShape, wIndex, vPos);

    if ( pTarget && pTarget->m_byKind == CK_NPC )
	{
        pTarget->m_Rotate = CGame_Character::CalcRotateYawDir(wDir);
        pTarget->ModelPosition();

        pTarget->m_dwGState = dwGState;

        // npc를 생성하고 상태를 바꿔줄 때 이펙트를 부착한다!!
        pTarget->OnChangeGState();


        if( pTarget->m_pKMacroCode->codeno == 29 )
        {
            // 먼저 Render 함수에서 그리지 않도록 하기 위해서 // sea 2006-01-19
            pTarget->m_bFlagDraw = FALSE;

            if ((pTarget->m_dwGState & NGS_SIEGEGUNSET))
            {
                pTarget->m_flagMarkIndex = dwFlagItem & 0xff;
                pTarget->m_flagInnerColorIndex = (dwFlagItem & 0xf00) >> 8;
                pTarget->m_flagOuterColorIndex = (dwFlagItem & 0xf000) >> 12;

                pTarget->ModelChange(5);		// 깃발 올림 	
            }
            else
                pTarget->ModelChange(0);
        }
    }
}