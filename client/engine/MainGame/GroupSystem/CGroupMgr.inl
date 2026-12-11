inline GROUP_INFO* CGroupMgr::getEditGroup()
{
    return &m_Group;
}

inline GROUP_INFO* CGroupMgr::getCreateEditGroup()
{
    return &m_CreateGroup;
}

inline void CGroupMgr::setEditGroupUnique(int nType, int nIndex)
{
    m_Group.nUnique = makeUnique(nType, nIndex);
}

inline int CGroupMgr::makeUnique(int nType, int nIndex)
{
    return (nType) | (nIndex);
}

inline int CGroupMgr::_getType(int nUnique)
{
    return nUnique & 0xffff0000;
}

inline int CGroupMgr::_getIndex(int nUnique)
{
    return nUnique & 0x0000ffff;
}

inline int CGroupMgr::_getTeamSector()
{
    // 현재 팀은 1개 뿐이므로 무조건 0번 인덱스 출력
    return m_Group.nTeamIndex;
}

inline int CGroupMgr::_getRaiderSector()
{
    // 하나의 팀당 공대는 총 5개가 존재한다.
    return m_Group.nTeamIndex * m_CreateGroup.nTeamIndex + m_Group.nRaiderIndex;
}

inline int CGroupMgr::_getPartySector()
{
    // 하나의 팀당 파티는 팀 * 공대 * 파티 수 이다.
    return m_Group.nTeamIndex * m_CreateGroup.nTeamIndex * m_CreateGroup.nRaiderIndex + m_Group.nRaiderIndex * m_CreateGroup.nRaiderIndex + m_Group.nPartyIndex;
}

inline bool CGroupMgr::isUpdateNotifier()
{
    return m_bUpdate;
}

inline void CGroupMgr::switchingNotifier()
{
    m_bUpdate = !m_bUpdate;
}

inline void CGroupMgr::_setUpdate(bool bUpdate)
{
    m_bUpdate = bUpdate;
}

inline void CGroupMgr::onNotifier()
{
    _setUpdate(true);
}

inline void CGroupMgr::offNotifier()
{
    _setUpdate(false);
}

inline int CGroupMgr::getMaxSizePartyMember()
{
    return m_CreateGroup.nPartyIndex;
}

inline int CGroupMgr::getMaxSizeRaiderMember()
{
    return m_CreateGroup.nRaiderIndex;
}

inline int CGroupMgr::getMaxSizeTeamMember()
{
    return m_CreateGroup.nTeamIndex;
}