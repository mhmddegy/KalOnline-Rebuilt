
#include "predeclare.h"

#ifndef _CXTIMER_H_
#define _CXTIMER_H_

/**
 * xwin32 타이머 유틸클래스
 *
 * \par requirements
 * win98 or later\n
 * win2k or later\n
 * MFC\n
 * \date 2008-01-15
 * \write 
 * \author oen
 * \bug 
 */
class CXTimer
{
public:
    CXTimer();
    ~CXTimer();

    //! 윈도우에 타이머를 생성한다.
    BOOL_ createTimer(HWND hWnd_, SIZE_T_ id_, UINT_ elapse_ = 1000, TIMERPROC pTimerFunc_ = NULL_);

    //! 타이머를 설정한다.
    BOOL_ setTimer(UINT_ elapse_, TIMERPROC pTimerFunc_ = NULL_);

    //! 윈도우에 타이머를 삭제한다!
    BOOL_ killTimer();

private:

    SIZE_T_ m_timerId;      //<! 타이머 id
    HWND m_hWnd;            //<! 타이머 핸들
};

#endif