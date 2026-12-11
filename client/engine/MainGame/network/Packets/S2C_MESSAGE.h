
#include "..\CSocketMsgs.h"

#ifndef _MSG_S2C_MESSAGE_H_
#define _MSG_S2C_MESSAGE_H_

/**
 *	서버로 부터 전송 되는 다양한 메시지를 패킷을 정의 한다.
 *	
 * \date 2009-02-25
 * \developer oen 
 */
class MSG_S2C_MESSAGE
    : public CSocketMsg
{
public:

    MSG_S2C_MESSAGE(int nMsgId_) : CSocketMsg(nMsgId_){}       

    virtual void run(char startPoin_...);


protected:
private:
};

#endif