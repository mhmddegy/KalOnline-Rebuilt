
#ifndef _CSEQUENCE_H_
#define _CSEQUENCE_H_

#include "CRtti.h"
#include "CTrigger.h"

namespace SequenceSystem
{ 
    enum
    {
        RTTI_SEQUENCE_KALSCRIPT = 0,  //@ 칼 스크립트용 시퀀스

    };

    /**
    *	게임 시퀀스 베이스 인터페이스
    *	
    * \date 2009-01-29
    * \developer oen 
    */
    class CSequence
        : public CRtti, public TSmartObject<CSequence>
    {
    public:

        CSequence();
        ~CSequence();

        typedef std::vector<TriggerSystem::CTrigger*> TYPE_TRIGGERS;

        //-------------------------------------------------------------------------------------
        // 트리거 관리
        //-------------------------------------------------------------------------------------

        /// 트리거 갯수
        unsigned int getSizeTrigger();
        /// 트리거 삽입
        void insertTrigger(TriggerSystem::CTrigger* pTrigger);
        /// 트리거 출력
        TriggerSystem::CTrigger* getTrigger(int nIndex);

        //-------------------------------------------------------------------------------------
        // 상속 인터페이스
        //-------------------------------------------------------------------------------------

        /// 시퀀스를 실행 한다.
        virtual void excute() = 0;
        /// 시퀀스를 종료 한다.
        virtual void stop() = 0;

        //-------------------------------------------------------------------------------------
        // 기타
        //-------------------------------------------------------------------------------------

        /**
        *  인덱스 설정	
        *  인덱스는 반드시 고유한 값이어야 한다.!!!
        * \param unID 설정한 인덱스
        */
        void setID(int nID);
        /// 인덱스 출력
        int getID();

    protected:
    private:
        int m_nID;                  //@ 시퀀스 ID
        TYPE_TRIGGERS m_trigger;    //@ 트리거 모음
    };

    typedef TSmartPointer<CSequence> CSmartSequence;

    #include "CSequence.inl"

} // end namespace

#endif