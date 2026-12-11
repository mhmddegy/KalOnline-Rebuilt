
#include "predeclare.h"

#ifndef _CXWND_H_
#define _CXWND_H_

/**
 * XWin32 기본 윈도우 클래스
 *
 */
class CXWnd
{
public:
    CXWnd();
    virtual ~CXWnd();

    //! 기본 윈도우 생성 구조체
    struct WND_DESC
    {
        WND_DESC()
        {
            show = SW_SHOW;
            parent = NULL_;
            id = 0;
            type = 0;
            hInstance = NULL_;
        }

        SIZE_T_ type;                           //!< 윈도우 타입
        HWND parent;                            //!< 윈도우 부모 핸들
        HINSTANCE hInstance;                    //!< 윈도우 인스턴스
        SIZE_T_ id;                             //!< 윈도우 구분 아이디
        SIZE_T_ show;                           //!< 비주얼 타입
    };

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // XWin32용 핸들 및 윈도우 생성 삭제 데드타임 관련 함수들

    //! 자신의 핸들이 유효한지 체크
    BOOL_ isHWnd();
    //! 핸들을 얻는다.
    HWND getHWnd();
    //! 핸들을 등록한다.
    VOID_ setHWnd(HWND hWnd_);
    //! 디스크립션을 얻는다.
    WND_DESC* getDesc();
    //! 윈도우를 삭제한다.
    virtual VOID_ deleteWindow();
    //! 데드 타임 설정
    virtual VOID_ deadTime();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // XWin32 윈도우 생성 가상 함수들(*)

    //! 윈도우를 생성한다! 반드시 외부에서 호출
    virtual UINT_ createWindow(WND_DESC* desc_ = NULL_);

    //! 윈도우 생성 전에 처리 함수
    virtual VOID_ _preCreate();
    //! 윈도우 생성 디스크립션을 생성하는 함수
    virtual BOOL_ _createWndDesc(WND_DESC* desc_ = NULL_);
    //! 윈도우를 만들기 위한 디스크립션 정의 함수 받는 인자를 사용
    virtual BOOL_ _makeWndDesc(WND_DESC& desc_);
    //! 내부적으로 실제 윈도우를 만드는 함수
    virtual HWND _createWindow();
    //! 윈도우 생성 후 처리 함수
    virtual VOID_ _postCreate();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 클래스 및 윈도우 속성 관련 함수들

    //! 윈도우 클래스 정보 읽기
    BOOL_ getClassInfo(LPCTSTR_ className_, WNDCLASS* wndClass_);
    //! 윈도우 클래스의 속성을 출력
    DWORD_ getClassLong(SIZE_T_ index_);
    //! 윈도우 클래스의 속성을 설정
    DWORD_ setClassLong(SIZE_T_ index_, DWORD_ value_);
    //! 64비트 윈도우 클래스의 속성을 출력
    DWORD_ getClassLongPtr(SIZE_T_ index_);
    //! 64비트 윈도우 클래스의 속성을 설정
    VOID_ setClassLongPtr(SIZE_T_ index_, DWORD_ value_);
    //! 윈도우 속성을 출력
    DWORD_ getWindowLong(SIZE_T_ index_, HWND hWnd_ = NULL_);
    //! 윈도우 속성을 설정
    DWORD_ setWindowLong(SIZE_T_ index_, DWORD_ value_, HWND hWnd_ = NULL_);
    //! 64비트 윈도우 속성을 출력
    DWORD_ getWindowLongPtr(SIZE_T_ index_);
    //! 64비트 윈도우 속성을 설정
    VOID_ setWindowLongPtr(SIZE_T_ index_, DWORD_ value_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 프로퍼티 관련 함수들

    //! 프로퍼티 설정
    BOOL_ setProp(LPCSTR_ name_, HANDLE data_);
    //! 프로퍼티 출력
    HANDLE getProp(LPCSTR_ name_);
    //! 프로퍼티 제거
    HANDLE removeProp(LPCSTR_ name_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 이동 관련 함수들

    //! 자신의 윈도우를 클라이언트 영역내에서 이동 시킨다.
    VOID_ moveWindow(SIZE_T_ x_, SIZE_T_ y_, SIZE_T_ width_, SIZE_T_ height_, BOOL_ rePaint_ = TRUE_);
    //! 자신의 윈도우를 이동 시킨다.(확장)
    VOID_ setWindowPos(HWND afterWnd_, SIZE_T_ x_, SIZE_T_ y_, SIZE_T_ cx_, SIZE_T_ cy_, UINT_ flag_);
    //! 윈도우의 위치, 크기, 최소, 최대화 상태를 출력
    BOOL_ getWindowPlacement(WINDOWPLACEMENT* wndPlacement_);
    //! 윈도우의 위치, 크기, 최소, 최대화 상태를 설정
    BOOL_ setWindowPlacement(WINDOWPLACEMENT* wndPlacement_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 영역 관련 함수들

    //! 윈도우 영역의 크기를 구한다.(화면 좌표로 출력)
    BOOL_ getWindowRect(RECT* rect_);
    //! 윈도우 작업 영역을 얻는다! (윈도우 좌표로 출력)
    VOID_ getClientRect(RECT* rect_, HWND hWnd_ = NULL_);
    //! 윈도우 스타일과 메뉴여부에 맞게 클라이언트의 영역을 구하는 함수
    BOOL_ adjustWindowRect(RECT* rect_, DWORD_ style_, BOOL_ menu_);
    //! 윈도우 확장 스타일과 메뉴여부에 맞게 클라이언트의 영역을 구하는 함수
    BOOL_ adjustWindowRectEx(RECT* rect_, DWORD_ style_, BOOL_ menu_, DWORD_ exStyle_);
    //! 화면 좌표를 클라이언트 영역의 좌표 변환해 준다.
    BOOL_ screenToClient(POINT* pt);

    //! 윈도우 특정 사각 영역을 무효화 시킨다.!
    VOID_ invalidateRect(const RECT* rect_ = NULL_, BOOL_ bErase_ = TRUE_, HWND hWnd_ = NULL_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 커스텀 생성 관련 함수들

    //! 불규칙한 윈도우를 만든다.
    SIZE_T_ setWindowRgn(HRGN hRgn_, BOOL_ bReDrew_ = TRUE_);
    //! 타원형 리전을 만든다.
    HRGN createEllipticRgn(SIZE_T_ x_, SIZE_T_ y_, SIZE_T_ width_, SIZE_T_ height_);
    //! 레이어드 윈도우를 화면에 출력한다.
    BOOL_ setLayeredWindowAttributes(MYRGB rgb_, BYTE_ alpha_, DWORD_ flags_ = LWA_COLORKEY | LWA_ALPHA);
    //! 레이어드 확장 출력(몰라서 들 했음)
    BOOL_ updataLayeredWindow();
    //! 윈도우 애니매이션
    BOOL_ animateWindow(DWORD_ time_, DWORD_ flags_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 관계 함수들

    //! 부모 관계 부모 핸들을 출력
    HWND getParent();
    //! 부모 관계의 핸들을 설정(소유관계가 이를 설정 할 수 없다)
    HWND setParent(HWND hWndParent_);
    //! 소유 관계 부모 핸들을 출력
    HWND getFrameWndParent();
    //! 소유 관계 및 부모 관계의 핸들을 출력
    HWND getWindow(UINT_ type_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 상태 검사 함수들

    //! 윈도우가 살아 있는지 판단한다.
    BOOL_ isWindow();
    //! 윈도우가 보이는지 출력
    BOOL_ isWindowVisible();
    //! 윈도우가 사용가능상태 출력
    BOOL_ isWindowEnabled();
    //! 해당 윈도우가 부모인지 판별
    BOOL_ isChild(HWND parent_);
    //! 윈도우가 최소화 되었는지 판별
    BOOL_ isIconic();
    //! 윈도우가 최대화 되었는지 판별
    BOOL_ isZoomed();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 상태 설정 함수들

    //! 윈도우를 화면에 출력유무 설정한다.
    BOOL_ showWindow(SIZE_T_ show_ = SW_SHOW);
    //! 윈도우의 활성화를 설정한다.
    BOOL_ enableWindow(BOOL_ enable_, HWND hWnd_ = NULL_);
    //! 윈도우 Z순서를 가장 앞으로 이동
    BOOL_ bringWindowToTop();
    //! 해당 윈도우를 즉각 갱신한다     
    VOID_ updateWindows();
    //! 윈도우 최소화
    BOOL_ closeWindow();
    //! 윈도우 활성화 설정
    HWND setActiveWindow();
    //! 자신을 윈도우 포커스로 설정
    HWND setFocus();
    //! 현재 윈도우 포커스 출력
    HWND getFocus();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 검색 함수들

    //! 클래스 이름과 윈도우이름(캡션명)을 가지는 윈도우 핸들을 찾는다.
    HWND findWindow(LPCTSTR_ className_, LPCTSTR_ windowName_);
    //! 부모 핸들내에 자식 핸들 뒤로 부터 검색하여 클래스 이름과 윈도우이름(캡션명)을 가지는 윈도우 핸들을 찾는다.
    HWND findWindowEx(HWND parent_, HWND childAfter_, LPCTSTR_ className_, LPCTSTR_ windowName_);
    //! 화면 좌표로 부터 핸들을 캡춰한다.
    HWND windowFromPoint(POINT pt_);
    //! 작업 영역내 좌표의 윈도우 핸들을 출력
    HWND childWindowFromPoint(POINT pt_);
    //! 확장 작업 영역내 좌표의 윈도우 핸들을 출력
    HWND childWindowFromPointEx(POINT pt_, UINT_ flags_);
    //! 모든 윈도우를 검색하여 콜백 함수에 전달한다.
    BOOL_ enumWindows(WNDENUMPROC enumFunc_, LPARAM lParam_);
    //! 특정 부모 윈도우의 차일드만 검색한다.
    BOOL_ enumChildWindows(HWND parent_, WNDENUMPROC enumFunc_, LPARAM lParam_);
    //! 특정 스레드의 윈도우만 검색한다.
    BOOL_ enumThreadWindows(DWORD_ threadId_, WNDENUMPROC enumFunc_, LPARAM lParam_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 레지스터리 관리

    ////! 레지스터리 키 생성
    //BOOL_ regsterCreate();
    ////! 레지스터리 키 로드
    //BOOL_ regsterRead();
    ////! 레지스터리 키 삭제
    //BOOL_ regsterDelete();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 윈도우 생성 파괴 함수들

    //! 윈도우 파괴
    virtual VOID_ destroyWindow();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 기타

    //! 자신의 윈도우에 텍스트를 설정한다.
    VOID_ setWindowText(LPCSTR_ text_);
    //! 자신의 윈도우에 텍스트를 얻어온다.
    SIZE_T_ getWindowText(LPTSTR_ text_, SIZE_T_ size_);
    //! 지정한 아이디의 텍스트를 얻어온다.
    LPCSTR_ getWindowTextID(SIZE_T_ id_, LPTSTR_ text_, SIZE_T_ size_);

    //! 현재 마우스의 위치를 얻는다.
    BOOL_ getCursorPos(POINT* pt_);
    //! 시스템 정보를 얻는다.
    SIZE_T_ getSystemMetrics(SIZE_T_ flags_);    

    //! 윈도우에 모달 메시지 박스를 출력한다.
    MESSAGEBOX_RETURN_TYPE messageBox(LPCSTR_ text_, LPCSTR_ caption_ = NULL_, MESSAGEBOX_TYPE type_ = MB_OK);

    //! 영역 설정
    VOID_ setRect(RECT* rt_, SIZE_T_ left_, SIZE_T_ top_, SIZE_T_ right_, SIZE_T_ bottom_);

    //! 윈도우 갱신 락
    BOOL_ lockWindowUpdate();
    //! 윈도우 갱신 언락
    BOOL_ unLockWindowUpdate();

    //! 메뉴 활성비활성 설정
    BOOL_ enableMenuItem(UINT_ menuId_, UINT_ flags_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 메시지 관련 함수들

    //! 아무도 사용하지 않은 고유 메시지를 등록하기
    UINT_ registerWindowMessage(LPCTSTR_ name_);

    //! 메시지가 발생한 마우스 좌표를 출력
    DWORD_ getMessagePos();
    //! 메시지가 발생한 시간을 출력
    LONG getMessageTime();

    //! 다른 스레드에서 온 메시지 인지 체크한다.
    BOOL_ inSendMessage();
    //! 블럭 메시지(sendMessage)일 경우 인자값으로 리턴 값을 처리한다.
    BOOL_ replyMessage(LRESULT result_);
    //! 다른 스레드에 메시지를 보낼 때는 대기 하지 않고 보낸다.
    BOOL_ sendNotifyMessage(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);
    //! 일정 시간 동안 메시지를 대기한다.
    LRESULT sendMessageTimeout(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_, UINT_ flags_, UINT_ timeout_, DWORD_PTR_ result_);
    //! 블럭 메시지가 처리 된 후 콜백 함수를 호출한다.
    BOOL_ sendMessageCallback(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_, SENDASYNCPROC callBackFun_, DWORD_ data_);
    //! 모든 윈도우에 메시지를 전달한다.
    LONG_ broadcastSystemMessage(DWORD_ flags_, DWORD_* recipients_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);

    //! 메시지를 픽업한다.(가져온다)
    BOOL_ peekMessage(MSG* msg_, HWND hWnd_ = NULL_, UINT_ msgFilterMin_ = NULL_, UINT_ msgFilterMax_ = NULL_, UINT_ removeMsg_ = PM_REMOVE);
    //! 메시지를 메시지 큐에 송부한다.
    BOOL_ postMessage(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);
    //! 타 스레드에 메시지를 송부한다.
    BOOL_ postThreadMessage(DWORD_ threadId_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);
    //! 윈도우에 메시지를 발생한다!
    LRESULT sendMessage(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);
    //! 아이디를 통해 윈도우에 메시지를 보낸다.
    LRESULT sendMessageID(SIZE_T_ id_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);

    //! XWin32 자체적 핸들 맵을 통해 메시지를 해당 윈도우에 전송한다.
    LRESULT xWin32SendMessage(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);
    //! XWin32 자체적 ID 맵 ID를 통해 메시지를 전달 할 수도 있다!
    LRESULT xWin32SendMessageID(SIZE_T_ id_, UINT_ message_, WPARAM wParam_, LPARAM lParam_); 

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 메시지 처리 함수들

    //! 윈도우 메시지 처리 함수
    virtual LRESULT wndProc(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);
    //! 기본 메시지 처리 함수
    LRESULT defWindowProc(UINT_ message_, WPARAM wParam_, LPARAM lParam_);

protected:

    //! 윈도우 디스크립션
    SHARED_PTR<WND_DESC> m_wndDesc;
    WND_DESC* m_desc;

    //! 메시지 처리 결과 코드
    LRESULT m_resultCode;

private:

    //! 윈도우 핸들
    HWND m_hWnd;

private:

};

#endif