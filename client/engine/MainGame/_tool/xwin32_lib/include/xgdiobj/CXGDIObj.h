
#include "predeclare.h"

#ifndef _CXGDIObj_H_
#define _CXGDIObj_H_


class CXGDIObj
{
public:
    CXGDIObj();
    virtual ~CXGDIObj();

    //! 형변환자 제공
    operator HGDIOBJ();

    //! 대입 연산자 제공
    VOID_ operator =(HGDIOBJ hGdiObj_);

    //! 객체 제공 인터페이스
    HGDIOBJ getGDIObj();
    VOID_ setGDIObj(HGDIOBJ hGdiObj_);

    //! 객체 제공 인터페이스
    HGDIOBJ getOldGDIObj();
    VOID_ setOldGDIObj(HGDIOBJ hGdiObj_);

    //! 윈도우 기본 제공 스톡 오브젝트를 얻는 함수
    static HGDIOBJ getStockObject(SIZE_T_ object_);

    //! GDI 오브젝트 삭제 함수
    VOID_ deleteObject();

    HGDIOBJ m_hGDIObj;
    HGDIOBJ m_hGDIObjOld;
};

#endif