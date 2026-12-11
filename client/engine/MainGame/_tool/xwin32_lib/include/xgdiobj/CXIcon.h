
#include "predeclare.h"

#ifndef _CXICON_H_
#define _CXICON_H_


class CXIcon
    : public CXGDIObj
{
public:
    CXIcon();
    ~CXIcon();

    //! 아이콘 생성
    HGDIOBJ createIcon(LPCSTR_ name_);

    ////! 임의의 크기의 비트맵 생성
    //HGDIOBJ createCompatibleBitmap(CXDC* xdc_, SIZE_T_ width_, SIZE_T_ height_);
};

#endif