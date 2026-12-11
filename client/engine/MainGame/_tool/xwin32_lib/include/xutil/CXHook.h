
#include "predeclare.h"

#ifndef _CXHOOK_H_
#define _CXHOOK_H_

/**
 * 후크 클래스
 *
 */
class CXHook
{
public:
    CXHook();
    ~CXHook();

    //! 형변환 제공
    operator HHOOK();

    //! 윈도우 핸들
    CXWnd* getXWnd();

    //! 후크 생성
    HHOOK createHook(SIZE_T_ hookType_, HOOKPROC hookFun_, CXWnd* xWnd_ = NULL_, HINSTANCE hInstance_ = NULL_, DWORD_ threadId_ = NULL_);

    //! 다음 후크 핸들 호출
    LRESULT callNextHookEx(SIZE_T_ code_, WPARAM wParam_, LPARAM lParam_);

    //! 후크 삭제
    BOOL_ removeHook();

private:

    CXWnd* m_xWnd;          //<! x윈도우 핸들
    HHOOK m_hook;           //<! 후크 핸들
};

#endif