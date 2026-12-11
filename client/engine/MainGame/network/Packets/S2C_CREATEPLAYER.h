
#include "..\CSocketMsgs.h"

#ifndef _MSG_S2C_CREATEPLAYER_H_
#define _MSG_S2C_CREATEPLAYER_H_

/**
 *	플레이어를 생성 하는 패킷을 정의 한다.
 *	
 * \date 2009-02-25
 * \developer oen 
 */
class MSG_S2C_CREATEPLAYER
    : public CSocketMsg
{
public:
    MSG_S2C_CREATEPLAYER(int nMsgId_)                                   
        : CSocketMsg(nMsgId_){}       

        virtual void run(char startPoint_...);

        /**
        *  기존 처리 방식을 새로 수정
        */
        void changeProcess();

protected:
private:
};
#endif