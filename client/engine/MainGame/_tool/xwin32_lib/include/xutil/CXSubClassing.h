
#include "predeclare.h"

#ifndef _CXSUBCLASSING_H_
#define _CXSUBCLASSING_H_

/**
 * 서브 클래싱 유틸클래스
 *
 */
class CXSubClassing
{
public:
    CXSubClassing();
    ~CXSubClassing();

    enum
    {
        NO_SUBCLASSING = 0,
        LOCAL_SUBCLASSING,
        GLOBAL_SUBCLASSING,
        SUPER_SUBCLASSING,
    };

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 해당 핸들 윈도우를 지역 서브클래싱한다. (서브클래싱은 다른 프로세스에는 영향을 주지 않는다.)
    WNDPROC createLocalSubClassing(CXWnd* xWnd_, WNDPROC subFun_, CXWnd* xOriWnd_ = NULL_);
    //! 해당 핸들 윈도우를 전역 서브클래싱한다.
    WNDPROC createGlobalSubClassing(CXWnd* xWnd_, WNDPROC subFun_, CXWnd* xOriWnd_ = NULL_);
    //! 슈퍼 클래싱
    WNDPROC createSuperSubClassing(CXWnd* xWnd_, LPCTSTR_ className_, LPCTSTR_ newClassName, WNDPROC subFun_, CXWnd* xOriWnd_ = NULL_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 서브 클래싱 전의 원본 윈도우 메시지 처리 함수를 호출할 때 사용
    LRESULT callWindowProc(UINT_ msg_, WPARAM wParam_, LPARAM lParam_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 클래싱 삭제
    WNDPROC removeSubClassing();

    //////////////////////////////////////////////////////////////////////////
    // 인터페이스 함수

    //! 클래싱 당한 윈도우 출력
    CXWnd* getXWnd();
    //! 클래싱 한 윈도우 출력
    CXWnd* getOriginXWnd();
    //! 서브 클래싱 유무 출력
    BOOL_ isSubClassing();

private:

    SIZE_T_ m_flags;        //<! 클래싱 상태값

    CXWnd* m_xWnd;          //<! 서브클래싱 당한윈도우 포인터
    CXWnd* m_xOriginWnd;    //<! 서브클래싱 명령한 윈도우 포인터

    WNDPROC m_oriWndProc;   //<! 원본 wndProc 함수 포인터
};

#endif