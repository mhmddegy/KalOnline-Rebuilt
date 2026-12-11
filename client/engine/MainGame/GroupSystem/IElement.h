
#include <vector>
#include <string>
#include "..\KGameSysEX.h"

#ifndef _IELEMENT_H_
#define _IELEMENT_H_

namespace GroupSystem
{    
    using namespace KPartySystem;

    class CParty;
    class CRaider;

    //--------------------------------------------------------------------------------------------------------
    // 그룹 시스템의 기본 골격을 이루는 요소들을 정의 한다.
    // 파티 -> 공격대 -> 팀 으로 각각 이루어 진다.
    //--------------------------------------------------------------------------------------------------------

    // 초기 디폴트 값. 동적으로 변경이 가능 하다.
    #define MAX_PARTY_ELEMENT       6   //@ 6명이 한 파티가 된다.
    #define MAX_RAIDER_ELEMENT      3   //@ 3개의 파티가 한 공격대가 된다. 6 * 3 = 18 파티원 ( 하나의 공대에 파티원 수)
    #define MAX_TEAM_ELEMENT        5   //@ 5개의 공격대가 한 팀이 된다.   6 * 3 * 5 = 90 파티원, 5 * 3 = 15 파티

    //--------------------------------------------------------------------------------------------------------
    // 유니크란?
    // 유니크는 각 요소의 구분자 와 인덱스의 조합이며 고유 정보이다.
    // 모든 요소가 반드시 고유하게 가지고 있어야 한다.
    // 
    // 32 비트 16진수 중 상위 4자리는 그룹 고유 구분자가 차지 한다. 나머지 4자리는 인덱스 영역
    // 영역은 향후 필요에 따라 유연하게 변경 하여 사용 하면 된다.
    //--------------------------------------------------------------------------------------------------------

    /// 각 그룹 고유 구분자
    enum
    {
        RTTI_ELEMENT_PARTY  = 0x10000000,   //@ 파티
        RTTI_ELEMENT_RAIDER = 0x20000000,   //@ 공대
        RTTI_ELEMENT_TEAM   = 0x40000000,   //@ 팀
    };

    /// 권한 ( 여러 권한이 중첩 될 수 있다. )
    enum
    {
        PARTY_MASTER        = 0x10000000,   //@ 파티장
        RAIDER_MASTER       = 0x20000000,   //@ 공대장
        TEAM_MASTER         = 0x40000000,   //@ 팀장
    };

    /// 그룹 정보
    /// 개별 그룹을 설정하거나 얻거나 삭제 할 때 참조 된다.
    struct GROUP_INFO 
    {
        int nTeamIndex;                     //@ 팀 인덱스 ( 현재는 1개 밖에 없다... 향후 여러개도 쓸 수 있다. )
        int nRaiderIndex;                   //@ 공대 인덱스
        int nPartyIndex;                    //@ 파티 인덱스
        int nUnique;                        //@ 설정 유니크!!! ( 고유 식별자 )
    };

    /// 기본 요소 ( 그룹의 기본 요소 )
    struct ELEMENT
    {
        int m_nUnique;                      //@ 각 요소별 고유 식별자 ( 구분자 + 인덱스 )
        int m_nAuthority;                   //@ 권한
    };

    /// 파티 요소 ( 파티원 )
    struct PARTY_ELEMENT
        : public ELEMENT
    {
        PartyMember* m_pMemberInfo;         //@ 파티원 정보

        int nRaiderIndex;                   //@ 소속 공대 인덱스
        int nPartyIndex;                    //@ 소속 파티 인덱스
    };

    /// 공격대 요소 ( 공격대원 )
    struct RAIDER_ELEMENT
        : public ELEMENT
    {
        CParty* m_pParty;                   //@ 파티 ( 소속된 파티 정보 )

        int nRaiderIndex;                   //@ 소속 공대 인덱스
    };

    /// 팀 요소 ( 팀원 )
    struct TEAM_ELEMENT
        : public ELEMENT
    {
        CRaider* m_pRaider;                 //@ 공격대 ( 소속된 공대 정보 )
    };

} //end namespace

#endif