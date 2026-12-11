
#include "predeclare.h"

#ifndef _CXBUTTON_H_
#define _CXBUTTON_H_


/**
 * \ingroup win32
 *
 * 버튼 컨트롤 윈도우 클래스 page 169
 * 버튼, 라디오 버튼, 체크 버튼(3스테이트버튼)
 *
 */
class CXButton
    : public CXControlWnd
{
public:
    CXButton();
    ~CXButton();

    //! 윈도우 생성
    virtual BOOL_ createWindow(PTCHAR_ pszText_, UINT_ style_, 
                               SIZE_T_ x_, SIZE_T_ y_, SIZE_T_ width_, SIZE_T_ height_,
                               HWND parent_, SIZE_T_ id_);

    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들

    //! 윈도우 메뉴 항목 선택시 호출 메시지 page 118
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 라디오 버튼의 체크 상태를 설정한다.
    virtual VOID_ checkRadioButton(SIZE_T_ firstId_, SIZE_T_ lastId_, SIZE_T_ chkId_);

    //! 라디오 버튼의 자신을 체크 상태로 설정한다.
    virtual VOID_ checkRadioButton();

    //! 비트맵 전송
    BOOL_ setBitmapImage(CXBitmap* bit_);
    //! 아이콘 전송
    BOOL_ setIconImage(CXIcon* icon_);

};

#endif