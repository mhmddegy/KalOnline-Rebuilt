
#ifndef _CTEAM_H_
#define _CTEAM_H_

#include "CGroup.h"

namespace GroupSystem
{
    /**
     *	팀 관리 클래스
     *  공격대가 모여 하나의 팀을 이룬다. 
     *  나머지 설명은 공격대와 동일. ( 공격대 설명 참조 )
     *	
     * \date 2008-12-26
     * \developer oen 
     */
    class CTeam
        : public CGroup
    {
    public:

        /// 요소를 생성 한다.
        virtual ELEMENT* createElement();

        /// 하나의 요소를 교환 한다. ( 반드시 상속 받아 구현 한다 )
        virtual bool swapElement(ELEMENT* pOri, ELEMENT* pDest);

        /// 각 요소별 팀원을 출력한다. ( -1 일 경우 모든 요소의 모든 팀원 수 출력 )
        int getSizeRaiderMember(int nElementIndex = -1);

        /// 요소 초기화
        virtual bool clearElement(int nIndex);

    protected:
    private:

    };

    #include "CTeam.inl"

} //end namespace

#endif