
#include "../predeclare.h"

#ifndef _CXAPPWIN32APP_H_
#define _CXAPPWIN32APP_H_

/**
 * xwin32 app
 *
 * \date 2008-04-28
 * \write 
 * \author oen
 * \bug 
 */
class CXAppWin32App
    : public CXWin32App
{
public:
    CXAppWin32App();
    ~CXAppWin32App();

    //! 윈도우 클래스 생성
    virtual BOOL_ createWndClass(HINSTANCE hInstance_);

    //! 인스턴스 생성
    virtual BOOL_ createInstance(HINSTANCE hInstance_, LPTSTR psCmdLine_, SIZE_T_ nCmdShow_);

    //! 끝처리
    virtual VOID_ destroyInstance();
    
private:
    
    CXAppFrameWnd m_MyFrameWnd;                 //!< 메인 프레임 윈도우
    TCHAR_ m_szWindowsClass[MAX_LOADSTRING];    //!< 메인 윈도우 클래스명    
};

#endif