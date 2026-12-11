
#include "predeclare.h"

#ifndef _CXFONTDIALOGFRAMEWND_H_
#define _CXFONTDIALOGFRAMEWND_H_

/**
 * 폰트 선택 공용 다이얼로그 프레임 윈도우
 *
 */

class CXFontDialogFrameWnd
    : public CXDialogFrameWnd
{
public:
    CXFontDialogFrameWnd();
    ~CXFontDialogFrameWnd();

    //! 다이얼로그 생성 정보 구조체
    struct FONTDIALOGWND_DESC
        //: public CXDialogFrameWnd::DIALOGWND_DESC
        : public CXWnd::WND_DESC
    {
        FONTDIALOGWND_DESC()
        {
            flags = 0;
            customData = NULL_;
            templateName = NULL_;
            hdc = NULL_;
            firstColor = 0;
            fontPointSize = 0;
            style = NULL_;
            minSize = 0;
            maxSize = 0;
            fontType = 0;            
        }

        UINT_   flags;                          //!< 플래그값들(모양 동작 옵션)        
        LPARAM  customData;                     //!< 커스텀 데이터
        LPCSTR_ templateName;                   //!< 템플릿
        HDC     hdc;                            //!< 프린트용 dc?
        MYRGB   firstColor;                     //!< 초기 폰트 색상 및 리턴용
        SIZE_T_ fontPointSize;                  //!< 포인트 단위의 폰트 크기
        LPSTR_  style;                          //!< 스타일
        LOGFONT logFont;                        //!< 글꼴 구조체
        SIZE_T_ minSize;                        //!< 최소 폰트 사이즈
        SIZE_T_ maxSize;                        //!< 최대 폰트 사이즈
        SIZE_T_ fontType;                       //!< 리턴될 폰트 타입?
    };

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 인자를 통한 윈도우 생성 관련 함수

    //! 다이얼로그 생성
    UINT_ createDialogBox(SIZE_T_ id_, HWND parent_, LOGFONT* logFont_ = NULL_);
    //! CHARFORMAT2 로 다이얼 생성
    UINT_ createDialogBox(SIZE_T_ id_, HWND parent_, CHARFORMAT2* cf2_);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 기본 생성 구조체를 통한 윈도우 생성 관련 함수들

    //! 윈도우 생성 인터페이스
    virtual UINT_ createWindow(WND_DESC* desc_ = NULL_);
    //! 프레임윈도우 윈도우 디스크립션 생성
    virtual BOOL_ makeFrameWndDesc(FONTDIALOGWND_DESC& dlgWndDesc_);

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
    //! 선택된 사이즈 얻기
    SIZE_T_ getPointSize();
    //! 폰트 구조체 값 얻기
    LOGFONT* getLogFont();
    //! 캐릭포멧으로 값 얻기
    CHARFORMAT2 getCharFormat();

private:

    CHOOSEFONT chooseFont;

};

#endif
