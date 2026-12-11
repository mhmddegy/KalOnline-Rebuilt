
#include "predeclare.h"

#ifndef _CXFRAMEWND_H_
#define _CXFRAMEWND_H_

/**
 * XWin32 프레임 윈도우 클래스
 *
 * \par requirements
 * win98 or later\n
 * win2k or later\n
 * NO_MFC\n
 * \date 2008-01-15
 * \write 
 * \author oen
 * \bug 
 */
class CXFrameWnd
    : public CXWnd
{
public:
    CXFrameWnd();
    ~CXFrameWnd();

    struct FRAMEWND_DESC
        : public CXWnd::WND_DESC
    {
        FRAMEWND_DESC()            
        {
            memset(className, 0, sizeof(className));
            memset(windowName, 0, sizeof(windowName));
            style = x = y = width = height = exStyle = 0;
            extension = NULL_;
            hMenu = NULL_;
        }

        TCHAR_ className[IN_MAX_STRING];        //!< 윈도우 클래스 명 
        TCHAR_ windowName[IN_MAX_STRING];       //!< 윈도우 명
        UINT_ style;                            //!< 윈도우 스타일
        SIZE_T_ x;                              //!< x좌표
        SIZE_T_ y;                              //!< y좌표
        SIZE_T_ width;                          //!< 너비
        SIZE_T_ height;                         //!< 높이        
        HMENU hMenu;                            //!< 메뉴 핸들
        UINT_ exStyle;                          //!< 확장 스타일
        PVOID_ extension;                       //!< 확장
    };

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 윈도우 인자 생성 지원
    virtual BOOL_ createWindow(HINSTANCE hInstance_,
                               PTCHAR_ name_,
                               HWND parent_,
                               SIZE_T_ cmdShow_,
                               SIZE_T_ id_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////    

    //! 프레임윈도우 윈도우 디스크립션 생성
    virtual BOOL_ makeFrameWndDesc(FRAMEWND_DESC& frameWndDesc_);

    //! 윈도우 디스크립션 생성
    virtual BOOL_ _makeWndDesc(WND_DESC& desc_);
    //! 윈도우 디스크립션 생성
    virtual BOOL_ _createWndDesc(WND_DESC* desc_ = NULL_);
    //! 내부 윈도우 생성
    virtual HWND _createWindow();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 윈도우 특정 불규칙 영역을 무효화 시킨다.!
    VOID_ invalidateRgn(const HRGN rgn_ = NULL_, BOOL_ bErase_ = TRUE_);

    //! 윈도우 특정 사각 영역을 유효화 시킨다.!
    VOID_ validateRect(const RECT* rect_);

    //! 윈도우 특정 불규칙 영역을 유효화 시킨다.!
    VOID_ validateRgn(const HRGN rgn_);

    //! 윈도우 일정 영역을 설정 재 그리기 한다. (?)
    VOID_ redrawWindow(const RECT* rect_, HRGN rgn_, UINT_ flag_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 윈도우 메시지 처리 함수
    virtual LRESULT wndProc(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들
    
    //! 윈도우가 처음 만들어질 때 발생한다. page 50
    DECLARE_FUNCTION_WM_MSG(WM_CREATE)
    //! 윈도우가 메모리에서 파괴 될 때 발생한다. page 50
    DECLARE_FUNCTION_WM_MSG(WM_DESTROY)  
    //! 화면을 다시 그려야 될 때 발생한다. page 50
    DECLARE_FUNCTION_WM_MSG(WM_PAINT)
    //! 프로그램을 끝낼 때 발생한다. page 50
    DECLARE_FUNCTION_WM_MSG(WM_QUIT)

    //! 키보드가 눌러졌을 때 발생한다 page 79
    DECLARE_FUNCTION_WM_MSG(WM_KEYDOWN)
    //! 키보드로 부터 문자키가(문자키밖에안된다) 입력 될 때 발생한다. page 50 79
    DECLARE_FUNCTION_WM_MSG(WM_CHAR)
    //! 시스템 키를 누를 경우 발생한다. page 83
    DECLARE_FUNCTION_WM_MSG(WM_SYSKEYDOWN)
    //! 시스템 키를 땔 경우 발생한다. page 83
    DECLARE_FUNCTION_WM_MSG(WM_SYSKEYUP)
    //! 시스템 키와 같이 문자를 누를 때 발생한다. page 83
    DECLARE_FUNCTION_WM_MSG(WM_SYSCHAR)

    //! 마우스 메시지 처리 page 84 50
    DECLARE_FUNCTION_WM_MSG(WM_LBUTTONDOWN)
    DECLARE_FUNCTION_WM_MSG(WM_RBUTTONDOWN)
    DECLARE_FUNCTION_WM_MSG(WM_MBUTTONDOWN)
    DECLARE_FUNCTION_WM_MSG(WM_LBUTTONUP)
    DECLARE_FUNCTION_WM_MSG(WM_RBUTTONUP)
    DECLARE_FUNCTION_WM_MSG(WM_MBUTTONUP)
    DECLARE_FUNCTION_WM_MSG(WM_LBUTTONDBLCLK)
    DECLARE_FUNCTION_WM_MSG(WM_RBUTTONDBLCLK)
    DECLARE_FUNCTION_WM_MSG(WM_MBUTTONDBLCLK)
    DECLARE_FUNCTION_WM_MSG(WM_MOUSEMOVE)
    DECLARE_FUNCTION_WM_MSG(WM_MOUSEWHEEL)

    //! 비작업 영역 마우스 메시지 page 88
    DECLARE_FUNCTION_WM_MSG(WM_NCLBUTTONDOWN)
    DECLARE_FUNCTION_WM_MSG(WM_NCRBUTTONDOWN)
    DECLARE_FUNCTION_WM_MSG(WM_NCMBUTTONDOWN)
    DECLARE_FUNCTION_WM_MSG(WM_NCLBUTTONUP)
    DECLARE_FUNCTION_WM_MSG(WM_NCRBUTTONUP)
    DECLARE_FUNCTION_WM_MSG(WM_NCMBUTTONUP)
    DECLARE_FUNCTION_WM_MSG(WM_NCLBUTTONDBLCLK)
    DECLARE_FUNCTION_WM_MSG(WM_NCRBUTTONDBLCLK)
    DECLARE_FUNCTION_WM_MSG(WM_NCMBUTTONDBLCLK)
    DECLARE_FUNCTION_WM_MSG(WM_NCMOUSEMOVE)

    //! 타이머 호출 메시지 page 88
    DECLARE_FUNCTION_WM_MSG(WM_TIMER)

    //! 윈도우 사이즈 변경 메시지 page 102 308
    DECLARE_FUNCTION_WM_MSG(WM_SIZE)
    //! 윈도우 위치 이동 메시지 page 103
    DECLARE_FUNCTION_WM_MSG(WM_MOVE)

    //! 윈도우 메뉴 항목 선택시 호출 메시지 page 118
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)

    //! 스크롤 메시지 page 530
    DECLARE_FUNCTION_WM_MSG(WM_HSCROLL)
    DECLARE_FUNCTION_WM_MSG(WM_VSCROLL)

    //! 비클라이언트 영역 생성 메시지 page 304
    DECLARE_FUNCTION_WM_MSG(WM_NCCREATE)
    //! 비클라이언트 영역 파괴 메시지 page 308
    DECLARE_FUNCTION_WM_MSG(WM_NCDESTROY)
    //! 비클라이언트 마우스 커서 위치 조사 메시지 page 317
    DECLARE_FUNCTION_WM_MSG(WM_NCHITTEST)
    //! 비클라이언트 영역 페인트 메시지 page 390
    DECLARE_FUNCTION_WM_MSG(WM_NCPAINT)
    //! 비작업영역(NC)가 활성화 상태 변경시 발생 메시지 page 313
    DECLARE_FUNCTION_WM_MSG(WM_NCACTIVATE)

    //! 닫기 메시지 page 308
    DECLARE_FUNCTION_WM_MSG(WM_CLOSE)

    //! 윈도우 사이즈 변경시 메시지 page 309
    DECLARE_FUNCTION_WM_MSG(WM_SIZING)
    //! 윈도우 크기나 위치 변경시 메시지 page 310
    DECLARE_FUNCTION_WM_MSG(WM_GETMINMAXINFO)
    //! 윈도우를 이동중일때 발생 메시지 page 311
    DECLARE_FUNCTION_WM_MSG(WM_MOVING)
    //! 윈도우를 이동, 크기변경, z순서 변경 중일때 발생 메시지 page 311
    DECLARE_FUNCTION_WM_MSG(WM_WINDOWPOSCHANGING)
    //! 윈도우를 이동, 크기변경, z순서 변경 후 발생 메시지 page 311
    DECLARE_FUNCTION_WM_MSG(WM_WINDOWPOSCHANGED)

    //! 응용 프로그램이 활성화 상태 변경시 발생 메시지 page 313
    DECLARE_FUNCTION_WM_MSG(WM_ACTIVATEAPP)
    //! 개별 윈도우 활성화 상태 변경시 발생 메시지 page 313
    DECLARE_FUNCTION_WM_MSG(WM_ACTIVATE)
    //! 포커스 설정 메시지 page 315
    DECLARE_FUNCTION_WM_MSG(WM_SETFOCUS)
    //! 포커스 해제 메시지 page 315
    DECLARE_FUNCTION_WM_MSG(WM_KILLFOCUS)
    //! 보이기 변경 메시지 page 316
    DECLARE_FUNCTION_WM_MSG(WM_SHOWWINDOW)
    //! 사용가능 상태 변경 메시지 page 317
    DECLARE_FUNCTION_WM_MSG(WM_ENABLE)

    //! 다이얼로그 아이들 메시지 page 418
    DECLARE_FUNCTION_WM_MSG(WM_ENTERIDLE)

    //! 배경 초기화 메시지 page 396
    DECLARE_FUNCTION_WM_MSG(WM_ERASEBKGND)

    //! 리스트 박스 키보드 메시지 page 457
    DECLARE_FUNCTION_WM_MSG(WM_VKEYTOITEM)
    //! 오너 드로우 정보 메시지 page 468
    DECLARE_FUNCTION_WM_MSG(WM_MEASUREITEM)
    //! 오너 드로우 메시지 page 469
    DECLARE_FUNCTION_WM_MSG(WM_DRAWITEM)

    //! 메뉴 초기화 메시지 page 494
    DECLARE_FUNCTION_WM_MSG(WM_INITMENU)

    //! 에디트 컨트롤 컬러 설정 메시지 page 496
    DECLARE_FUNCTION_WM_MSG(WM_CTLCOLOREDIT)
    //! 버튼 컨트롤 컬러 설정 메시지 page 497
    DECLARE_FUNCTION_WM_MSG(WM_CTLCOLORBTN)
    //! 리스트 박스 컨트롤 컬러 설정 메시지 page 497
    DECLARE_FUNCTION_WM_MSG(WM_CTLCOLORLISTBOX)
    //! 메시지 박스 컨트롤 컬러 설정 메시지 page 497
    DECLARE_FUNCTION_WM_MSG(WM_CTLCOLORMSGBOX)
    //! 스크롤 바 컨트롤 컬러 설정 메시지 page 497
    DECLARE_FUNCTION_WM_MSG(WM_CTLCOLORSCROLLBAR)
    //! 스태틱 컨트롤 컬러 설정 메시지 page 497
    DECLARE_FUNCTION_WM_MSG(WM_CTLCOLORSTATIC)

    DECLARE_FUNCTION_WM_MSG(WM_SETCURSOR)    

private:    

    //! DC 핸들
    //SHARED_PTR<CXDC> m_shptrDC;

    //! 타이머 핸들
    //VECTOR_<TIMER_ID_TYPE> m_timerId;
};

#endif