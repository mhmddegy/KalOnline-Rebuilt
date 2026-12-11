#if defined(DEF_COSMO_DEVELOPER_VER) && defined(DEF_KAL_IDE_081114)

#include "../predeclare.h"

#ifndef _CXAPPFRAMEWND_H_
#define _CXAPPFRAMEWND_H_

/**
 * xwin32 프레임 윈도우
 *
 * \date 2008-04-28
 * \write 
 * \author oen
 * \bug 
 */
class CXAppFrameWnd
    : public CXFrameWnd
{
public:
    CXAppFrameWnd();
    ~CXAppFrameWnd();
    
    //! 프레임윈도우 윈도우 디스크립션 생성
    virtual BOOL_ makeFrameWndDesc(FRAMEWND_DESC& frameWndDesc_);    
    
    //! 메시지 처리 함수
    DECLARE_FUNCTION_WM_MSG(WM_CREATE)
    DECLARE_FUNCTION_WM_MSG(WM_DESTROY)
    DECLARE_FUNCTION_WM_MSG(WM_PAINT)
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)
    DECLARE_FUNCTION_WM_MSG(WM_CHAR)
    DECLARE_FUNCTION_WM_MSG(WM_KEYDOWN)
    DECLARE_FUNCTION_WM_MSG(WM_LBUTTONDOWN)
    DECLARE_FUNCTION_WM_MSG(WM_LBUTTONUP)
    DECLARE_FUNCTION_WM_MSG(WM_MOUSEMOVE)
    DECLARE_FUNCTION_WM_MSG(WM_TIMER)
    DECLARE_FUNCTION_WM_MSG(WM_SIZE)

private:

    //! 로그인 다이얼로그
    CXLoginDialogWnd m_loginDialog;

    //! 패킷스니핑 다이얼로그
    CXPacketDialogWnd m_packetDialog;

    //! 캐릭정보 다이얼로그
    CXCharInfoDialogWnd m_charDialog;    
};

#endif

#endif