#include "stdafx.h"
#include "CGroup.h"

using namespace GroupSystem;

CGroup::CGroup()
{
    m_nMaxElement = 0;
    m_bCreate = false;
}

void CGroup::init(int nMaxElement)
{
    // 미리 최대 수만큼 인원을 할당 한다.
    m_nMaxElement = nMaxElement;
    m_element.resize(m_nMaxElement);
    memset( &m_element.front(), 0, sizeof(ELEMENT*) * m_nMaxElement );

    for (int i = 0; i < m_nMaxElement; ++i)
    {
        createElement(i);
    }
}

void CGroup::destroy()
{
    for (int i = 0; i < m_nMaxElement; ++i)
    {
        _destroyElement(i);
    }
}

void CGroup::_destroyElement(int nIndex)
{
    if (m_nMaxElement <= nIndex)
        return ;

    destroyElement( m_element[nIndex] );
    SAFE_DELETE( m_element[nIndex] );
}

void CGroup::clear()
{
    for (int i = 0; i < m_nMaxElement; ++i)
    {
        clearElement(i);
    }

    setCreate( false );
}

bool CGroup::clearElement(int nIndex)
{
    if (nIndex < 0 || m_nMaxElement <= nIndex)
        return false;
    
    // 그룹 정보를 삭제한다. 인덱스 정보는 삭제하지 않는다.
    m_element[nIndex]->m_nUnique &= 0x0000ffff;

    return true;
}

void CGroup::aligned()
{
    int nCount = 0;

    for (int i = 0; i < m_nMaxElement; ++i)
    {
        if (m_element[i] && m_element[i]->m_nUnique != 0)
        {
            // 현재 인덱스를 순차적으로 재 정렬 한다.
            m_element[i]->m_nUnique &= (0xffff0000 | i);
        }
    }
}

void CGroup::createElement(int nIndex)
{
    if (m_nMaxElement <= nIndex)
        return ;

    m_element[nIndex] = NULL;
    m_element[nIndex] = createElement();

    // 생성 때 미리 인덱스를 부여한다.
    m_element[nIndex]->m_nUnique |= nIndex;
}

int CGroup::getSizeElement() 
{
    int nCount = 0;

    for (int i = 0; i < m_nMaxElement; ++i)
    {
        if (m_element[i] && ( (m_element[i]->m_nUnique & 0xffff0000) != 0) )
            ++nCount;
    }

    return nCount;
}

int CGroup::getMaxSizeElement()
{
    return m_nMaxElement;
}

ELEMENT* CGroup::getElement(int nIndex) 
{ 
    // 기본 예외 처리
    if (m_bCreate == false || nIndex < 0 || m_nMaxElement <= nIndex)
        return NULL;
    
    // 생성 유무 체크
    if ( (m_element[nIndex]->m_nUnique & 0xffff0000) == 0 )
        return NULL;
    
    return m_element[nIndex];
}

ELEMENT* CGroup::generateElement(int nUnique) 
{ 
    // 인덱스를 추출한다.
    int nIndex = nUnique & 0x0000ffff;

    // 인덱스 예외 처리
    if (nIndex < 0 || m_nMaxElement <= nIndex)
        return NULL;

    // 해당 유니크에 정보를 삽입
    m_element[nIndex]->m_nUnique |= (nUnique & 0xffff0000);


    return m_element[nIndex];
}

void CGroup::swap(CGroup* pSwap)
{
    // 모든 요소들을 교체한다.
    for (int i = 0; i < m_nMaxElement; ++i)
    {
        // 해당 요소를 모두 교환 한다.
        swapElement(m_element[i], pSwap->m_element[i]);
    }
}