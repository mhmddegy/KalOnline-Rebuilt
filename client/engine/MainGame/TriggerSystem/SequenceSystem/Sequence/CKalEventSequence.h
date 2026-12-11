
#ifndef _CKALEVENTSEQUENCE_H_
#define _CKALEVENTSEQUENCE_H_

#include "CTrigger.h"
#include "CSequence.h"
#include "CKalScript.h"

namespace SequenceSystem
{
    /**
    *	게임 이벤트( 시퀀스 ) 처리 베이스 인터페이스
    *	
    * \date 2009-01-29
    * \developer oen 
    */
    class CKalEventSequence
        : public CSequence, public CKalScript
    {
    public:
        virtual void set(lisp::var param);
        virtual void excute();
        virtual void stop();
        virtual unsigned int type();
    private:

    };

    #include "CKalEventSequence.inl"

}//end namespace

#endif