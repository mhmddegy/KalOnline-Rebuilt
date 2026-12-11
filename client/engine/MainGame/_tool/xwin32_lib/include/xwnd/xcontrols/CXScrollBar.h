
#include "predeclare.h"

#ifndef _CXSCROOLBAR_H_
#define _CXSCROOLBAR_H_

/**
 * 스크롤바 컨트롤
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
class CXScrollBar
    : public CXControlWnd
{
public:
    CXScrollBar();
    ~CXScrollBar();

    //! 윈도우 생성
    virtual BOOL_ createWindow(UINT_ style_,
                               SIZE_T_ x_, SIZE_T_ y_, SIZE_T_ width_, SIZE_T_ height_,
                               HWND parent_, SIZE_T_ id_);        

    //! 다이얼로그 컨트롤 생성 함수
    virtual BOOL_ _createDialogControl(HWND parent_, SIZE_T_ id_);

    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들

    //! 수평 스크롤 호출 메시지 page 188
    DECLARE_FUNCTION_WM_MSG(WM_HSCROLL)
    //! 수직 스크롤 호출 메시지 page 188
    DECLARE_FUNCTION_WM_MSG(WM_VSCROLL)

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 스크롤바의 범위 지정
    VOID_ setScrollRange(SIZE_T_ minpos_, SIZE_T_ maxpos_, SIZE_T_ bar_ = SB_CTL, BOOL_ rePaint_ = TRUE_);
    //! 스크롤바의 범위 출력
    VOID_ getScrollRange(SIZE_T_& minpos_, SIZE_T_& maxpos_, SIZE_T_ bar_ = SB_CTL);
    //! 스크롤 바의 현재 위치값 지정
    VOID_ setScrollPos(SIZE_T_ pos_, SIZE_T_ bar_ = SB_CTL, BOOL_ rePaint_ = TRUE_);
    //! 스크롤 바의 현재 위치값 출력
    SIZE_T_ getScrollPos(SIZE_T_ bar_);

    //! 디폴트 높이를 얻는다.
    SIZE_T_ getDefaultHeight();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 스크롤에 필요한 핸들 값을 출력
    HWND _getHWnd(SIZE_T_ type_);
};

#endif