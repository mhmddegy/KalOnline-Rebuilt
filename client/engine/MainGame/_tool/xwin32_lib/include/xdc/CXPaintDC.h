
#include "predeclare.h"

#ifndef _CXPAINTDC_H_
#define _CXPAINTDC_H_

/**
 * 페인트 DC 클래스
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
class CXPaintDC
    : public CXDC
{
public:
    CXPaintDC(HWND hWnd_);
    ~CXPaintDC();

    //! DC 선택
    virtual VOID_ setDC();
    //! DC 삭제
    virtual VOID_ deleteDC();

protected:

    HDC _beginPaint();
    VOID_ _endPaint();

private:

    /** PAINTSTRUCT page 63
    그리기 속도를 비약적으로 발전 시킬 수 있는 구조체(?)
    다양한 그리기 정보가 들어 있다. BeginPain()를 통해 얻어오고 EndPaint()를 통해 해제한다.
    */
    PAINTSTRUCT m_paintstruct;
};

#endif