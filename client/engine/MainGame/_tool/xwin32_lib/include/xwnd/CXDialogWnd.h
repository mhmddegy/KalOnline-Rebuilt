
#include "predeclare.h"

#ifndef _CXDIALOGWND_H_
#define _CXDIALOGWND_H_

/**
 * 다이얼로그 윈도우
 *
 */
class CXDialogWnd
    : public CXWnd
{
public:
    CXDialogWnd();
    ~CXDialogWnd();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 다이얼로그 item 관련 함수들

    //! 다이얼로그 컨트롤의 정수를 구한다.
    UINT_ getDlgItemInt(SIZE_T_ id_, BOOL_* translate_ = NULL_, BOOL_ sign_ = TRUE_, HWND hWnd_ = NULL_);
    //! 다이얼로그 컨트롤의 정수를 입력한다.
    BOOL_ setDlgItemInt(SIZE_T_ id_, UINT_ value_, BOOL_ sign_ = TRUE_, HWND hWnd_ = NULL_);
    //! 다이얼로그 컨트롤의 문자열을 구한다.
    virtual UINT_ getDlgItemText(SIZE_T_ id_, LPTSTR_ text_, SIZE_T_ size_, HWND hWnd_ = NULL_);
    //! 다이얼로그 컨트롤의 문자열을 입력한다.
    virtual BOOL_ setDlgItemText(SIZE_T_ id_, LPTSTR_ text_, HWND hWnd_ = NULL_);
    //! 다이얼로그의 컨트롤의 핸들을 구한다.
    virtual HWND getDlgItem(SIZE_T_ id_, HWND hWnd_ = NULL_);
    //! 다이얼로그의 핸들로 아이디를 구한다.
    SIZE_T_ getDlgCtrlID(HWND hWnd_);
    //! 이네이블 함수
    BOOL_ enableDlgItem(BOOL_ enable_, SIZE_T_ id_);

    //! 공통 다이얼로그의 에러를 검출한다.
    UINT_ commdlgExtendError();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 다이얼로그 item 메시지 관련 함수

    //! 다이얼로그에 붙은 컨트롤들에게 메시지를 전달 한다.
    virtual LRESULT sendDlgItemMessage(SIZE_T_ id_, UINT_ message_, WPARAM wParam_, LPARAM lParam_, HWND hWnd_ = NULL_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 현재 에디트 박스 아래에 문자열을 추가한다.
    BOOL_ setInsertText(SIZE_T_ id_, PCHAR_ text_);

    //! 리스트 박스의 폴더 속성 설정
    VOID_ dlgDirList(HWND hWnd_, LPSTR_ folder_, SIZE_T_ id_,  SIZE_T_ k_, UINT_ flags_);
    //! 리스트 박스의 폴더 속성 얻기
    VOID_ dlgDirSelectEx(HWND hWnd_, LPSTR_ outStr_, SIZE_T_ sizeStr_, SIZE_T_ id_);

    //! 다이얼로그의 버튼의 상태 체크
    BOOL_ checkDlgButton(HWND hWnd_, SIZE_T_ id_, DWORD_ chkflags_);
    //! 다이얼로그의 버튼의 체크 출력
    BOOL_ isDlgButtonChecked(HWND hWnd_, SIZE_T_ id_);

protected:

};

#endif
