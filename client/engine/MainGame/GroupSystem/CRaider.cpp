#include "StdAfx.h"
#include "CRaider.h"
#include "CParty.h"

using namespace GroupSystem;

ELEMENT* CRaider::createElement()
{
    ELEMENT* pEle = new RAIDER_ELEMENT;
    memset( pEle, 0, sizeof(RAIDER_ELEMENT) );
    return pEle;
}

bool CRaider::swapElement(ELEMENT* pOri, ELEMENT* pDest)
{
    RAIDER_ELEMENT* pRaiderOri = (RAIDER_ELEMENT*)pOri;
    RAIDER_ELEMENT* pRaiderDest = (RAIDER_ELEMENT*)pDest;

    if (pRaiderOri && pRaiderDest)
    {
        // 교체할 데이터를 교체 한다... 
        if (pRaiderOri->m_pParty)
            pRaiderOri->m_pParty->swap(pRaiderDest->m_pParty);

        return true;
    }

    return false;
}

int CRaider::getSizePartyMember(int nElementIndex)
{
    int nSize = 0;
    RAIDER_ELEMENT* pEle = NULL;

    for (int i = 0; i < getMaxSizeElement(); ++i)
    {
        // -1 일 경우 혹은 인덱스가 같을 경우 숫자를 카운팅
        if (i == nElementIndex || nElementIndex == -1)
        {
            if ( pEle = (RAIDER_ELEMENT*)getElement(i) )
            {
                if (pEle->m_pParty)
                {
                    nSize += pEle->m_pParty->getSizeElement();
                }
            }
        }
    }

    return nSize;
}

bool CRaider::clearElement(int nIndex)
{   
    if (getMaxSizeElement() <= nIndex)
        return false;

    RAIDER_ELEMENT* pEle = (RAIDER_ELEMENT*)getElement(nIndex);

    if (pEle)
    {
        // 아래 모든 파티 정보 클리어!
        if (pEle->m_pParty)
            pEle->m_pParty->clear();
    }

    return CGroup::clearElement(nIndex);
}