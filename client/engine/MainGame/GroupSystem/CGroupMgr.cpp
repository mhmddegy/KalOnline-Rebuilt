#include "stdafx.h"
#include "CGroupMgr.h"

using namespace GroupSystem;

const GROUP_INFO CGroupMgr::DEFAULT_GROUP           = { 0, 0, 0, RTTI_ELEMENT_PARTY };
const GROUP_INFO CGroupMgr::CREATE_DEFAULT_GROUP    = { MAX_TEAM_ELEMENT, MAX_RAIDER_ELEMENT, MAX_PARTY_ELEMENT, RTTI_ELEMENT_PARTY };

CGroupMgr::CGroupMgr()
{
    m_Group = DEFAULT_GROUP;
    m_CreateGroup = CREATE_DEFAULT_GROUP;
    init();
}

CGroupMgr::~CGroupMgr()
{
    destroy();
}

void CGroupMgr::_createParty()
{
    // 기본 15 파티가 생성된다.
    m_vParties.resize( getMaxSizeTeamMember() * getMaxSizeRaiderMember() );

    // 모든 파티를 초기화 한다.
    for (size_t i = 0; i < m_vParties.size(); ++i)
    {
        // 기본적으로 파티는 6명으로 이뤄진다.
        m_vParties[i].init( getMaxSizePartyMember() );
    }
}

void CGroupMgr::_createRaider()
{
    // 기본 5개의 공대가 생성된다.
    m_vRaiders.resize( getMaxSizeTeamMember() );

    // 모든 공대를 초기화 한다.
    for (size_t i = 0; i < m_vRaiders.size(); ++i)
    {
        // 기본 공격대는 3개의 파티로 이뤄진다.
        m_vRaiders[i].init( getMaxSizeRaiderMember() );
    }
}

void CGroupMgr::_createTeam()
{
    // 기본 1개의 팀이 생성된다.
    m_vTeams.resize(1);

    // 모든 팀을 초기화 한다.
    for (size_t i = 0; i < m_vTeams.size(); ++i)
    {
        // 기본 팀은 5개의 공격대로 이뤄진다.
        m_vTeams[i].init( getMaxSizeTeamMember() );
    }
}

void CGroupMgr::_destroyParty()
{
    for (size_t i = 0; i < m_vParties.size(); ++i)
    {
        m_vParties[i].destroy();
    }

    m_vParties.clear();
}

void CGroupMgr::_destroyRaider()
{
    for (size_t i = 0; i < m_vRaiders.size(); ++i)
    {
        m_vRaiders[i].destroy();
    }

    m_vRaiders.clear();
}

void CGroupMgr::_destroyTeam()
{
    for (size_t i = 0; i < m_vTeams.size(); ++i)
    {
        m_vTeams[i].destroy();
    }

    m_vTeams.clear();
}

void CGroupMgr::init()
{
    TEAM_ELEMENT* pTeamElement = NULL;
    RAIDER_ELEMENT* pRaiderElement = NULL;
    PARTY_ELEMENT* pPartyElement = NULL;
    
    // 그룹 생성
    _createTeam();
    _createRaider();
    _createParty();

    // 그룹 초기화
    m_bUpdate = false;
    m_Group = DEFAULT_GROUP;

    for (int t = 0; t < 1; ++t)
    {
        m_Group.nTeamIndex = t;

        for (int i = 0; i < getMaxSizeTeamMember(); ++i)
        {
            m_Group.nRaiderIndex = i;

            for (int j = 0; j < getMaxSizeRaiderMember(); ++j)
            {
                m_Group.nPartyIndex = j;

                for (int k = 0; k < getMaxSizePartyMember(); ++k)
                {
                    // 팀   -> 공대 링크
                    pTeamElement = (TEAM_ELEMENT*) m_vTeams[ _getTeamSector() ].generateElement(i);
                    pTeamElement->m_pRaider = &m_vRaiders[ _getRaiderSector() ];

                    // 공대 -> 파티 링크
                    pRaiderElement = (RAIDER_ELEMENT*) m_vRaiders[ _getRaiderSector() ].generateElement(j);
                    pRaiderElement->m_pParty = &m_vParties[ _getPartySector() ];
                    pRaiderElement->nRaiderIndex = i;

                    // 파티 -> 공대, 파티 링크
                    pPartyElement = (PARTY_ELEMENT*) m_vParties[ _getPartySector() ].generateElement(k);
                    pPartyElement->nRaiderIndex = i;
                    pPartyElement->nPartyIndex = j;
                }
            }
        }
    }

    // 초기 그룹 정보 설정
    m_Group = DEFAULT_GROUP;
}

void CGroupMgr::clear()
{
    for (size_t i = 0; i < m_vTeams.size(); ++i)
        m_vTeams[i].clear();
    for (size_t i = 0; i < m_vRaiders.size(); ++i)
        m_vRaiders[i].clear();
    for (size_t i = 0; i < m_vParties.size(); ++i)
        m_vParties[i].clear();
}

void CGroupMgr::destroy()
{
    _destroyTeam();
    _destroyRaider();
    _destroyParty();
}

//----------------------------------------------------------------------------------------------
// 각 그룹 생성 검색 함수.
//----------------------------------------------------------------------------------------------

ELEMENT* CGroupMgr::getElement()
{
    if (m_Group.nUnique & RTTI_ELEMENT_TEAM)
    {
        if (getTeam() != NULL)
            return (m_vTeams[ _getTeamSector() ].getElement( _getIndex(m_Group.nUnique) ));
    }
    else if (m_Group.nUnique & RTTI_ELEMENT_RAIDER)
    {
        if (getRaider() != NULL)
            return (m_vRaiders[ _getRaiderSector() ].getElement( _getIndex(m_Group.nUnique) ));
    }
    else if (m_Group.nUnique & RTTI_ELEMENT_PARTY)
    {
        if (getParty() != NULL)
            return (m_vParties[ _getPartySector() ].getElement( _getIndex(m_Group.nUnique) ));
    }

    return NULL;
}

CParty* CGroupMgr::getParty()
{
    if ( getRaider() != NULL )
    {
        if ( m_vParties[ _getPartySector() ].isCreate() )
            return &m_vParties[ _getPartySector() ];
    }

    return NULL;
}

CRaider* CGroupMgr::getRaider()
{
    if ( getTeam() != NULL )
    {
        if ( m_vRaiders[ _getRaiderSector() ].isCreate() )
            return &m_vRaiders[ _getRaiderSector() ];
    }

    return NULL;
}

CTeam* CGroupMgr::getTeam()
{
    if ( m_vTeams[ _getTeamSector() ].isCreate() )
        return &m_vTeams[ _getTeamSector() ];

    return NULL;
}

//----------------------------------------------------------------------------------------------
// 각 그룹 생성 함수.
//----------------------------------------------------------------------------------------------

ELEMENT* CGroupMgr::_createElement(ELEMENT* pElement)
{
    if (pElement && pElement->m_nUnique & 0xffff0000)
    {
        onNotifier();
        return pElement;
    }

    return NULL;
}

ELEMENT* CGroupMgr::createElement()
{
    ELEMENT* pCreateEle = NULL;

    // 팀이 없다면 팀과 팀원을 생성한다.
    if (m_Group.nUnique & RTTI_ELEMENT_TEAM || m_Group.nUnique & RTTI_ELEMENT_RAIDER || m_Group.nUnique & RTTI_ELEMENT_PARTY)
    {
        if (getTeam() == NULL)
            createTeam();
        
        pCreateEle = _createElement(m_vTeams[ _getTeamSector() ].generateElement( m_Group.nRaiderIndex | RTTI_ELEMENT_TEAM) );
    }
    // 공대가 없다면 공대와 공대원을 생성한다.
    if (m_Group.nUnique & RTTI_ELEMENT_RAIDER || m_Group.nUnique & RTTI_ELEMENT_PARTY)
    {
        if (getRaider() == NULL)
            createRaider();
        
        pCreateEle = _createElement(m_vRaiders[ _getRaiderSector() ].generateElement( m_Group.nPartyIndex | RTTI_ELEMENT_RAIDER) );
    }
    // 파티원이 없다면 파티와 파티원을 생성한다.
    if (m_Group.nUnique & RTTI_ELEMENT_PARTY)
    {
        if (getParty() == NULL)
            createParty();

        pCreateEle = _createElement(m_vParties[ _getPartySector() ].generateElement( m_Group.nUnique ) );
    }

    return pCreateEle;
}

CParty* CGroupMgr::createParty()
{
    if ( getParty() == NULL )
    {
        m_vParties[ _getPartySector() ].setCreate(true);
        return &m_vParties[ _getPartySector() ];
    }

    return NULL;
}

CRaider* CGroupMgr::createRaider()
{
    if ( getRaider() == NULL )
    {
        m_vRaiders[ _getRaiderSector() ].setCreate(true);
        return &m_vRaiders[ _getRaiderSector() ];
    }

    return NULL;
}

CTeam* CGroupMgr::createTeam()
{
    if ( getTeam() == NULL )
    {
        m_vTeams[ _getTeamSector() ].setCreate(true);
        return &m_vTeams[ _getTeamSector() ];
    }

    return NULL;
}

//----------------------------------------------------------------------------------------------
// 각 그룹의 원소를 교체 시킨다.
//----------------------------------------------------------------------------------------------

bool CGroupMgr::swapElement(GROUP_INFO* pMoveGroup)
{    
    ELEMENT* pOri = NULL;
    ELEMENT* pDest = NULL; 

    // 현재 요소를 찾는다.
    pOri = getElement();

    if (pOri == NULL) 
        return false;

    // 둘을 교체한다.
    std::swap(*pMoveGroup, m_Group);
    // 이동시킬 쪽을 찾는다.
    pDest = getElement();

    if (pDest == NULL) 
    {
        std::swap(*pMoveGroup, m_Group);
        return false;
    }

    // 원래대로 돌린다.
    std::swap(*pMoveGroup, m_Group);

    // 데이터를 교체 한다.
    CGroup* pGroup = _getBaseGroup(m_Group.nUnique);

    if (pGroup == NULL) 
        return false;
    
    pGroup->swapElement(pOri, pDest);
    onNotifier();
    return true;
}

CGroup* CGroupMgr::_getBaseGroup(int nUnique)
{
    if (_getType(nUnique) == RTTI_ELEMENT_PARTY)
        return getParty();
    else if (_getType(nUnique) == RTTI_ELEMENT_RAIDER)
        return getRaider();
    else if (_getType(nUnique) == RTTI_ELEMENT_TEAM)
        return getTeam();

    return NULL;
}

bool CGroupMgr::_swapBaseGroup(GROUP_INFO* pMoveGroup, int nUnique)
{
    CGroup* pOri = NULL;
    CGroup* pDest = NULL;

    // 현재 요소를 찾는다.
    pOri = _getBaseGroup(nUnique);

    if (pOri == NULL) return false;

    // 둘을 교체한다.
    std::swap(*pMoveGroup, m_Group);
    // 이동시킬 쪽을 찾는다.
    pDest = _getBaseGroup(nUnique);

    if (pDest == NULL) 
    {
        std::swap(*pMoveGroup, m_Group);
        return false;
    }

    // 원래대로 돌린다.
    std::swap(*pMoveGroup, m_Group);

    // 모든 파티원들을 교체한다.
    pOri->swap(pDest);
    onNotifier();
    return true;
}

bool CGroupMgr::swapParty(GROUP_INFO* pMoveGroup)
{
    return _swapBaseGroup(pMoveGroup, RTTI_ELEMENT_PARTY);
}

bool CGroupMgr::swapRaider(GROUP_INFO* pMoveGroup)
{
    return _swapBaseGroup(pMoveGroup, RTTI_ELEMENT_RAIDER);
}

bool CGroupMgr::swapTeam(GROUP_INFO* pMoveGroup)
{
    return _swapBaseGroup(pMoveGroup, RTTI_ELEMENT_TEAM);
}

//----------------------------------------------------------------------------------------------
// 요소를 삭제 한다.
//----------------------------------------------------------------------------------------------

bool CGroupMgr::deleteElement()
{
    CGroup* pGroup = NULL;

    // 현재 요소를 관리하는 클래스를 얻어 삭제하도록 명령
    if (m_Group.nUnique & RTTI_ELEMENT_TEAM)
        pGroup = getTeam();
    else if (m_Group.nUnique & RTTI_ELEMENT_RAIDER)
        pGroup = getRaider();
    else if (m_Group.nUnique & RTTI_ELEMENT_PARTY)
        pGroup = getParty();

    if (pGroup != NULL)
    {
        onNotifier();
        return pGroup->clearElement( _getIndex(m_Group.nUnique) );
    }

    return false;
}

bool CGroupMgr::_deleteBaseParty(int nUnique)
{
    CGroup* pGroup = NULL;

    // 현재 요소를 관리하는 클래스를 얻어 삭제하도록 명령
    if (nUnique & RTTI_ELEMENT_TEAM)
        pGroup = getTeam();
    else if (nUnique & RTTI_ELEMENT_RAIDER)
        pGroup = getRaider();
    else if (nUnique & RTTI_ELEMENT_PARTY)
        pGroup = getParty();

    if (pGroup != NULL)
    {
        // 생성 상태를 false 로 하고 데이터를 모두 클리어 한다.        
        pGroup->clear();
        onNotifier();
        return true;
    }

    return false;
}

bool CGroupMgr::deleteParty()
{
    return _deleteBaseParty(RTTI_ELEMENT_PARTY);
}

bool CGroupMgr::deleteRaider()
{
    return _deleteBaseParty(RTTI_ELEMENT_RAIDER);
}

bool CGroupMgr::deleteTeam()
{
    return _deleteBaseParty(RTTI_ELEMENT_TEAM);
}

//----------------------------------------------------------------------------------------------
// 각 그룹 원소 의 사이즈 인터페이스
//----------------------------------------------------------------------------------------------

int CGroupMgr::_getSizeGroup(int nUnique)
{
    CGroup* pGroup = NULL;
    
    if (nUnique | RTTI_ELEMENT_TEAM)
        pGroup = getTeam();
    else if (nUnique | RTTI_ELEMENT_RAIDER)
        pGroup = getRaider();
    else if (nUnique | RTTI_ELEMENT_PARTY)
        pGroup = getParty();

    if (pGroup)
        return pGroup->getSizeElement();

    return 0;
}

int CGroupMgr::getSizeTeam()
{
    return _getSizeGroup(RTTI_ELEMENT_TEAM);
}

int CGroupMgr::getSizeRaider()
{
    return _getSizeGroup(RTTI_ELEMENT_RAIDER);
}

int CGroupMgr::getSizeParty()
{
    return _getSizeGroup(RTTI_ELEMENT_PARTY);
}

bool CGroupMgr::isFullParty()
{
    return ( getSizeParty() == getMaxSizePartyMember() );
}

bool CGroupMgr::isFullRaider()
{
    return ( getSizeRaider() == getMaxSizeRaiderMember() * getMaxSizePartyMember() );
}

bool CGroupMgr::isFullTeam()
{
    return ( getSizeTeam() == getMaxSizeTeamMember() * getMaxSizeRaiderMember() * getMaxSizePartyMember() );
}

//----------------------------------------------------------------------------------------------
// Special Interface
//----------------------------------------------------------------------------------------------

PARTY_ELEMENT* CGroupMgr::getElementFromId(int nId, GROUP_INFO* pInfo)
{
	PARTY_ELEMENT* pPartyEle = NULL;

	if (nId == 0)
		return pPartyEle;

	GROUP_INFO temp = m_Group;
	m_Group = DEFAULT_GROUP;

	for (int t = 0; t < 1; ++t)
	{
		m_Group.nTeamIndex = t;

		for (int i = 0; i < getMaxSizeTeamMember(); ++i)
		{
			m_Group.nRaiderIndex = i;

			for (int j = 0; j < getMaxSizeRaiderMember(); ++j)
			{
				m_Group.nPartyIndex = j;

				for (int k = 0; k < getMaxSizeRaiderMember(); ++k)
				{
					setEditGroupUnique(RTTI_ELEMENT_PARTY, k);
					pPartyEle = (PARTY_ELEMENT*)getElement();

					if (pPartyEle)
					{
						if (pPartyEle->m_pMemberInfo->id == nId)
						{
							if (pInfo)
							{
								memset( pInfo, 0, sizeof(GROUP_INFO) );
								*pInfo = m_Group;
							}
						
							goto end;
						}
					}

					pPartyEle = NULL;
				}
			}
		}
	}

end:

	m_Group = temp;
	return pPartyEle;
}