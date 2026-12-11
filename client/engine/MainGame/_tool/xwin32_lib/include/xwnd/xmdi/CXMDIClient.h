
#include "predeclare.h"

#ifndef _CXMDICLIENT_H_
#define _CXMDICLIENT_H_

/**
 * MDI 클라이언트 윈도우 컨트롤
 *
 */
class CXMDIClient
    : public CXControlWnd
{
public:
    CXMDIClient();
    ~CXMDIClient();

    //! 윈도우 생성
    virtual BOOL_ createWindow(PTCHAR_ pszText, UINT_ style_, 
                               SIZE_T_ x_, SIZE_T_ y_, SIZE_T_ width_, SIZE_T_ height_,
                               HWND parent_, SIZE_T_ id_);    

    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들

    //! 윈도우 메뉴 항목 선택시 호출 메시지 page 118
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)
};

#endif