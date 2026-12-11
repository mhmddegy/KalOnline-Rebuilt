
#include "predeclare.h"

#ifndef _CXCOMBOBOX_H_
#define _CXCOMBOBOX_H_

/**
 * 콤보 박스 컨트롤
 *
 * \par requirements
 * win98 or later\n
 * win2k or later\n
 * 
 * \date 2008-01-21
 * \write
 * \author oen
 * \bug 
 */
class CXComboBox
    : public CXControlWnd
{
public:
    CXComboBox();
    ~CXComboBox();

    ////! 윈도우 생성
    virtual BOOL_ createWindow(PTCHAR_ pszText, UINT_ style_, 
                               SIZE_T_ x_, SIZE_T_ y_, SIZE_T_ width_, SIZE_T_ height_,
                               HWND parent_, SIZE_T_ id_);

    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들

    //! 윈도우 메뉴 항목 선택시 호출 메시지 page 118
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 콤보박스 초기화
    VOID_ initContents();
    //! 문자열 삽입 함수
    VOID_ insertString(PCHAR_ str_);
    //! 현재 커서 설정
    VOID_ setCursor(SIZE_T_ index_);    
};

#endif