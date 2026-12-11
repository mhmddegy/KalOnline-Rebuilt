
#include "predeclare.h"

#ifndef _CXCONTROLWND_H_
#define _CXCONTROLWND_H_

/**
 * XWin32 컨트롤 윈도우 클래스
 * 컨트롤들의 상위 클래스
 *
 */
class CXControlWnd
    : public CXDialogWnd
{
public:
    CXControlWnd();
    ~CXControlWnd();

    //! 콘트롤 생성 정보 구조체
    struct CONTROLWND_DESC
        : public CXWnd::WND_DESC
    {
        CONTROLWND_DESC()            
        {
            memset(className, 0, sizeof(className));
            memset(text, 0, sizeof(text));
            style = x = y = width = height = exStyle = 0;
            extension = NULL_;
        }

        TCHAR_ className[IN_MAX_STRING];        //!< 윈도우 클래스 명 
        TCHAR_ text[IN_MAX_STRING];             //!< 출력 문장
        UINT_ style;                            //!< 컨트롤 스타일
        SIZE_T_ x;                              //!< x좌표
        SIZE_T_ y;                              //!< y좌표
        SIZE_T_ width;                          //!< 너비
        SIZE_T_ height;                         //!< 높이
        UINT_ exStyle;                          //!< 확장 스타일
        PVOID_ extension;                       //!< 확장
    };

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 인자를 통한 윈도우 생성 인터페이스 관련 함수

    //! 일반 컨트롤 생성
    virtual BOOL_ createWindow(PTCHAR_ name_, PTCHAR_ pszText_, UINT_ style_, 
                               SIZE_T_ x_, SIZE_T_ y_, SIZE_T_ width_, SIZE_T_ height_,
                               HWND parent_, SIZE_T_ id_, SIZE_T_ type_);

    //! 다이얼로그 컨트롤 생성
    virtual BOOL_ createDialogWindow(HWND parent_, SIZE_T_ id);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 기본 생성 구조체를 통한 윈도우 생성 관련 함수들

    //! 외부 인터에피스 일반 컨트롤 디스크립션 생성
    virtual BOOL_ makeFrameWndDesc(CONTROLWND_DESC& dlgWndDesc_);

    //! 일반 컨트롤 디스크립션 생성
    virtual BOOL_ _createWndDesc(WND_DESC* desc_ = NULL_);
    //! 일반 컨트롤 윈도우 생성
    virtual HWND _createWindow();
    //! 일반 컨트롤 디스크립션 생성
    virtual BOOL_ _makeWndDesc(WND_DESC& desc_);

    //! 다이얼로그 컨트롤 생성 함수
    virtual BOOL_ _createDialogControl(HWND parent_, SIZE_T_ id_);
    //! 다이얼로그 컨트롤 생성전 함수
    virtual VOID_ _preDialogCreate();
    //! 다이얼로그 컨트롤 생성후 함수
    virtual VOID_ _postDialogCreate();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 메시지 처리 함수

    //! 윈도우 메시지 처리 함수
    virtual LRESULT wndProc(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);

    //! 다이얼로그 컨트롤의 문자열을 구한다.
    virtual UINT_ getDlgItemText(SIZE_T_ id_, LPTSTR_ text_, SIZE_T_ size_, HWND hWnd_ = NULL_);
    //! 다이얼로그 컨트롤의 문자열을 입력한다.
    virtual BOOL_ setDlgItemText(SIZE_T_ id_, LPTSTR_ text_, HWND hWnd_ = NULL_);
    //! 다이얼로그의 컨트롤의 핸들을 구한다.
    virtual HWND getDlgItem(SIZE_T_ id_, HWND hWnd_ = NULL_);

    //! 다이얼로그에 붙은 컨트롤들에게 메시지를 전달 한다.
    virtual LRESULT sendDlgItemMessage(SIZE_T_ id_, UINT_ message_, WPARAM wParam_, LPARAM lParam_, HWND hWnd_ = NULL_);

    //! 컨트롤들은 자신에게 메시지를 보낼 수 있다.
    virtual LRESULT sendMessageControlSelf(UINT_ message_, WPARAM wParam_, LPARAM lParam_);

    //! 부모에게 메시지 전달
    virtual LRESULT sendMessageControlParent(UINT_ message_, WPARAM wParam_, LPARAM lParam_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들

    //! 윈도우 메뉴 항목 선택시 호출 메시지 page 118
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)

    //! 수평 스크롤 호출 메시지 page 188
    DECLARE_FUNCTION_WM_MSG(WM_HSCROLL)

    //! 수직 스크롤 항목 선택시 호출 메시지 page 188
    DECLARE_FUNCTION_WM_MSG(WM_VSCROLL)

    DECLARE_FUNCTION_WM_MSG(WM_TIMER)

    // 리스트 박스 키보드 메시지 page 457
    DECLARE_FUNCTION_WM_MSG(WM_VKEYTOITEM)
    // 오너 드로우 정보 메시지 page 468
    DECLARE_FUNCTION_WM_MSG(WM_MEASUREITEM)
    //! 오너 드로우 메시지 page 469
    DECLARE_FUNCTION_WM_MSG(WM_DRAWITEM)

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

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 인터페이스 함수
    
    //! 폰트 설정 함수
    VOID_ setFont(CXFont* font_, BOOL_ reDraw_ = TRUE_);

    //! 탭정지점 설정 함수
    VOID_ setTapStops(UINT_ message_, SIZE_T_* intArray_, SIZE_T_ tapSize_);

protected:

};

#endif