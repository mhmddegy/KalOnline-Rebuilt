
#include "predeclare.h"

#ifndef _CXCOLORDIALOGFRAMEWND_H_
#define _CXCOLORDIALOGFRAMEWND_H_

/**
 * 컬러 선택 공용 다이얼로그 프레임 윈도우
 *
 */

class CXColorDialogFrameWnd
    : public CXDialogFrameWnd
{
public:
    CXColorDialogFrameWnd();
    ~CXColorDialogFrameWnd();

    //! 다이얼로그 생성 정보 구조체
    struct COLORDIALOGWND_DESC
        //: public CXDialogFrameWnd::DIALOGWND_DESC
        : public CXWnd::WND_DESC
    {
        COLORDIALOGWND_DESC()
        {
            flags = 0;            
            customData = NULL_;
            templateName = NULL_;

            memset(customColor, 0, sizeof(customColor));
        }

        UINT_   flags;                          //!< 플래그값들(모양 동작 옵션)        
        MYRGB   customColor[16];                //!< 커스텀 컬러 총 16개의 배열가능
        LPARAM  customData;                     //!< 커스텀 데이터
        LPCSTR_ templateName;                   //!< 템플릿
    };

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 인자를 통한 윈도우 생성 관련 함수

    //! 다이얼로그 생성
    UINT_ createDialogBox(SIZE_T_ id_, HWND parent_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 기본 생성 구조체를 통한 윈도우 생성 관련 함수들

    //! 윈도우 생성 인터페이스
    virtual UINT_ createWindow(WND_DESC* desc_ = NULL_);
    //! 프레임윈도우 윈도우 디스크립션 생성
    virtual BOOL_ makeFrameWndDesc(COLORDIALOGWND_DESC& dlgWndDesc_);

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
    // 인터페이스 함수

    //! 선택된 rgb 색상 얻기
    MYRGB getRGB();

    //! 커스텀 색상 변경 값 얻기
    MYRGB* getCustomRGBs(SIZE_T_ index_ = 0);

private:

    CHOOSECOLOR chooseColor;

};

#endif
