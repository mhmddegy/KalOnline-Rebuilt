
#include "predeclare.h"

#ifndef _CXIME_H_
#define _CXIME_H_

/**
 * xwin32 IME(Input Method Editor) 유틸클래스
 *
 * \par requirements
 * win98 or later\n
 * win2k or later\n
 * \date 2008-02-20
 * \write 
 * \author oen
 * \bug 
 */
class CXIME
{
public:
    CXIME();
    ~CXIME();

    //! 해당 윈도우의 컨텍스트를 생성한다.
    BOOL_ immCreateContext(CXWnd* wnd_);

    //! 생성한 ime를 삭제한다.
    BOOL_ immDestroyContext();

    //! 만든 hmc를 연결한다.
    BOOL_ immAssociateContext(CXWnd* wnd_, HIMC hImc_);

    //! 해당 윈도우의 컨텍스트를 얻는다.
    BOOL_ immGetContext(CXWnd* wnd_);

    //! 인풋 컨텍스트를 해제한다.
    BOOL_ immReleaseContext();

    //! 인풋 컨텍스트를 설정한다.
    BOOL_ immSetConversionStatus(DWORD_ conversion_ = IME_CMODE_NATIVE, DWORD_ sentence_ = IME_SMODE_NONE);

private:

    HIMC m_hImc;
    CXWnd* m_wnd;
};

#endif