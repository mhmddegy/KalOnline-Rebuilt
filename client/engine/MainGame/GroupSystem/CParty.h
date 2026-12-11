
#ifndef _CPARTY_H_
#define _CPARTY_H_

#include "CGroup.h"

namespace GroupSystem
{
    /**
     *	파티 관리 클래스
     *  칼 온라인의 기본 그룹 이다.
     *	
     * \date 2008-12-26
     * \developer oen 
     */
    class CParty
        : public CGroup
    {
    public:

        /// 요소를 생성 한다.
        virtual ELEMENT* createElement();

        /// 해당 요소의 메모리를 삭제한다.
        virtual void destroyElement(ELEMENT* pElement);

        /// 하나의 요소를 교환 한다. ( 반드시 상속 받아 구현 한다 )
        virtual bool swapElement(ELEMENT* pOri, ELEMENT* pDest);

        /// 요소 초기화
        virtual bool clearElement(int nIndex);

    protected:
    private:

    };

    #include "CParty.inl"

} //end namespace

#endif