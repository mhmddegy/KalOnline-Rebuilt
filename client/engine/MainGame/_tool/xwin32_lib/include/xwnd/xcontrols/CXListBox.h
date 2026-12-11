
#include "predeclare.h"

#ifndef _CXLISTBOX_H_
#define _CXLISTBOX_H_

/**
 * 리스트 박스 컨트롤
 * 리스트 박스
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
class CXListBox
    : public CXControlWnd
{
public:
    CXListBox();
    ~CXListBox();

    ////! 윈도우 생성
    virtual BOOL_ createWindow(PTCHAR_ pszText, UINT_ style_, 
                               SIZE_T_ x_, SIZE_T_ y_, SIZE_T_ width_, SIZE_T_ height_,
                               HWND parent_, SIZE_T_ id_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들

    //! 윈도우 메뉴 항목 선택시 호출 메시지 page 118
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 인터페이스

    //! 탭정지점 설정 함수
    VOID_ setTapStops(SIZE_T_* intArray_, SIZE_T_ tapSize_);

    //! 문자열 삽입 함수
    VOID_ insertString(PCHAR_ str_);
};

#endif