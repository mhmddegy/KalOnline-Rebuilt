
#include "predeclare.h"

#ifndef _CXPEN_H_
#define _CXPEN_H_


class CXPen
    : public CXGDIObj
{
public:
    CXPen();
    ~CXPen();

    //! Ææ GDI¸¦ ¸¸µç´Ù.
    HGDIOBJ createPen(SIZE_T_ style_, SIZE_T_ width_, MYRGB color_);
};

#endif