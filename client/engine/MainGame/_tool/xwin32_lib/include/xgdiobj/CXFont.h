
#include "predeclare.h"

#ifndef _CXFONT_H_
#define _CXFONT_H_


class CXFont
    : public CXGDIObj
{
public:
    CXFont();
    ~CXFont();

    //! 인자 폰트 생성 함수
    HGDIOBJ createFont(SIZE_T_ height_, SIZE_T_ width_, SIZE_T_ escapement_, SIZE_T_ orientation_,
                       SIZE_T_ weight_, BOOL_ italic_, BOOL_ underline_, BOOL_ strikeout_,
                       DWORD_ charset_, DWORD_ outPrecision_, DWORD_ clipPrecision,
                       DWORD_ quality_, DWORD_ pitchAndFamily_, LPCTSTR_ face_);

    //! 로그 폰트 생성 함수
    HGDIOBJ createFontIndirect(LOGFONT& logFont_);

private:

    //! 해당 폰트 설정 로그 그조체
    LOGFONT m_logFont;
};

#endif