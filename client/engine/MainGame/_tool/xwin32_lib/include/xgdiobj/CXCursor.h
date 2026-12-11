
#include "predeclare.h"

#ifndef _CXCURSOR_H_
#define _CXCURSOR_H_


class CXCursor
    : public CXGDIObj
{
public:
    CXCursor();
    ~CXCursor();

    //! 커서 생성
    HGDIOBJ createCursor(LPCSTR_ name_);
};

#endif