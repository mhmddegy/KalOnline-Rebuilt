
#ifndef _CTEXTACTION_H_
#define _CTEXTACTION_H_

#include "CAction.h"

namespace TriggerSystem
{

    /**
     *	게임 화면에 Text 출력 액션
     *	
     * \date 2009-01-29
     * \developer oen 
     */
    class CTextAction
        : public CAction
    {
    public:
        virtual void set(lisp::var param);
        virtual bool excuteAction();
        virtual unsigned int type();

    private:

        std::string m_strText;      //@ 텍스트 내용
    };

    #include "CTextAction.inl"


} //end namespace

#endif