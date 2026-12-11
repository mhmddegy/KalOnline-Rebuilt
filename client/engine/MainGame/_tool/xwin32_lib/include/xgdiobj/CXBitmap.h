
#include "predeclare.h"

#ifndef _CXBITMAP_H_
#define _CXBITMAP_H_


class CXBitmap
    : public CXGDIObj
{
public:
    CXBitmap();
    ~CXBitmap();

    //! 비트맵 생성
    HGDIOBJ createBitmap(LPCSTR_ name_);

    //! 임의의 크기의 비트맵 생성
    HGDIOBJ createCompatibleBitmap(CXDC* xdc_, SIZE_T_ width_, SIZE_T_ height_);
};

#endif