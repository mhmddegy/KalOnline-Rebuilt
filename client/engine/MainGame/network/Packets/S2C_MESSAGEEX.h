
#include "..\CSocketMsgs.h"

#ifndef _MSG_S2C_MESSAGEEX_H_
#define _MSG_S2C_MESSAGEEX_H_

/**
 *	기존의 S2C_MESSAGE 의 포화로 새로 S2C_MESSAGE_EX 메시지 패킷을 정의 한다.
 *  기능은 S2C_MESSAGE 동일
 *	
 * \date 2009-02-25
 * \developer oen 
 */
class MSG_S2C_MESSAGE_EX
    : public CSocketMsg
{
public:

    MSG_S2C_MESSAGE_EX(int nMsgId_) : CSocketMsg(nMsgId_){}       

    virtual void run(char startPoin_...);


protected:
private:
};

#endif