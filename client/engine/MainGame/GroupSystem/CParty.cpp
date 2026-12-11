#include "stdafx.h"
#include "CParty.h"

using namespace GroupSystem;

ELEMENT* CParty::createElement()
{
    PARTY_ELEMENT* pEle = new PARTY_ELEMENT;
    memset( pEle, 0, sizeof(PARTY_ELEMENT) );

    // 멤버 변수의 메모리를 미리 할당 한다.
    pEle->m_pMemberInfo = new PartyMember(0, "", 0, 0, 0);

    return pEle;
}

void CParty::destroyElement(ELEMENT* pElement)
{
    PARTY_ELEMENT* pPartEle = (PARTY_ELEMENT*)pElement;
    SAFE_DELETE ( pPartEle->m_pMemberInfo );
}

bool CParty::clearElement(int nIndex)
{
    return CGroup::clearElement(nIndex);
}

bool CParty::swapElement(ELEMENT* pOri, ELEMENT* pDest)
{
    PARTY_ELEMENT* pPartyOri = (PARTY_ELEMENT*)pOri;
    PARTY_ELEMENT* pPartyDest = (PARTY_ELEMENT*)pDest;

    if (pPartyOri && pPartyDest)
    {
        // 데이터를 교체 한다.        
        std::swap(pPartyOri->m_pMemberInfo, pPartyDest->m_pMemberInfo);

        // ...

        return true;
    }

    return false;
}