
#ifndef _CRTTI_H_
#define _CRTTI_H_

#include "TSmartPoint.h"

/**
*	실시간으로 타입 정보를 가지는 인터페이스
*	
* \date 2009-01-29
* \developer oen 
*/
class CRtti
{
public:
    virtual ~CRtti() {}

    /// 자신의 타입을 출력 한다.
    virtual unsigned int type() = 0;
};

#include "CRtti.inl"


#endif