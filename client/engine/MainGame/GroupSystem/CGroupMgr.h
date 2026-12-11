
#ifndef _CGROUPMGR_H_
#define _CGROUPMGR_H_

#include "CParty.h"
#include "CRaider.h"
#include "CTeam.h"
#include "..\GameState\TSingleton.h"

#define g_pGroupMgr GroupSystem::CGroupMgr::GetSingletonPtr()

namespace GroupSystem
{
    /**
     *	그룹 관리 클래스     
     *  싱글톤으로 전역적으로 관리 한다.
     *  개발 목표는 최대한 가볍고 능동적으로 처리 한다.
     *	
     * \date 2008-12-26 ~ 2008-12-29
     * \developer oen 
     */
    class CGroupMgr
        : public TSingleton<CGroupMgr>
    {
    public:

        CGroupMgr();
        ~CGroupMgr();

        //----------------------------------------------------------------------------------------------
        // 자료 구조 관리
        // 동적으로 그룹을 재설정 하고자 할 경우 getCreateEditGroup() 함수를
        // 호출하여 생성하고자 하는 그룹의 크기를 설정하고
        // destroy() 를 통해 기존 그룹을 파괴 init() 다시 초기화 시키면 된다.
        //----------------------------------------------------------------------------------------------

        /// 자료구조를 초기화 한다.
        void init();
        /// 자료구조를 삭제 한다.
        void clear();
        /// 자료구조를 파괴 한다.
        void destroy();

        //----------------------------------------------------------------------------------------------
        // 편집 그룹 접근 인터페이스
        //----------------------------------------------------------------------------------------------

        /// 기본 디폴트 그룹 정보 ( 초기 생성시에 자동 설정 된다. )
        const static GROUP_INFO DEFAULT_GROUP;

        /// 기본 디폴트 생성 그룹 정보 ( 초기 생성시에 자동 설정 된다. )
        const static GROUP_INFO CREATE_DEFAULT_GROUP;

        /**
         * 현재 편집 하고자 하는 그룹 정보를 출력
         *
         * 외부에서는 받드시 편집 그룹 정보를 얻어서 현재 접근 하고자 하는 그룹 정보를 설정한다.
         * ( 그래야 아래의 삭제, 생성 등의 인터페이스를 정상적으로 사용 할 수 있다. )
         *
         * 이렇게 하는 이유는 따로 편집에 대한 자료구조를 외부에서 가지고 있을 필요가 없으며
         * 추가적인 그룹 정보가 필요시에는 GROUP_INFO 이 구조체를 편집하기만 하므로 유연하게 코딩 할 수 있다.
         *
         * \return 편집 그룹 정보 포인트
         */
        GROUP_INFO* getEditGroup();
        GROUP_INFO* getCreateEditGroup();
        
        /**
         * 유니크 만 편집 할 시 사용하기 위한 인터페이스
         * 사용도가 잦으므로 유니크만 따로 편집하도록 하는 인터페이스가 필요하여 제작
         * \param nType 편집 하고자 하는 그룹 ( RTTI_XXX )
         * \param nIndex 편집 하고자 하는 그룹의 요소 인덱스
         */
        void setEditGroupUnique(int nType, int nIndex);
        
        //----------------------------------------------------------------------------------------------
        // 각 그룹 및 요소 생성 검색 및 출력 인터페이스
        //----------------------------------------------------------------------------------------------
        ELEMENT* getElement();

        CParty* getParty();
        CRaider* getRaider();
        CTeam* getTeam();

        //----------------------------------------------------------------------------------------------
        // 각 그룹 및 요소 생성 인터페이스     
        //----------------------------------------------------------------------------------------------
        ELEMENT* createElement();
        
        CParty* createParty();
        CRaider* createRaider();
        CTeam* createTeam();

        //----------------------------------------------------------------------------------------------
        // 각 그룹 및 요소 교체 인터페이스
        //----------------------------------------------------------------------------------------------
        bool swapElement(GROUP_INFO* pMoveGroup);

        bool swapParty(GROUP_INFO* pMoveGroup);
        bool swapRaider(GROUP_INFO* pMoveGroup);
        bool swapTeam(GROUP_INFO* pMoveGroup);

        //----------------------------------------------------------------------------------------------
        // 각 그룹 및 요소 삭제 인터페이스
        //----------------------------------------------------------------------------------------------
        bool deleteElement();

        bool deleteParty();
        bool deleteRaider();
        bool deleteTeam();

        //----------------------------------------------------------------------------------------------
        // 각 그룹 원소 의 사이즈 ( 실 요소수 ) 인터페이스
        //----------------------------------------------------------------------------------------------

        /// 현재 파티, 공대, 팀의 사이즈를 얻는다.
        int getSizeParty();
        int getSizeRaider();
        int getSizeTeam();

        /// 현재 파티, 공대, 팀이 가득 찼는지 살핀다.
        bool isFullParty();
        bool isFullRaider();
        bool isFullTeam();

        /// 현재 파티, 공대, 팀의 최대 요소 사이즈를 살핀다.
        int getMaxSizePartyMember();
        int getMaxSizeRaiderMember();
        int getMaxSizeTeamMember();

        //----------------------------------------------------------------------------------------------
        // 기타
        //----------------------------------------------------------------------------------------------

        /**
        *	유니크를 만들고자 하는 경우가 있으므로 해당 인터페이스를 제공 한다.
        * \param nType 편집 하고자 하는 그룹 ( RTTI_XXX )
        * \param nIndex 편집 하고자 하는 그룹의 요소 인덱스
        * \return 생성된 유니크 값
        */
        int makeUnique(int nType, int nIndex);    

        /// 변경을 감지 한다. ( 감지를 통해 드로윙 할 시기를 얻어 올 수 있다. )
        bool isUpdateNotifier();

        /// 감지기를 스위칭 한다.
        void switchingNotifier();
        void onNotifier();
        void offNotifier();

		//----------------------------------------------------------------------------------------------
		// Special Interface
		//----------------------------------------------------------------------------------------------
		
		/// 해당 id를 가진 요소를 찾는다.
		PARTY_ELEMENT* getElementFromId(int nId, GROUP_INFO* pInfo = NULL);

    protected:

        /// 자료구조를 생성한다.
        void _createTeam();
        void _createRaider();
        void _createParty();

        /// 자료구조를 삭제한다.
        void _destroyTeam();
        void _destroyRaider();
        void _destroyParty();

        /// 유니크로 부터 정보를 추출한다.
        int _getType(int nUnique);
        int _getIndex(int nUnique);

        /// 섹터를 구한다. ( 섹터라는 개념은 각 자료구조의 가상 분리 공간을 의미 한다. )
        int _getTeamSector();
        int _getRaiderSector();
        int _getPartySector();
        
        /// 요소를 얻는다.
        ELEMENT* _createElement(ELEMENT* pElement);
        
        /// 요소를 교체 시킨다.
        CGroup* _getBaseGroup(int nUnique);
        bool _swapBaseGroup(GROUP_INFO* pMoveGroup, int nUnique);

        /// 요소를 삭제한다.
        bool _deleteBaseParty(int nUnique);

        /// 업데이트를 설정한다.
        void _setUpdate(bool bUpdate);

        /// 그룹의 사이즈( 실 원소수 ) 를 얻는다.
        int _getSizeGroup(int nUnique);

    private:

        bool m_bUpdate;             //@ 변경 상태 저장
        GROUP_INFO m_Group;         //@ 현재 편집 하고자 하는 그룹 정보
        GROUP_INFO m_CreateGroup;   //@ 생성 그룹 정보 ( 팀, 공대, 파티 갯수 )

        /// 각 요소를 가지는 클래스를 가진다.
        /// 초기 생성시 미리 최대 갯수만큼 가지고 있는다.
        std::vector<CParty> m_vParties;
        std::vector<CRaider> m_vRaiders;
        std::vector<CTeam> m_vTeams;
    };

    #include "CGroupMgr.inl"

} //end namespace

#endif