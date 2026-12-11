
#ifndef _CSEQUENCEMGR_H_
#define _CSEQUENCEMGR_H_

#include "TSingleton.h"
#include "Sequence\CSequence.h"

#define g_pSequenceMgr SequenceSystem::CSequenceMgr::GetSingletonPtr()

namespace SequenceSystem
{  
    /**
     *	이벤트 정보들을 관리
     *	
     * \date 2009-01-30
     * \date 2009-02-03 스마트시퀀스 장착
     * \developer oen 
     */
    class CSequenceMgr
        : public TSingleton<CSequenceMgr>
    {
    public:

        ~CSequenceMgr();

        typedef std::map< int, CSmartSequence > TYPE_SEQUENCES;

        //-------------------------------------------------------------------------------------
        // 시퀀스 관리
        //-------------------------------------------------------------------------------------

        /// 시퀀스를 생성한다.
        CSequence* createSequence(int nSequenceNum);
        /// 시퀀스를 삽입 한다.
        int insertSequence(CSequence* pSequence);
        /// 시퀀스를 삭제 한다.
        bool deleteSequence(int nIndex);

        //-------------------------------------------------------------------------------------
        // 시퀀스 제어
        //-------------------------------------------------------------------------------------

        /// 시퀀스를 실행한다.
        bool excuteSequence(int nIndex);
        /// 시퀀스를 제거 한다.
        bool removeSequence(int nIndex);
        /// 시퀀스를 출력한다.
        CSequence* getSequence(int nIndex);

        /// 시퀀스의 트리거 조건을 OnOff 시킨다.
        void setSequence(int nIndex, int nTriggerIndex, int nConditionIndex, bool bOnOff);

        //-------------------------------------------------------------------------------------
        // 기타
        //-------------------------------------------------------------------------------------

        /// 업데이트
        void update();

    protected:
    private:
        
        TYPE_SEQUENCES m_sequence;   //@ 시퀀스 모음
    };

    #include "CSequenceMgr.inl"

}//end namespace

#endif