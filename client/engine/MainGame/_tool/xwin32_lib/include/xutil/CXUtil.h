
#include "predeclare.h"

#ifndef _CXUTIL_H_
#define _CXUTIL_H_

/**
 * xwin32 유틸클래스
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
class CXUtil
{
public:
    CXUtil();
    ~CXUtil();

    // 윈도우 시간 얻기 함수
    // SYSTEMTIME st
    // GetLocalTime(&st);

    // 랜덤 함수
    // rand()

    //! ini 정보 추출
    XWIN32_FUN BOOL_ GetInt_INI_FILE(LPCTSTR_ fileName_, LPCTSTR_ catalogName_, LPCTSTR_ attributeName_, SIZE_T_& value_, SIZE_T_ defaultValue_ = -1);
    XWIN32_FUN BOOL_ GetStr_INI_FILE(LPCTSTR_ fileName_, LPCTSTR_ catalogName_, LPCTSTR_ attributeName_, STDSTR_& outStr_, LPCTSTR_ defaultStr_ = "");

    //! ini 정보 삽입
    XWIN32_FUN BOOL_ WriteInt_INI_FILE(LPCTSTR_ fileName_, LPCTSTR_ catalogName_, LPCTSTR_ attributeName_, SIZE_T_& value_);
    XWIN32_FUN BOOL_ WriteStr_INI_FILE(LPCTSTR_ fileName_, LPCTSTR_ catalogName_, LPCTSTR_ attributeName_, STDSTR_& outStr_);

};

#endif