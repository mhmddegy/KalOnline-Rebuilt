
#include "..\CSocketMsgs.h"

#ifndef _MSG_S2C_CREATENPC_H_
#define _MSG_S2C_CREATENPC_H_

/**
 *	NPC 를 생성 하는 패킷을 정의 한다.
 *	
 * \date 2009-02-25
 * \developer oen 
 */
class MSG_S2C_CREATENPC
    : public CSocketMsg
{
public:
    MSG_S2C_CREATENPC(int nMsgId_) : CSocketMsg(nMsgId_) {}
    virtual void run(char startPoint_...);
protected:
private:
};

#endif