
#include "predeclare.h"

#ifndef _CXWIN32APP_H_
#define _CXWIN32APP_H_

#define XWIN32_APP(x) x app
#define g_app (CXWin32App::getSingleton())

//! 윈도우클래스 정보 구조체
struct WNDCLASS_DESC
{
    WNDCLASS_DESC()
    { 
        style = NULL_;
        cbClsExtra = NULL_;
        cbWndExtra = NULL_;   
        hIcon = NULL_;
        hCursor = NULL_;
        hbrBackground = NULL_;
        lpszClassName = NULL_;
        lpszMenuName = NULL_;
        hIconSm = NULL_;
        hAccel = NULL_;
        hInstance = NULL_;
    }
    ~WNDCLASS_DESC() {}

    UINT_       style;
    SIZE_T_     cbClsExtra;
    SIZE_T_     cbWndExtra;    
    HICON       hIcon;
    HCURSOR     hCursor;
    HBRUSH      hbrBackground;
    LPCSTR_     lpszClassName;
    LPCSTR_     lpszMenuName;
    HICON       hIconSm;
    HACCEL      hAccel;
    HINSTANCE   hInstance;
};

/**
 * 윈도우32 기본 어플리케이션 클래스
 *
 * \par requirements
 * win98 or later\n
 * win2k or later\n
 * MFC\n
 * \date 2008-01-11
 * \write 
 * \author oen
 * \bug 
 */
class CXWin32App
    :   public IUnCopyable,             // 복사 대입 방지
        public ISingleton<CXWin32App>   // 유일 보장 및 전역 접근
{
public:
    CXWin32App();
    ~CXWin32App();

    //! 프로그램 인스턴스를 설정
    VOID_ setInstance(HINSTANCE hInstance_);
    //! 엑셀레이터 등록
    BOOL_ setHAccel(HACCEL hAccel_);
    //! 데드타임 설정
    BOOL_ setDeadTime(BOOL_ bDeadTime_);

    //! 데드타임 출력
    BOOL_ getDeadTime();
    //! 인스턴스 출력
    HINSTANCE getInstance();
    //! 메시지 출력
    MSG getMsg();
    //! 엑셀레이터 출력
    HACCEL getHAccel();

    //! 윈도우 클래스 생성 인터페이스
    virtual BOOL_ createWndClass(HINSTANCE hInstance_);
    //! 인스턴스 생성 인터페이스
    virtual BOOL_ createInstance(HINSTANCE hInstance_, LPTSTR psCmdLine_, SIZE_T_ nCmdShow_);

    //! 어플 끝 처리
    virtual VOID_ destroyInstance();

    //! 윈도우 클래스를 등록한다.
    BOOL_ registerWndClass(WNDCLASS_DESC wcDesc_);

    //! win32 메인 루프
    VOID_ run();

    //! win32 peek 메인 루프
    VOID_ runPeekMsg();

protected:

    //! 윈도우 클래스를 등록한다.
    ATOM _registerWndClass(WNDCLASS& wc_);

    //! 확장 윈도우 클래스를 등록한다.
    ATOM _registerWndClassEx(WNDCLASSEX& wcex_);

private:
    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    BOOL_ m_bDeadTime;                          //!< 데드타임 활용 유무
    MSG m_msg;                                  //!< 메인 메시지
    HACCEL m_hAccel;                            //!< 엑셀 핸들
    HINSTANCE m_hInstance;                      //!< 프로그램 인스턴스
};

#endif