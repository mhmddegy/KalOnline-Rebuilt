
#include "predeclare.h"

#ifndef _CXDIALOGFRAMEWND_H_
#define _CXDIALOGFRAMEWND_H_

/**
 * 다이얼로그 프레임 윈도우
 *
 */
class CXDialogFrameWnd
    : public CXDialogWnd
{
public:
    CXDialogFrameWnd();
    ~CXDialogFrameWnd();

    //! 다이얼로그 생성 정보 구조체
    struct DIALOGWND_DESC
        : public CXWnd::WND_DESC
    {
        DIALOGWND_DESC()            
        {
            shape = NULL_;
            proc = NULL_;
            param = NULL_;
        }

        LPCSTR_ shape;                         //!< 다이얼로그 박스 템플릿
        DLGPROC proc;                          //!< 다이얼로그 메시지 처리 함수
        LPARAM param;                          //!< 다이얼로그 박스로 전달 파람
    };

    enum CONTROL_TYPE
    {
        BUTTON,
        EDIT,
        COMBO,
        ETC,
    };

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 인자를 통한 윈도우 생성 관련 함수

    //! 다이얼로그 생성
    UINT_ createDialogBox(SIZE_T_ id_, LPCTSTR_ template_, HWND parent_, BOOL_ modalless_ = DT_MODALLESS, LPARAM param_ = NULL_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 기본 생성 구조체를 통한 윈도우 생성 관련 함수들

    //! 윈도우 생성 인터페이스
    virtual UINT_ createWindow(WND_DESC* desc_ = NULL_);
    //! 프레임윈도우 윈도우 디스크립션 생성
    virtual BOOL_ makeFrameWndDesc(DIALOGWND_DESC& dlgWndDesc_);

    //! 윈도우 디스크립션 생성
    virtual BOOL_ _createWndDesc(WND_DESC* desc_ = NULL_);
    //! 내부 윈도우 생성
    virtual HWND _createWindow();
    //! 윈도우 디스크립션 생성
    virtual BOOL_ _makeWndDesc(WND_DESC& desc_);    
    //! 윈도우 생성 후 처리 함수
    virtual VOID_ _preCreate();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 컨트롤 관리 함수들

    //! 컨트롤 초기화 함수
    virtual VOID_ initControl();
    //! 컨트롤의 id 화 형식을 삽입한다.
    BOOL_ insertControl(SIZE_T_ id_, CONTROL_TYPE shape_);

    //! 맵에 컨트롤 id 체크
    BOOL_ chkControl(SIZE_T_ id_);
    //! 맵 처리
    LRESULT processMap(SIZE_T_ id_, SIZE_T_ msg_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 대화상자 단위 관련 함수

    //! 기본 폰트 크기 얻는 함수
    LONG_ getDialogBaseUnits();

    //! 다이얼로그 박스의 임의의 DLU단위 영역을 픽쉘 단위 영역으로 변환 함수
    RECT* mapDialogRect(RECT* rect_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 다이얼로그 종료 함수

    //! 삭제 가상 함수
    virtual VOID_ destroyWindow();

    //! 다이얼로그 박스(모달형만 사용 모달리스는 WM_DESTROY로 전달된다.) 종료 함수
    VOID_ endDialog(SIZE_T_ returnValue_ = NULL_);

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

private:
    
    //! 각 컨트롤 id 와 형식 정의 맵
    ControlMap m_ctrlMap;

};

#endif
