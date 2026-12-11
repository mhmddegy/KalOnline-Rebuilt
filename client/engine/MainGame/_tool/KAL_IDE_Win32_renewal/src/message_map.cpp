#include "stdafx.h"
// 개발자용이 아니면 포함 시키지 않는다.
#if defined(DEF_COSMO_DEVELOPER_VER) || defined(_KALIDE)

#include "../include/message_map.h"
#include "../../../security/CFileIO.h"

PACKET_INFO g_packInfo;

#define INSERT(a, b, c, d, e) g_packInfo.insert(std::make_pair((a), PACKET_DESC((b), (c), (d), (e) )))

void MakePackInfo(void)
{
    INSERT(S2C_INSERTITEM,
           "S2C_INSERTITEM",
           "dwbddbbbbbbbbwbb",
           "-2000000004, 669, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 280, 0, 0",
           "item id, item index, prefix, info, num");

    INSERT(S2C_MESSAGE,
           "S2C_MESSAGE",
           "b",
           "192",
           "메시지 넘버");

    INSERT(S2C_TELEPORT,
           "S2C_TELEPORT",
           "bdddb",
           "0, 2132312, 123412, 0, 1",
           "map index, svr x, svr y, svr z, temp C2S_TELEPORT not used");

    INSERT(S2C_CREATENPC,
        "S2C_CREATENPC",
        "dwbdddwId",
        "10101, 900, 62, 257308, 258964, 16081, 40321, 0, 0",
        "char id, npc id, shape, x, y, z, dir, 0, 0");

    INSERT(S2C_SENDHTML,
        "S2C_SENDHTML",
        "dd",
        "300055, 10",
        "scripte num, ?");

    INSERT(S2C_RESULT_CODE,
        "S2C_RESULT_CODE",
        "b",
        "1",
        "result code");

    INSERT(S2C_MESSAGEV,
        "S2C_MESSAGEV",
        "bId",
        "74, 36028797018963968, 100",
        "msg id, extension...");

    INSERT(C2S_SETSTALLINFO,
        "C2S_SETSTALLINFO",
        "bddd",
        "0, -2086017856, 1, 10000000000",
        "0, item id, num, price");

    INSERT(S2C_REMOVENPC,
        "S2C_REMOVENPC",
        "d",
        "10101",
        "npc id");    

    INSERT(S2C_MSTATE,
        "S2C_MSTATE",
        "dI",
        "10101, 65535",
        "id m64state");

    INSERT(S2C_MSTATEEX,
        "S2C_MSTATEEX",
        "I",
        "65535",
        "m64stateex");    

    INSERT(C2S_CHATTING,
        "C2S_CHATTING",
        "s",
        "/xptmxmdkdlxpaaksemfrl 643",
        "채팅창 내용");  

    INSERT(S2C_CREATEPLAYER,
        "S2C_CREATEPLAYER",
        "dsbdddwIwwwwwwwbbIssdbd",
        "10002, \"만든캐릭터\", 1, 257330, 259390, 16168, 0, 0,        0, 0, 0, 0, 0, 0, 0, 1, 1, 0, \"\", \"\", 0, 0, 0 ",
        "id, name, jobNo, x, y, z, dir, state, wearItem1, wearItem2, wearItem3, wearItem4, wearItem5, wearItem6, wearItem7, face, hair, 65mstate, guildclass, guildname, gid, flag, flagitem");  

    INSERT(S2C_REMOVEPLAYER,
        "S2C_REMOVEPLAYER",
        "d",
        "10002",
        "id");

    INSERT(S2C_GUILD,
        "S2C_GUILD",
        "bbbssbdss",
        "20, 1, 1, \"asv\", \"asv\", 0, 0, \"asv\", \"asv\"",
        "msgid, 수성숫자, 공성숫자, 수성 길드명, 리더명, 공성 타입, AID, 길드명, 리더명");

    INSERT(S2C_UPDATEPROPERTY,
        "S2C_UPDATEPROPERTY",
        "bw",
        "7, 10",
        "갱신 타입, 값");    

    INSERT(S2C_GSTATE,
        "S2C_GSTATE",
        "dI",
        "10101, 16",
        "갱신 타입, 값");    

    INSERT(S2C_CREATEMONSTER,
        "S2C_CREATEMONSTER",
        "wdddwddIIsbds",
        "283, 123456, 257330, 259390, 0, 500, 500, 0, 0, \"1\", 0, 0, \"1\"",
        "몬스터 index, 몬스터 id, x, y, dir, hp, allhp, gstate, mstate, guildname, race, gid, username");
    
    INSERT(S2C_PUTONITEM,
        "S2C_PUTONITEM",
        "ddw",
        "-20000000, -2000000004, 1318",
        "플레이어 id, 아이템 id, 아이템 index");

    INSERT(C2S_NPC,
        "C2S_NPC",
        "dbb",
        "-20000000, 0, 1",
        "npc id, 그냥0, npc마다 의미다음");

    INSERT(S2C_BATTLEFIELD_3_3,
        "S2C_BATTLEFIELD_3_3",
        "bbdddsddds",
        "6, 2, 1, 1, 1, \"test\", 2, 1, 1, \"test2\"",
        "메시지 id, ....");

    INSERT(S2C_CREATESTRUCTURE,
        "S2C_CREATESTRUCTURE",
        "wdddwddII",
        "105, 10101, 257303, 259245, 0, 0, 0, 524288, 0",
        "index, id, x, z, dir, hp, maxhp, gstate, mstate"); 

    INSERT(S2C_REMOVESTRUCTURE,
        "S2C_REMOVESTRUCTURE",
        "d",
        "10101",
        "id");

    INSERT(S2C_ACTION,
        "S2C_ACTION",
        "dbbd",
        "1, 5, 71, 1001",
        "id, action(스킬은 5번), 스킬번호, 타켓 id");

    INSERT(S2C_SKILL,
        "S2C_SKILL",
        "bddbb",
        "37, 1, 1001, 0, 1",
        "스킬번호, 스킬쓴id, 스킬맞은타켓id, 추가적인 정보?, 스킬레벨");

    INSERT(S2C_ATTACK,
        "S2C_ATTACK",
        "ddwwb",
        "1, 1001, 111, 0, 1",
        "공격한 id, 공격당한 id, 공격당한hp, 공격자 총hp, 성공유무");

    INSERT(PACKET_TEST_DEV,
        "PACKET_TEST_DEV",
        "b",
        "0",
        "의미 없음, 그때 그때마다 다름");

    INSERT(S2C_ARMY,
        "S2C_ARMY",
        "bdsbbbbm",
        "...",
        "...");

    INSERT(S2C_HAPPY_HOUR,
        "S2C_HAPPY_HOUR",
        "bbbb",
        "1, 15, 5, 12",
        "타입, 버프1, 버프2, 버프3");

    INSERT(S2C_PLAYER_SUMMON,
        "S2C_PLAYER_SUMMON",
        "b",
        "9",
        "타입, 타입에 따라 다름...");    

    INSERT(S2C_PARTYINFO,
        "S2C_PARTYINFO",
        "bdsbbwwwwdsbbwwwwdsbbwwwwdsbbwwwwdsbbwwwwdsbbwwww",
        "6, 1, \"파티원1\", 0, 2, 200, 200, 200, 200, 2, \"파티원2\", 0, 2, 200, 200, 200, 200, 3, \"파티원3\", 0, 2, 200, 200, 200, 200, 4, \"파티원4\", 0, 2, 200, 200, 200, 200, 5, \"파티원5\", 0, 2, 200, 200, 200, 200, 6, \"파티원6\", 0, 2, 200, 200, 200, 200",
        "파티원수, id, 이름, 클래스(0 : 무사 1 : 주술사 2 : 궁수 ), 레벨, 현재피, 최대피");

}

//void CKal_IDE::ProfileingDraw(char* pStart_ ...)
//{    
//    //va_list vaList;
//    //ProfileSample* pProfileSample = NULL;
//    //char temp[256] = {0};
//    //std::string stringT;
//
//    //va_start(vaList, pStart_);
//    //pProfileSample = va_arg(vaList, ProfileSample *);
//    //va_end(vaList);
//
//    //for (int i = 0; i < 50; i++)
//    //{
//    //    if (pProfileSample[i].bValid)
//    //    {
//    //        stringT += (pProfileSample[i].szName);
//    //        stringT += " = ";
//    //        _snprintf(temp, sizeof(temp), "%f", pProfileSample[i].fPasstime);
//
//    //        stringT += temp;            
//    //        stringT += "\r\n";
//    //    }
//    //}
//
//    //SetWindowText(GetDlgItem(m_wndsInfo.m_hDlg1, IDC_EDIT4), stringT.c_str());
//}

#endif