
#include "..\CSocketMsgs.h"

#ifndef _MSG_S2C_MESSAGEV_H_
#define _MSG_S2C_MESSAGEV_H_

/**
 *	S2C_MESSAGE 와는 다른 확장된 V 메시지 패킷을 정의 한다. 
 *  ( 정확한 의도는 만든사람이 알겠지만 S2C_MESSAGE 는 단순히 메시지 이고 V 는 추가적인 인자가 있는 메시지일 것으로 추측 )
 *	
 * \date 2009-02-25
 * \developer oen 
 */
class MSG_S2C_MESSAGEV
    : public CSocketMsg
{
public:

    MSG_S2C_MESSAGEV(int nMsgId_) : CSocketMsg(nMsgId_){}       

    virtual void run(char startPoin_...);

    /// 제사장 탑 공격대 메시지 처리 함수

protected:
private:
};

#endif