
#include "predeclare.h"

#ifndef _CXSEARCHDIALOGFRAMEWND_H_
#define _CXSEARCHDIALOGFRAMEWND_H_

/**
 * 찾기 바꾸기 공용 다이얼로그 프레임 윈도우
 *
 */

class CXSearchDialogFrameWnd
    : public CXDialogFrameWnd
{
public:
    CXSearchDialogFrameWnd();
    ~CXSearchDialogFrameWnd();

    //! 다이얼로그 생성 정보 구조체
    struct SEARCHDIALOGWND_DESC
        //: public CXDialogFrameWnd::DIALOGWND_DESC
        : public CXWnd::WND_DESC
    {
        SEARCHDIALOGWND_DESC()
        {
            flags = 0;            
            customData = NULL_;
            templateName = NULL_;
            sizeFindText = 0;
            sizeReplaceText = 0;
            WND_DESC::type = WT_DIALOG_SEARCH  + WT_DIALOG_MODALLESS;

            memset(findText, 0, sizeof(findText));
            memset(replaceText, 0, sizeof(replaceText));
        }

        UINT_   flags;                          //!< 플래그값들(모양 동작 옵션)        
        LPARAM  customData;                     //!< 커스텀 데이터
        LPCSTR_ templateName;                   //!< 템플릿

        CHAR_   findText[MAX_PATH];             //!< 찾을 문자열
        CHAR_   replaceText[MAX_PATH];          //!< 바꿀 문자열

        SIZE_T_ sizeFindText;                   //!< 찾을 문자열 사이즈
        SIZE_T_ sizeReplaceText;                //!< 바꿀 문자열 사이즈
    };

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 인자를 통한 윈도우 생성 관련 함수

    //! 다이얼로그 생성
    UINT_ createDialogBox(SIZE_T_ id_, HWND parent_, LPCSTR_ findText_ = NULL_, LPCSTR_ replaceText_ = NULL_, INT_ type_ = WT_DIALOG_SEARCH);

    //! 다이얼로그 재생성
    UINT_ reCreateDialogBox(SIZE_T_ id_ = NULL_, HWND parent_ = NULL_, LPCSTR_ findText_ = NULL_, LPCSTR_ replaceText_ = NULL_, INT_ type_ = WT_DIALOG_SEARCH);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 기본 생성 구조체를 통한 윈도우 생성 관련 함수들

    //! 윈도우 생성 인터페이스
    virtual UINT_ createWindow(WND_DESC* desc_ = NULL_);
    //! 프레임윈도우 윈도우 디스크립션 생성
    virtual BOOL_ makeFrameWndDesc(SEARCHDIALOGWND_DESC& dlgWndDesc_);

    //! 윈도우 디스크립션 생성
    virtual BOOL_ _createWndDesc(WND_DESC* desc_ = NULL_);
    //! 내부 윈도우 생성
    virtual HWND _createWindow();
    //! 윈도우 디스크립션 생성
    virtual BOOL_ _makeWndDesc(WND_DESC& desc_);    
    //! 윈도우 생성 후 처리 함수
    virtual VOID_ _preCreate();
    //! 윈도우 생성 후 처리 함수
    virtual VOID_ _postCreate();

    //! 윈도우 삭제 처리 함수
    virtual VOID_ deleteWindow();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 윈도우 메시지 처리 함수
    virtual LRESULT wndProc(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);

    //! 서브클래싱 함수
    XWIN32_FUN LRESULT SubClassingFun(HWND hWnd_, UINT_ message_, WPARAM wParam_, LPARAM lParam_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 인터페이스 함수

    //! 서치 다이얼로그에 메시지 발생시 호출    
    virtual LRESULT on_Event(FINDREPLACE* findReplace_);

private:

    //! 서치 정보 구조체
    FINDREPLACE findReplace;

    //! 서치 리턴 메시지 변수
    XWIN32_FUN UINT_ m_searchMsg;

    //! 서브클래싱 클래스
    XWIN32_FUN CXSubClassing m_subClassing;

};

#endif
