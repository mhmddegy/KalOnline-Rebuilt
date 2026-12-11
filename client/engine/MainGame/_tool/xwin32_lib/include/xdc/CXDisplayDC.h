
#include "predeclare.h"

#ifndef _CXDISPLAYDC_H_
#define _CXDISPLAYDC_H_

/**
 * 클라이언트 DC 클래스
 *
 */
class CXDisplayDC
    : public CXDC
{
public:
    CXDisplayDC();
    ~CXDisplayDC();

    /*
        DC 개발 전제
        0. 공통
         - DC와 페인트DC의 윈도우가 다를경우 오류

        1. 전역 DC
         - 전역 DC는 처음 1번만 생성 다시 생성시 오류를 출력, 삭제를 하지 않아도 오류
         - 전역 DC일 때 페인트 DC는 전역 DC와 같다고 전제(확인함)
         - 윈도우 DC는 일반 DC와 페인트 DC를 공용으로 사용 불가능하다.

        2. 일반 DC
         - 일반 DC는 여러번 중복 가능 하나 삭제 안하고 다시 크레이트시 오류
         - 일반 DC일때와 일반 DC와 페인트 DC는 다르다.(확인함)
         - 일반 DC와 페인트 DC는 중복 사용이 불가능!
    */

    enum DC_TYPE
    {
        NON_DC      = 0,

        COMMON_DC   = 0x0001,

        PRIVATE_DC  = 0x0010,
        CLASS_DC    = 0x0020,
        PARENT_DC   = 0x0040,

        PAINT_DC    = 0x0100,

        WINDOW_DC   = 0x1000,
    };

    //! DC 생성
    BOOL_ createDC(CXWnd* wnd_);
    BOOL_ createDC(CXWnd* wnd_, HDC hdc_, SIZE_T_ flags_ = COMMON_DC);
    BOOL_ createWindowDC(CXWnd* wnd_);
    BOOL_ createPaintDC(CXWnd* wnd_);
    BOOL_ createMemDC();

    //! DC 삭제
    VOID_ deleteDC();
    VOID_ deleteWindowDC();
    VOID_ deletePaintDC();
    VOID_ deleteMemDC();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 페인트 얻기
    PAINTSTRUCT getPaintStruct();

    //! 메모리 DC 얻기
    CXMemDC* getMemDC();

    //! 비트맵 정적 복사
    VOID_ bitBlt(
                SIZE_T_ windowX_, SIZE_T_ windowY_, SIZE_T_ windowWidth_, SIZE_T_ windowHeight_, 
                SIZE_T_ bitmapX_ = 0, SIZE_T_ bitmapY_ = 0,
                DWORD_ rop_ = SRCCOPY);

    //! 비트맵 가변 복사
    VOID_ stretchBlt(
                    SIZE_T_ windowX_, SIZE_T_ windowY_, SIZE_T_ windowWidth_, SIZE_T_ windowHeight_, 
                    SIZE_T_ bitmapX_, SIZE_T_ bitmapY_, SIZE_T_ bitmapWidth_, SIZE_T_ bitmapHeight_,
                    DWORD_ rop_ = SRCCOPY);
     
protected:

    //! DC 상태 체크 및 설정
    SIZE_T_ _chkDC(CXWnd* wnd_);

    //! 윈도우 DC 얻기
    HDC _getWindowDC();

    //! 일반 DC 얻기
    HDC _getDC();
    //! 일반 DC 삭제
    VOID_ _releaseDC();

    //! 페인트 DC 얻기
    HDC _beginPaint();
    //! 페인트 DC 삭제
    BOOL_ _endPaint();

private:

    /** PAINTSTRUCT page 63 392
    그리기 속도를 비약적으로 발전 시킬 수 있는 구조체(?)
    다양한 그리기 정보가 들어 있다. BeginPain()를 통해 얻어오고 EndPaint()를 통해 해제한다.
    멤버 :  hdc         : DC 핸들 리턴값과 동일
            fErase      : 배경 지울지 말지 결정값 0이면 지우지 않고 1이면 지운다.
            rcPaint     : 그리기를 해야 할 사각영역 클리핑 포함 최소 사각형역
            fIncUpdate  : ?
    */
    PAINTSTRUCT m_paintstruct;

    //! DC 종류 플레그
    SIZE_T_ m_flags;

    //! DC 윈도우
    CXWnd* m_wnd;

    //! 메모리 DC
    SHARED_PTR<CXMemDC> m_sharedMemDC;
};

#endif