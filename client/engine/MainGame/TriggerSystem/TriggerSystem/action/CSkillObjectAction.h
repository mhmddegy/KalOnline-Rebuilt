
#ifndef _CSKILLOBJECTACTION_H_
#define _CSKILLOBJECTACTION_H_

#include "CAction.h"

namespace TriggerSystem
{

    /**
     *	오브젝트 스킬 사용 액션
     *	
     * \date 2009-01-29
     * \developer oen 
     */
    class CSkillObjectAction
        : public CAction
    {
    public:
        virtual void set(lisp::var param);
        virtual bool excuteAction();
        virtual unsigned int type();

    private:

        int m_nObjectType;      //@ 오브젝트 타입
        int m_nObjectID;        //@ 오브젝트 ID
        int m_nSkillIndex;      //@ 오브젝트 스킬 인덱스
        int m_nTargetID;        //@ 스켈 타켓 ID
    };

    #include "CSkillObjectAction.inl"


} //end namespace

#endif