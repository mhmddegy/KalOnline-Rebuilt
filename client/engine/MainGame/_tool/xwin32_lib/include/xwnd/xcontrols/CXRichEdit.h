
#include "predeclare.h"

#ifndef _CXRICHEDIT_H_
#define _CXRICHEDIT_H_

/**
 * 리치 에디트 컨트롤
 *
 * \par requirements
 * win98 or later\n
 * win2k or later\n
 * MFC\n
 * \date 2008-01-21
 * \write 
 * \author oen
 * \bug 
 */
class CXRichEdit
    : public CXEdit
{
public:
    CXRichEdit();
    ~CXRichEdit();

    //! 윈도우 생성
    virtual BOOL_ createWindow(PTCHAR_ pszText, UINT_ style_, 
                               SIZE_T_ x_, SIZE_T_ y_, SIZE_T_ width_, SIZE_T_ height_,
                               HWND parent_, SIZE_T_ id_);

    //! 모듈 로드
    XWIN32_FUN VOID_ LoadRichModule();
    //! 모듈 삭제
    XWIN32_FUN VOID_ DeleteRichModule();

    //////////////////////////////////////////////////////////////////////////
    // 윈도우 메시지 처리 가상 함수들

    //! 윈도우 메뉴 항목 선택시 호출 메시지 page 118
    DECLARE_FUNCTION_WM_MSG(WM_COMMAND)

    //////////////////////////////////////////////////////////////////////////
    // 인터페이스 함수들

    //! num이 가르키는 문자의 상태를 알아온다.
    CHARFORMAT2 getCharFormat(SIZE_T_ num_);
    //! num이 가르키는 문단의 상태를 알아온다.
    PARAFORMAT2 getParaFormat(SIZE_T_ num_);

    //! 문자의 상태를 설정
    BOOL_ setCharFormat(DWORD_ flags_, CHARFORMAT2* cf2_);
    //! 문단의 상태를 설정
    BOOL_ setParaFormat(DWORD_ flags_, PARAFORMAT2* pf2_);

private:

    static HMODULE m_hMod;

};

#endif