#if defined(DEF_COSMO_DEVELOPER_VER) && defined(DEF_KAL_IDE_081114)

#include "../predeclare.h"

#ifndef _CXCHARINFODIALOGWND_H_
#define _CXCHARINFODIALOGWND_H_

#define CHAR_DLG_REG_SUB_KEY "Software\\Inixsoft\\KalOnline\\ide\\chardlg5"

/**
 * 캐릭터 정보 다이얼로그 윈도우 클래스
 *
 * \date 2008-04-28
 * \write 
 * \author oen
 * \bug 
 */
class CXCharInfoDialogWnd
    : public CXDialogFrameWnd
{
public:
    CXCharInfoDialogWnd();
    ~CXCharInfoDialogWnd();

    //! 삭제 함수
    virtual VOID_ deleteWindow();

    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들
    
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)    
    DECLARE_FUNCTION_WM_MSG(WM_INITDIALOG)    
    DECLARE_FUNCTION_WM_MSG(WM_DESTROY)
    DECLARE_FUNCTION_WM_MSG(WM_TIMER)

protected:
    //! 레지
    CXRegister m_reg;

    //! 타이머
    CXTimer m_timer;  
};

#endif

#endif