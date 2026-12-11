
#include "predeclare.h"

#ifndef _CXHOOK_H_
#define _CXHOOK_H_

/**
 * 후킹 클래스
 *
 */
class CXHook
{
public:
    CXHook();
    ~CXHook();

    //! 후킹 콜백 함수
    XWIN32_FUN LRESULT CALLBACK hookFun(SIZE_T_ code_, WPARAM wParam_, LPARAM lParam_);

    //! 후킹 설정
    XWIN32_FUN VOID_ setHook(CXWnd* myWnd_);
    //! 후킹 해제
    XWIN32_FUN BOOL_ unHook();

    //! 후킹과 컨낵팅 된 윈도우 출력
    XWIN32_FUN CXWnd* getMyWnd();
    //! 후킹과 컨낵팅 할 윈도우 설정
    XWIN32_FUN VOID_ setMyWnd(CXWnd* myWnd_);

private:
    static HHOOK m_hHook;       //<! 후킹 정보 구조체
    static CXWnd* m_myWnd;      //<! 후킹 컨낵팅 윈도우
};

#endif