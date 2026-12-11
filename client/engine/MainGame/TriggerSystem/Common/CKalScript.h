
#ifndef _CKALSCRIPT_H_
#define _CKALSCRIPT_H_

#ifdef _TRIGGERSYSTEM_LIB
#   include "Lisp.h"
#else
#   include "..\..\Lisp.h"
#endif 

/**
*	칼 스크립트 처리 인터페이스
*	
* \date 2009-01-29
* \developer oen 
*/
class CKalScript
{
public:
    virtual ~CKalScript() {}

    /// 칼용 스크립트를 읽어 데이터를 입력 한다.
	virtual void set(lisp::var param) = 0;
};

#include "CKalScript.inl"

#endif