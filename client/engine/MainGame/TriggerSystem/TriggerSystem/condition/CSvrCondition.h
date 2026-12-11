
#ifndef _CSVRCONDITION_H_
#define _CSVRCONDITION_H_

#include "CCondition.h"

namespace TriggerSystem
{
    /**
     *	서버 피드백 발생 조건
     *  서버에서 조건을 On 시킴으로써 클라이언트에서 해당 액션 실행
     *  연출은 오직 클라이언트에서만 제어 하게 됨으로 해서 무의미 해 졌다.
     *  향후에 서버랑 연동 부분이 필요하다면 필요 할 수도 있으므로 남겨 둔다.
     *	
     * \date 2009-02-02
     * \developer oen 
     */
    class CSvrCondition
        : public CCondition
    {
    public:

        virtual void start();
        virtual void end();
        virtual void set(lisp::var param);
        virtual bool isCondition();
        virtual unsigned int type();

        /// 조건을 설정한다.
        void setCondition(bool bOnOff);

    private:
        bool m_bOnOff;          //@ 상태

#ifndef _SOCKET_TEST
        int m_nSequenceIndex;   //@ 시퀀스 인덱스
        int m_nTriggerIndex;    //@ 트리거 인덱스
        int m_nConditionIndex;  //@ 조건 인덱스
#endif
    };

    #include "CSvrCondition.inl"


} //end namespace

#endif