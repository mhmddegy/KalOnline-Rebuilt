// stdafx.cpp : 표준 포함 파일만 들어 있는 소스 파일입니다.
// chk_script.pch는 미리 컴파일된 헤더가 됩니다.
// stdafx.obj에는 미리 컴파일된 형식 정보가 포함됩니다.

#include "stdafx.h"

// TODO: 필요한 추가 헤더는
// 이 파일이 아닌 STDAFX.H에서 참조합니다.


VOID_ ASSERT_EX(BOOL_ condition_, PCHAR_ p_, ...)
{
    // 가변 인자 사용
    // va_list 변수 선언
    // va_start(va_list 변수, 시작 포인트) 시작 포인트는 첫번째 인자건 두번째 인자건 상관없다. 어디든 설정하고 다음 인자를 읽어 들일 수 있다. 다양하게 응용 가능할듯
    // va_arg(va_list 변수, 읽을 형태) 읽어 들이자. 단 va_arg는 가변 인자 하나씩을 읽어 들인다.
    // va_end(va_list 변수)

    //////////////////////////////////////////////////////////////////////////
    // 가변 인자를 지원한다.  

    if (!condition_) return;

    char buff[1024];

    va_list vaList;
    va_start(vaList, p_);

    // 바 리스트를 sprint로 지원한다.
    _vsnprintf(buff, sizeof(buff), p_, vaList);

    OutputDebugString(buff);
    OutputDebugString("\n");
    
    __asm int 3;

    va_end(vaList);
}

VOID_ OutputDebugStrEx(PCHAR_ p_, ...)
{
    char buff[1024];

    va_list vaList;
    va_start(vaList, p_);    

    _vsnprintf(buff, sizeof(buff), p_, vaList);

    OutputDebugString(buff);
    OutputDebugString("\n");    
    va_end(vaList);
}