
#include "predeclare.h"

#ifndef _CXINIFILE_H_
#define _CXINIFILE_H_

/**
 * Ini 파일 편집 클래스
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
class CXIniFile
{
public:
    CXIniFile();
    ~CXIniFile();

    // 윈도우 시간 얻기 함수
    // SYSTEMTIME st
    // GetLocalTime(&st);

    // 랜덤 함수
    // rand()

    //! 생성
    BOOL_ createIniFile(LPCSTR_ fileName_);
    VOID_ deleteIniFile();

    //! ini 정보 추출
    BOOL_ getInt(LPCTSTR_ catalogName_, LPCTSTR_ attributeName_, SIZE_T_& value_, SIZE_T_ defaultValue_ = -1);
    BOOL_ getString(LPCTSTR_ catalogName_, LPCTSTR_ attributeName_, STDSTR_& outStr_, LPCTSTR_ defaultStr_ = "");

    //! ini 정보 삽입
    BOOL_ setInt(LPCTSTR_ catalogName_, LPCTSTR_ attributeName_, SIZE_T_& value_);
    BOOL_ setString(LPCTSTR_ catalogName_, LPCTSTR_ attributeName_, STDSTR_& outStr_);

private:

    //! 파일명
    CHAR_ m_fileName[MAX_PATH];
};

#endif