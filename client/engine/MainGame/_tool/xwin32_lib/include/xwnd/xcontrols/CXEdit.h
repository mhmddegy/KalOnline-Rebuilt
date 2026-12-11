
#include "predeclare.h"

#ifndef _CXEDIT_H_
#define _CXEDIT_H_

/**
 * 에디트 컨트롤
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
class CXEdit
    : public CXControlWnd
{
public:
    CXEdit();
    ~CXEdit();

    //! 윈도우 생성
    virtual BOOL_ createWindow(PTCHAR_ pszText, UINT_ style_, 
                               SIZE_T_ x_, SIZE_T_ y_, SIZE_T_ width_, SIZE_T_ height_,
                               HWND parent_, SIZE_T_ id_);

    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들

    //! 윈도우 메뉴 항목 선택시 호출 메시지 page 118
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)

    //////////////////////////////////////////////////////////////////////////
    // 인터페이스 함수들

    //! 탭정지점 설정 함수
    VOID_ setTapStops(SIZE_T_* intArray_, SIZE_T_ tapSize_);

    //! 현재 에디트 박스 아래에 문자열을 추가한다.
    //BOOL_ setInsertText(SIZE_T_ id_, PCHAR_ text_);

    //! 취소 함수
    VOID_ undo();
    //! 복사 함수
    VOID_ copy();
    //! 짤라내기 함수
    VOID_ cut();
    //! 붙여넣기 함수
    VOID_ paste();
    //! 범위 선택 함수
    VOID_ select(SIZE_T_ start_ = 0, SIZE_T_ end_ = -1);
    //! 현재 선택 범위 
    VOID_ getSelect(SIZE_T_& start_, SIZE_T_& end_);
    //! 범위 삭제 함수
    VOID_ clear(SIZE_T_ start_ = 0, SIZE_T_ end_ = -1);

    //! 변경 유무 체크
    BOOL_ isModify();
};

#endif