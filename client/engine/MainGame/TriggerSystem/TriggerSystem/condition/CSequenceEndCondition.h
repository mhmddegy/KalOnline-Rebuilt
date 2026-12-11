
#ifndef _CSEQUENCEENDCONDITION_H_
#define _CSEQUENCEENDCONDITION_H_

#include "CCondition.h"

namespace TriggerSystem
{
    /**
     *  시퀀스 종료 조건
     *  시퀀스 종료 시 발동 된다.
     *	
     * \date 2009-02-06
     * \developer oen 
     */
    class CSequenceEndCondition
        : public CCondition
    {
    public:
        
        virtual void start();
        virtual void end();
        virtual void set(lisp::var param);
        virtual bool isCondition();
        virtual unsigned int type();

    private:
        bool m_bEnd; //@ 끝 유무
    };

    #include "CSequenceEndCondition.inl"


} //end namespace

#endif