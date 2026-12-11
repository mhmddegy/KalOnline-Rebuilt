
#include "predeclare.h"

#ifndef _CXCORE_H_
#define _CXCORE_H_

/**
 * XWin32 코어 클래스
 */
class CXCore
{
public:
    CXCore();
    ~CXCore();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // system

    //! 어플을 설정한다.
    XWIN32_FUN VOID_ SetApp(CXWin32App* app_);
    //! 어플을 출력한다.
    XWIN32_FUN CXWin32App* GetApp();
    //! 모달리스 체크
    XWIN32_FUN HWND ChkModalless(HWND hWnd_);

    //! 현재 실행 중인 핸들
    XWIN32_FUN HWND GetNowHWnd();

    //! 현재 실행 중인 핸들 등록
    XWIN32_FUN VOID_ SetNowHWnd(HWND hWnd_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! DeadTime
    XWIN32_FUN VOID_ CallDeadTime();

    //! XWin32EntryPoint
    XWIN32_FUN INT_ XWin32EntryPoint(HINSTANCE hInstance_,
                                     HINSTANCE hPrevInstance_,
                                     LPTSTR    lpCmdLine_,
                                     SIZE_T_   nCmdShow_,
                                     BOOL_     bDeadTime_ = TRUE_);

    //! XWin32AddOnPointNotWinMain
    XWIN32_FUN VOID_ XWin32AddOnEntryPoint(HINSTANCE hInstance_,
                                           HINSTANCE hPrevInstance_,
                                           LPTSTR    lpCmdLine_,
                                           SIZE_T_   nCmdShow_);
    //! XWin32AddOnEndPoint()
    XWIN32_FUN INT_ XWin32AddOnEndPoint();

    //! 최상위 메시지 처리 함수
    XWIN32_FUN LRESULT CALLBACK XWin32Proc(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);   

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 핸들 등록
    XWIN32_FUN BOOL_ RegisterHandle(HWND hWnd_, CXWnd* wnd_);

    //! 핸들 삭제
    XWIN32_FUN BOOL_ DeleteHandle(HWND hWnd_);
    XWIN32_FUN VOID_ DeleteAllHandle();
    XWIN32_FUN BOOL_ ChkId(SIZE_T_ id_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 핸들이 등록되어 있는지 살펴본다.
    XWIN32_FUN BOOL_ XWin32IsHWnd(HWND hWnd_);

    //! 핸들을 통해 해당 윈도우 객체를 얻어온다
    XWIN32_FUN CXWnd* GetXWnd(HWND hWnd_);

    //! id를 통해 핸들 출력
    XWIN32_FUN HWND GetHWnd(SIZE_T_ id_);

    //! 특정 핸들을 가진 윈도우에 메시지를 전달 한다!
    XWIN32_FUN LRESULT XWin32SendMessage(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // misc

    //! 비프음을 출력한다.
    XWIN32_FUN VOID_ MessageBeep(MESSAGE_BEEP_TYPE type_);

    //! 스트링테이블에서 스트링 로드
    XWIN32_FUN INT_ LoadString(STRING_TABLE_TYPE type_, LPTSTR_ outText_, SIZE_T_ outTextSize_);
    //! 비트맵을 로딩
    XWIN32_FUN HBITMAP LoadBitmap(LPCTSTR_ name_);
    //! 아이콘 로드
    XWIN32_FUN HICON LoadIcon(LPCTSTR_ name_);
    //! 커서 로드
    XWIN32_FUN HCURSOR LoadCursor(LPCTSTR_ name_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

#if !defined(NOT_WM_MESSAGE_LOG)
    //! 윈도우 메시지 맵 로딩
    XWIN32_FUN WindowMessageMap LoadWindowMessage(LPCTSTR_ fileName_);
#endif

    //! 메시지 넘버를 통한 메시지 상수 로드
    XWIN32_FUN STDSTR_ GetWindowMessageName(SIZE_T_ id_);

    //! 메시지 상수를 통한 메시지 넘버 로드
    XWIN32_FUN SIZE_T_ GetWindowMessageId(STDSTR_ messageName_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 후크 생성
    XWIN32_FUN VOID_ CreateHook();

    //! 후크를 호출하여 윈도우 핸들을 미리 캡쳐한다.
    XWIN32_FUN VOID_ CallHook(CXWnd* wnd_);

    //! 후크 삭제
    XWIN32_FUN VOID_ RemoveHook();

    //! 후크 콜백 함수
    XWIN32_FUN LRESULT CALLBACK HookFun(SIZE_T_ code_, WPARAM wParam_, LPARAM lParam_);

private:
    // 어플 주소
    static CXWin32App* m_app;

    //! 핸들 주소 맵
    static HWNDMap m_hMap;

    //! 현재 실행 중인 핸들
    static HWND m_hWnd;

    //! 후크
    static CXHook m_hook;

    //! 후크 등록 윈도우
    static CXWnd* m_wnd;

    // 디버깅용
    static WindowMessageMap m_messageMap;
};

#endif