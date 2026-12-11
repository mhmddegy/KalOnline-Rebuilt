
#ifndef _CSOCKETMSGS_H_
#define _CSOCKETMSGS_H_

#include "CSocketMsg.h"

#include "../ksocket.h"
#include "../SocketClient.h"
#include "../utility.h"
#include "../HyperElement.h"

#include "../GameData/GameCharacter.h"
#include "../GameData/GameUser.h"
#include "../GameData/GameMonster.h"
#include "../GameData/GameItem.h"
#include "../GameData/GameEffect.h"
#include "../GameData/GameEnv.h"
#include "../KGameSys.h"
#include "../KGameSysex.h"
#include "../roam.h"
#include "../mmap.h"
#include "../SunLight.h"
#include "../../common/common.h"
#include "../KControl.h"
#include "../XSound.h"
#include <time.h>
#include "../XMacro.h"
#include "../gamedata/GameNpc.h"
#include "../CControlEX.h"


//---------------------------------------------------------------------------------------
// 간단한 패킷은 매크로를 선언해 사용 하고
// 큰 패킷은 클래스를 정의 한다면 헤더를 만들어 주도록 한다.
//---------------------------------------------------------------------------------------

#include "Packets\S2C_CREATENPC.h"
#include "Packets\S2C_CREATEPLAYER.h"
















#endif // end _CSOCKETMSGS_H_