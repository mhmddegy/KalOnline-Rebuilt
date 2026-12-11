
#include "predeclare.h"

#ifndef _CXFILEDIALOGFRAMEWND_H_
#define _CXFILEDIALOGFRAMEWND_H_

/**
 * 파일 열기 저장 공용 다이얼로그 프레임 윈도우
 *
 */

class CXFileDialogFrameWnd
    : public CXDialogFrameWnd
{
public:
    CXFileDialogFrameWnd();
    ~CXFileDialogFrameWnd();

    //! 다이얼로그 생성 정보 구조체
    struct FILEDIALOGWND_DESC
        //: public CXDialogFrameWnd::DIALOGWND_DESC
        : public CXWnd::WND_DESC
    {
        FILEDIALOGWND_DESC()            
        {
            filter = NULL_;
            customFilter = NULL_;
            sizeCustomFilter = 0;
            fileName = NULL_;
            sizeFileName = 0;
            firstDir = NULL_;
            caption = NULL_;
            flags = 0;
            defExt = NULL_;            
            filterIndex = 0;

            memset(fileTitle, 0, sizeof(fileTitle));
        }

        LPCSTR_ filter;                         //!< 파일 형식에 나타날 필터 설정 ex) "파일 형식\0필터" 와 같이 기술 \0를 통해 구분
        LPSTR_  customFilter;                   //!< 커스텀 필터라는데 잘모른다?
        SIZE_T_ sizeCustomFilter;               //!< 커스텀 필터 버퍼 크기(커스텀 필터 문자열 크기, 최소 40이상)        
        LPSTR_  fileName;                       //!< 파일 이름 에디트에 처음으로 나타날 파일 이름, 필요 없을 시 NULL, 나중에 이곳으로 사용자 선택 파일의 완전경로가 전달
        SIZE_T_ sizeFileName;                   //!< 파일 이름의 크기(최소 256이상)
        LPCSTR_ firstDir;                       //!< 파일 찾기를 시작할 위치 설정, os에 따라 다름 2000이상일 경우 이 경로보다 filename의 경로 우선 98이하는 NULL이며 filename의 경로 사용, NULL일 경우 현재 디렉토리 또는 최후 디렉토리가 사용
        LPCSTR_ caption;                        //!< 대화상자의 캡션
        UINT_   flags;                          //!< 플래그값들(모양 동작 옵션)
        LPCSTR_ defExt;                         //!< 디폴트 확장자        
        SIZE_T_ filterIndex;                    //!< 필터인덱스?

        CHAR_  fileTitle[MAX_PATH];             //!< 순수 파일명
    };

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 인자를 통한 윈도우 생성 관련 함수

    //! 파일 오픈 or 저장 다이얼로그 생성
    UINT_ createDialogBox(LPSTR_ file_, SIZE_T_ sizeFile_, LPSTR_ filter_, SIZE_T_ id_, HWND parent_, UINT_ style_ = 0, BOOL_ openOrSave_ = DT_FILE_OPEN);

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 기본 생성 구조체를 통한 윈도우 생성 관련 함수들

    //! 윈도우 생성 인터페이스
    virtual UINT_ createWindow(WND_DESC* desc_ = NULL_);
    //! 프레임윈도우 윈도우 디스크립션 생성
    virtual BOOL_ makeFrameWndDesc(FILEDIALOGWND_DESC& dlgWndDesc_);

    //! 윈도우 디스크립션 생성
    virtual BOOL_ _createWndDesc(WND_DESC* desc_ = NULL_);
    //! 내부 윈도우 생성
    virtual HWND _createWindow();
    //! 윈도우 디스크립션 생성
    virtual BOOL_ _makeWndDesc(WND_DESC& desc_);    
    //! 윈도우 생성 전 처리 함수
    virtual VOID_ _preCreate();
    //! 윈도우 생성 후 처리 함수
    virtual VOID_ _postCreate();

    //! 윈도우 삭제 처리 함수
    virtual VOID_ deleteWindow();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////
    // 인터페이스 함수
    
    //! 저장하거나 오픈한 파일명만 읽어온다.
    LPCSTR_ getFileName();

private:

    OPENFILENAME ofn;

};

#endif
