
#ifndef _CRAIDER_H_
#define _CRAIDER_H_

#include "CGroup.h"

namespace GroupSystem
{
    /**
     *	공격대 관리 클래스
     *  파티 보다 상위 그룹 클래스
     *  파티가 모여 공격대를 형성 한다.
     *  하지만 나머지 관리적인 측면에서는 파티의 개념과 동일하다.      
     *	
     * \date 2008-12-26
     * \developer oen 
     */
    class CRaider
        : public CGroup
    {
    public:

        /// 요소를 생성 한다.
        virtual ELEMENT* createElement();

        /// 하나의 요소를 교환 한다. ( 반드시 상속 받아 구현 한다 )
        virtual bool swapElement(ELEMENT* pOri, ELEMENT* pDest);

        /// 각 요소별 전체 공대원을 출력한다. ( -1 일 경우 모든 요소의 모든 공대원 수 출력 )
        int getSizePartyMember(int nElementIndex = -1);

        /// 요소 초기화
        virtual bool clearElement(int nIndex);

    protected:
    private:

    };

    #include "CRaider.inl"

} //end namespace

#endif