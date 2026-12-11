
#include "predeclare.h"

#ifndef _CXSTATIC_H_
#define _CXSTATIC_H_

/**
 * 스태틱 컨트롤
 * 
 *
 * \par requirements
 * win98 or later\n
 * win2k or later\n
 * MFC\n
 * \date 2008-01-21
 * \write 
 * \author oen
 * \bug 
 */
class CXStatic
    : public CXControlWnd
{
public:
    CXStatic();
    ~CXStatic();

    //! 윈도우 생성
    virtual BOOL_ createWindow(PTCHAR_ pszText, UINT_ style_,
                               SIZE_T_ x_, SIZE_T_ y_, SIZE_T_ width_, SIZE_T_ height_,
                               HWND parent_, SIZE_T_ id_);

    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들

    //! 윈도우 메뉴 항목 선택시 호출 메시지 page 118
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    BOOL_ setBitmapImage(CXBitmap* bit_);
    BOOL_ setIconImage(CXIcon* icon_);
};

#endif