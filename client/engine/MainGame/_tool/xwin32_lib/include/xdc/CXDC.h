
#include "predeclare.h"

#ifndef _CXDC_H_
#define _CXDC_H_

/**
 * DC 기본 클래스
 *
 */
class CXDC
{
public:
    CXDC();
    virtual ~CXDC();

    //! DC 얻기
    virtual HDC getDC();

    //! DC 능력 얻기
    virtual SIZE_T_ getDeviceCaps(SIZE_T_ type_);

    //! 텍스트 처리
    VOID_ textOut(SIZE_T_ x_, SIZE_T_ y_, LPCSTR_ text_, SIZE_T_ size_  = NULL_);
    VOID_ setTextAlign(TEXT_ALIGN_TYPE align);
    VOID_ drawText(LPCSTR_ text_, SIZE_T_ size_, RECT* rect_, DRAW_TEXT_FORMAT format_);
    VOID_ setTextColor(MYRGB color_);
    VOID_ setBkColor(MYRGB color_);
    VOID_ setBkMode(SIZE_T_ mode_ = OPAQUE);

    //! 그래픽 처리
    VOID_ setPixel(SIZE_T_ x_, SIZE_T_ y_, MYRGB color_);
    VOID_ moveToEx(SIZE_T_ x_, SIZE_T_ y_, POINT* outPrevPoint_);
    VOID_ lineTo(SIZE_T_ top_, SIZE_T_ left_, SIZE_T_ right_, SIZE_T_ bottom_);
    VOID_ rectangle(SIZE_T_ top_, SIZE_T_ left_, SIZE_T_ right_, SIZE_T_ bottom_);
    VOID_ ellipse(SIZE_T_ top_, SIZE_T_ left_, SIZE_T_ right_, SIZE_T_ bottom_);
    VOID_ polygon(POINT* points_, SIZE_T_ pointSize_);
    VOID_ fillRect(RECT* rt_, CXBrush* brush_);

    //! 그리기 모드 설정
    VOID_ setROP2(SIZE_T_ drawMode_ = R2_COPYPEN);
    SIZE_T_ getROP2();

    //! 맵핑 모드 설정
    VOID_ setMapMode(SIZE_T_ mapMode_ = MM_TEXT);
    SIZE_T_ getMapMode();

    //! 윈도우와 뷰포트 원점 설정
    VOID_ setWindowOrgEx(SIZE_T_ x_, SIZE_T_ y_, POINT* outPoint_);
    VOID_ setViewportOrgEx(SIZE_T_ x_, SIZE_T_ y_, POINT* outPoint_);

    //! 윈도우와 뷰포트 좌표 범위 설정
    VOID_ setWindowExtEx(SIZE_T_ x_, SIZE_T_ y_, SIZE* size_);
    VOID_ setViewportExtEx(SIZE_T_ x_, SIZE_T_ y_, SIZE* size_);

    //! 백업 자동 gid오브젝트 선택 함수
    HGDIOBJ selectObject(CXGDIObj* obj_);
    //! 백업 하지 않는 gdi오브젝트 선택 함수
    HGDIOBJ selectObjectNotRestore(CXGDIObj* obj_);
    //! 이전 상태로 오브젝트를 돌린다.
    VOID_ restoreObject(CXGDIObj* obj_);


    //! 비트맵 정적 복사
    VOID_ bitBlt(CXMemDC* memDC_,
                 SIZE_T_ windowX_, SIZE_T_ windowY_, SIZE_T_ windowWidth_, SIZE_T_ windowHeight_, 
                 SIZE_T_ bitmapX_ = 0, SIZE_T_ bitmapY_ = 0,
                 DWORD_ rop_ = SRCCOPY);

    //! 비트맵 가변 복사
    VOID_ stretchBlt(CXMemDC* memDC_,
                     SIZE_T_ windowX_, SIZE_T_ windowY_, SIZE_T_ windowWidth_, SIZE_T_ windowHeight_, 
                     SIZE_T_ bitmapX_, SIZE_T_ bitmapY_, SIZE_T_ bitmapWidth_, SIZE_T_ bitmapHeight_,
                     DWORD_ rop_ = SRCCOPY);

    //! 현재 DC 저장
    INT_ saveDC();
    //! 저장된 DC 로드
    BOOL_ restoreDC(INT_ dcInt_);

    //! DC 생성
    HDC createDC(LPCSTR_ name_, LPCSTR_ a_, LPCSTR_ b_, const DEVMODEA* modea_);

protected:

    /** DC (Device Context) page 62 380
    윈도우에 출력하기 위한 장치의 여러가지 정보들을 가지고 있는 문맥 클래스
    */
    HDC m_hdc;
};

#endif