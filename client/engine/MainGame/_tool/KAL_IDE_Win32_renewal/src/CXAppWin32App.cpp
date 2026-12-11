#include "../StdAfx.h"

#if defined(DEF_COSMO_DEVELOPER_VER) && defined(DEF_KAL_IDE_081114)

#include "../include/CXAppWin32App.h"

//! 반드시 자신의 어플을 생성 해주어야 관리된다!
XWIN32_APP(CXAppWin32App);

CXAppWin32App::CXAppWin32App()
{

}

CXAppWin32App::~CXAppWin32App()
{

}

BOOL_ CXAppWin32App::createWndClass(HINSTANCE hInstance_)
{
    // 윈도우 클래스 명 설정
    strcpy(m_szWindowsClass, "kalIDE");

    WNDCLASS_DESC wcd;

    // 윈도우 클래스 설정
    wcd.style = CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS;
    wcd.cbClsExtra = wcd.cbWndExtra = 0;
    wcd.hIcon = LoadIcon(getInstance(), IDI_APPLICATION);
    wcd.hCursor = LoadCursor(getInstance(), IDI_APPLICATION);
    wcd.hbrBackground = (HBRUSH)GetStockObject(LTGRAY_BRUSH);
    wcd.lpszClassName = m_szWindowsClass;
    //wcd.lpszMenuName = MAKEINTRESOURCE(IDC_WIN32);
    wcd.hIconSm = NULL_;
    //wcd.hAccel = LoadAccelerators(getInstance(), IDI_APPLICATION);

    registerWndClass(wcd);

    return TRUE_;
}

BOOL_ CXAppWin32App::createInstance(HINSTANCE hInstance_, LPTSTR psCmdLine_, SIZE_T_ nCmdShow_)
{
    // 프레임 윈도우 생성
    m_MyFrameWnd.createWindow(hInstance_, m_szWindowsClass, NULL_, nCmdShow_, 1);

    return TRUE_;
}

VOID_ CXAppWin32App::destroyInstance()
{    

    // 어플리케이션 끝처리를 한다.
    CXWin32App::destroyInstance();
}

#endif