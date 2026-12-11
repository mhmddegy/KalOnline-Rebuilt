
#include "stdafx.h"
#include "Sequence\CKalEventSequence.h"
#include "CTriggerMgr.h"

using namespace SequenceSystem;

void CKalEventSequence::set(lisp::var param)
{

}

void CKalEventSequence::excute()
{
    if (getSizeTrigger() > 0)
    {
        for (unsigned int i = 0; i < getSizeTrigger(); ++i)
        {
            // 트리거를 등록한다.
            g_pTriggerMgr->registerTrigger( getTrigger(i) );
        }
    }
}

void CKalEventSequence::stop()
{
    if (getSizeTrigger() > 0)
    {
        for (unsigned int i = 0; i < getSizeTrigger(); ++i)
        {
            // 트리거를 제거한다.            
            g_pTriggerMgr->removeTrigger( getTrigger(i)->getID() );
        }
    }
}