#include "../StdAfx.h"

#if defined(DEF_COSMO_DEVELOPER_VER) && defined(DEF_KAL_IDE_081114)

#include "../include/CXAppFrameWnd.h"
#include "../Resource_Kal_IDE.h"

CXAppFrameWnd::CXAppFrameWnd()
{

}

CXAppFrameWnd::~CXAppFrameWnd()
{
 
}

BOOL_ CXAppFrameWnd::makeFrameWndDesc(FRAMEWND_DESC& desc_)
{
    // 윈도우 타입 설정(Xwin32용)
    desc_.type = WT_WINDOW_EX;

    // 기본 Win32 윈도우 인자 설정
    desc_.exStyle = WS_EX_OVERLAPPEDWINDOW;

    desc_.style = WS_CAPTION | WS_POPUPWINDOW | WS_CLIPSIBLINGS;    

    desc_.x = CW_USEDEFAULT;
    desc_.y = CW_USEDEFAULT;
    desc_.width = CW_USEDEFAULT;
    desc_.height = CW_USEDEFAULT;

    desc_.hMenu = NULL_;
    
    return TRUE_;
}

DEFINE_FUNCTION_WM_MSG(CXAppFrameWnd, WM_CREATE, message_, wParam_, lParam_)
{
    // 다이얼로그 생성
    m_loginDialog.createDialogBox(IDD_DIALOG1, MAKEINTRESOURCE(IDD_DIALOG1), getHWnd(), TRUE_);
    m_packetDialog.createDialogBox(IDD_DIALOG2, MAKEINTRESOURCE(IDD_DIALOG2), getHWnd(), TRUE_);
    m_charDialog.createDialogBox(IDD_DIALOG3, MAKEINTRESOURCE(IDD_DIALOG3), getHWnd(), TRUE_);

    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_WM_MSG(CXAppFrameWnd, WM_DESTROY, message_, wParam_, lParam_)
{


    return CXFrameWnd::on_WM_DESTROY(message_, wParam_, lParam_);
}

DEFINE_FUNCTION_WM_MSG(CXAppFrameWnd, WM_TIMER, message_, wParam_, lParam_) 
{

    return END_FAIL_MSG_PROCESS;
} 

DEFINE_FUNCTION_WM_MSG(CXAppFrameWnd, WM_COMMAND, message_, wParam_, lParam_)
{
    // 파람 처리
    //SIZE_T_ id      = GET_COMMAND_ID(wParam_);
    //SIZE_T_ msg     = GET_COMMAND_MSG(wParam_);
    //HWND    hWnd    = GET_COMMAND_HWND(lParam_);

    
    return CXFrameWnd::on_WM_COMMAND(message_, wParam_, lParam_);
}

DEFINE_FUNCTION_WM_MSG(CXAppFrameWnd, WM_SIZE, message_, wParam_, lParam_)
{


    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_WM_MSG(CXAppFrameWnd, WM_PAINT, message_, wParam_, lParam_)
{    
    //CXPaintDC dc(getHWnd());
    //dc.setDC();


    //dc.deleteDC();

    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_WM_MSG(CXAppFrameWnd, WM_LBUTTONDOWN, message_, wParam_, lParam_)
{


    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_WM_MSG(CXAppFrameWnd, WM_LBUTTONUP, message_, wParam_, lParam_)
{

    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_WM_MSG(CXAppFrameWnd, WM_MOUSEMOVE, message_, wParam_, lParam_) 
{

    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_WM_MSG(CXAppFrameWnd, WM_CHAR, message_, wParam_, lParam_)
{   
    CHAR_ ch = wParam_;


    return END_FAIL_MSG_PROCESS;
}

DEFINE_FUNCTION_WM_MSG(CXAppFrameWnd, WM_KEYDOWN, message_, wParam_, lParam_)
{


    return END_FAIL_MSG_PROCESS;
}

#endif