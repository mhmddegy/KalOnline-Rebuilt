
#include "predeclare.h"

#ifndef _CXMEMDC_H_
#define _CXMEMDC_H_

/**
 * 메모리 DC 클래스
 *
 * \par requirements
 * win98 or later\n
 * win2k or later\n
 * MFC\n
 * \date 2008-01-18
 * \write 
 * \author oen
 * \bug 
 */
class CXMemDC
    : public CXDC
{
public:
    CXMemDC();
    ~CXMemDC();

    //! DC 선택
    virtual VOID_ createMemDC(CXDC* xdc);
    //! DC 삭제
    virtual VOID_ deleteDC();

protected:

    HDC _createCompatibleDC(CXDC* xdc);
    VOID_ _deleteDC();

private:

    //HDC m_memDC;

};

#endif