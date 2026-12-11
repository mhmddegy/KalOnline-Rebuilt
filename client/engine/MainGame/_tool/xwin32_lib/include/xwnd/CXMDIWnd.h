
#include "predeclare.h"

#ifndef _CXMDIWND_H_
#define _CXMDIWND_H_

/**
 * MID 프레임 윈도우
 *
 */
class CXMDIWnd
    : public CXMDIWnd
{
public:
    CXMDIWnd();
    ~CXMDIWnd();

    //! 다이얼로그 생성 정보 구조체
    struct MDIWND_DESC
        : public CXWnd::WND_DESC
    {
        MDIWND_DESC()            
        {
            shape = NULL_;
            proc = NULL_;
        }

        LPCSTR_ shape;                         //!< 다이얼로그 박스 템플릿
        DLGPROC proc;                          //!< 다이얼로그 메시지 처리 함수
    };

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 인자를 통한 윈도우 생성 관련 함수

    //! 다이얼로그 생성
    UINT_ createDialogBox(SIZE_T_ id_, LPCTSTR_ template_, HWND parent_, BOOL_ modalless_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 기본 생성 구조체를 통한 윈도우 생성 관련 함수들

    //! 윈도우 생성 인터페이스
    virtual UINT_ createWindow();
    //! 프레임윈도우 윈도우 디스크립션 생성
    virtual BOOL_ makeFrameWndDesc(MDIWND_DESC& dlgWndDesc_);

    //! 윈도우 디스크립션 생성
    virtual BOOL_ _createWndDesc();
    //! 내부 윈도우 생성
    virtual HWND _createWindow();
    //! 윈도우 디스크립션 생성
    virtual BOOL_ _makeWndDesc(WND_DESC& desc_);    
    //! 윈도우 생성 후 처리 함수
    virtual VOID_ _preCreate();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 각 컨트롤 별 처리 함수들

    //! 버튼일 경우 처리 담당
    DECLARE_FUNCTION_DIALLOG_CONTROL(BUTTON);    
    //! 에디트일 경우 처리 담당
    DECLARE_FUNCTION_DIALLOG_CONTROL(EDIT);    
    //! 콤보일 경우 처리 담당
    DECLARE_FUNCTION_DIALLOG_CONTROL(COMBO);    
    //! 기타 경우 처리 담당
    DECLARE_FUNCTION_DIALLOG_CONTROL(ETC);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 메시지 처리 함수

    //! 다이얼로그 박스 메시지 처리 함수
    virtual LRESULT wndProc(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들

    //! 윈도우 메뉴 항목 선택시 호출 메시지 page 118
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)
    //! 다이얼로그 초기화 메시지 page 196
    DECLARE_FUNCTION_WM_MSG(WM_INITDIALOG)
    //! 다이얼로그 파괴 메시지 page 50
    DECLARE_FUNCTION_WM_MSG(WM_DESTROY)
    //! 비클라이언트 파괴 메시지 page 308
    DECLARE_FUNCTION_WM_MSG(WM_NCDESTROY)
    //! 타이머 호출 메시지 page 88
    DECLARE_FUNCTION_WM_MSG(WM_TIMER)

protected:


};

#endif
