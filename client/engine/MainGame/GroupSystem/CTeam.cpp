#include "StdAfx.h"
#include "CTeam.h"
#include "CRaider.h"

using namespace GroupSystem;

ELEMENT* CTeam::createElement()
{
    ELEMENT* pEle = new TEAM_ELEMENT;
    memset( pEle, 0, sizeof(TEAM_ELEMENT) );
    return pEle;
}

bool CTeam::swapElement(ELEMENT* pOri, ELEMENT* pDest)
{
    TEAM_ELEMENT* pTeamOri = (TEAM_ELEMENT*)pOri;
    TEAM_ELEMENT* pTeamDest = (TEAM_ELEMENT*)pDest;

    if (pTeamOri && pTeamDest)
    {
        // 교체할 데이터를 교체 한다...
        if (pTeamOri->m_pRaider != NULL)
            pTeamOri->m_pRaider->swap(pTeamDest->m_pRaider);

        return true;
    }

    return false;
}

int CTeam::getSizeRaiderMember(int nElementIndex)
{
    int nSize = 0;
    TEAM_ELEMENT* pEle = NULL;

    for (int i = 0; i < getMaxSizeElement(); ++i)
    {
        // -1 일 경우 혹은 인덱스가 같을 경우 숫자를 카운팅
        if (i == nElementIndex || nElementIndex == -1)
        {
            if ( pEle = (TEAM_ELEMENT*)getElement(i) )
            {
                if (pEle->m_pRaider)
                {
                    nSize += pEle->m_pRaider->getSizePartyMember();
                }
            }
        }
    }

    return nSize;
}

bool CTeam::clearElement(int nIndex)
{   
    if (getMaxSizeElement() <= nIndex)
        return false;

    TEAM_ELEMENT* pEle = (TEAM_ELEMENT*)getElement(nIndex);

    if (pEle)
    {
        // 아래 모든 레이더 정보 클리어!
        if (pEle->m_pRaider != NULL)
            pEle->m_pRaider->clear();
    }

    return CGroup::clearElement(nIndex);
}