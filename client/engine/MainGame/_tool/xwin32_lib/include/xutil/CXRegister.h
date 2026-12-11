
#include "predeclare.h"

#ifndef _CXREGISTER_H_
#define _CXREGISTER_H_

/**
 * 레지스터 유틸클래스
 *
 * \par requirements
 * win98 or later\n
 * win2k or later\n
 * MFC\n
 * \date 2008-01-15
 * \write 
 * \author oen
 * \bug 
 */
class CXRegister
{
public:
    CXRegister();
    ~CXRegister();

    //! 레지스터 생성
    BOOL_ createRegister(HKEY rootKey_, LPCSTR_ subKey_,
                         DWORD_ option_ = REG_OPTION_NON_VOLATILE, REGSAM sam_ = KEY_ALL_ACCESS, 
                         LPSECURITY_ATTRIBUTES la = NULL_, LPSTR_ class_ = NULL_);

    //! 레지 오픈
    BOOL_ openRegister(HKEY rootKey_, LPCSTR_ subKey_, 
                       DWORD_ option_ = REG_OPTION_NON_VOLATILE, REGSAM sam_ = KEY_ALL_ACCESS);

    //! 레지 삭제
    VOID_ deleteRegister();

    //////////////////////////////////////////////////////////////////////////
    //////////////////////////////////////////////////////////////////////////

    //! 생성 or 이미 생성 되었는지 유무
    BOOL_ isCreate();
    //! 값 삽입 한 사이즈를 알고자 할때
    DWORD_ getSize();

    //! 값을 쓴다
    BOOL_ setValue(LPCSTR_ name_, DWORD_ type_, PVOID_ data_, DWORD_ size_);
    //! 값을 읽는다
    DWORD_ getValue(LPCSTR_ name_, PVOID_ data_, DWORD_ size_, PVOID_ default_);

private:

    //! 생성 키
    HKEY m_key;
    //! 생성 키인지 생성된 키인지 인수
    DWORD_ m_disposition;
    //! 삽입 값 사이즈
    DWORD_ m_size;
};

#endif