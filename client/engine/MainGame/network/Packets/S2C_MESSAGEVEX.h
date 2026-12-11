
#include "..\CSocketMsgs.h"

#ifndef _MSG_S2C_MESSAGEVEX_H_
#define _MSG_S2C_MESSAGEVEX_H_

/**
 *	기존의 S2C_MESSAGEV 의 포화로 새로 S2C_MESSAGEV_EX 메시지 패킷을 정의 한다.
 *  기능은 S2C_MESSAGEV 동일
 *	
 * \date 2009-02-25
 * \developer oen 
 */
class MSG_S2C_MESSAGEV_EX
    : public CSocketMsg
{
public:

    MSG_S2C_MESSAGEV_EX(int nMsgId_) : CSocketMsg(nMsgId_){}       

    virtual void run(char startPoin_...);

    /// 이계의 조각 메시지
    void piece(char* p);


protected:
private:
};

#endif