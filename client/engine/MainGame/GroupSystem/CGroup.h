
#ifndef _CGROUP_H_
#define _CGROUP_H_

#include "IElement.h"

namespace GroupSystem
{
    /**
     *	그룹 클래스
     *  기본 베이스 클래스
     *  그룹의 모든 기본적인 기능을 가지고 있다.
     *  나머지 개별 그룹에 국한된 기능들은 개별 그룹이 상속 받아 구현 하면 된다.
     *	
     * \date 2008-12-26
     * \developer oen 
     */
    class CGroup
    {
    public:

        CGroup();
        virtual ~CGroup() {}

        /// 초기화 및 삭제
        virtual void init(int nMaxElement);
        virtual void destroy();

        /// 파티원 정보를 모두 초기화 한다.
        void clear();

        /// 생성 유무를 출력
        bool isCreate();
        void setCreate(bool bCreate);

        /// 요소 수 출력
        int getSizeElement();
        int getMaxSizeElement();

        /// 요소 정보 출력
        ELEMENT* getElement(int nIndex);

        /// 모든 요소를 교환 한다.
        void swap(CGroup* pSwap);

        //---------------------------------------------------------------------------------------
        // 다형성 함수들 ( 각 그룹별로 특화되게 사용 하면 된다. )
        //---------------------------------------------------------------------------------------

        /// 요소를 생성 한다. ( 초기 메모리로 부터 할당시 요소별로 1번만 호출 된다. )
        virtual ELEMENT* createElement() { return NULL; }
        /// 요소를 발생 한다. ( 생성은 메모리로 부터 처음 1번만 만드는 것이고 발생은 삭제 후 다시 발생 시킨다는 의미 이다. )
        virtual ELEMENT* generateElement(int nUnique);
        /// 요소의 메모리를 삭제한다.
        virtual void destroyElement(ELEMENT* pElement) {}
        /// 요소를 리셋 한다.
        virtual bool clearElement(int nIndex);
        /// 하나의 요소를 교환 한다. ( 반드시 상속 받아 구현 한다 )
        virtual bool swapElement(ELEMENT* pOri, ELEMENT* pDest) { return false; }

    protected:

        /// 해당 요소의 메모리를 삭제한다.
        void _destroyElement(int nIndex);

        /// 요소를 생성 한다.
        void createElement(int nIndex);

        /// 요소의 인덱스를 정렬한다.
        void aligned();

    private:
        
        bool m_bCreate;                     //@ 생성 유무
        int m_nMaxElement;                  //@ 최대 갯수
        std::vector<ELEMENT*> m_element;    //@ 요소 정보 ( 사용할 만큼 미리 할당 해 놓는다 )
    };

    #include "CGroup.inl"

} //end namespace

#endif