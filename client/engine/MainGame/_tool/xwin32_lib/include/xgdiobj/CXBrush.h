
#include "predeclare.h"

#ifndef _CXBRUSH_H_
#define _CXBRUSH_H_


class CXBrush
    : public CXGDIObj
{
public:
    CXBrush();
    ~CXBrush();

    //! 솔리드 브러시 GDI를 만든다.
    HGDIOBJ createSolidBrush(MYRGB color_ = RGB_BLACK);

    //! 해치? 브러시 GDI를 만든다.
    HGDIOBJ createHatchBrush(SIZE_T_ style_, MYRGB color_ = RGB_BLACK);
};

#endif