
#ifndef _CSOCKETMSG_H_
#define _CSOCKETMSG_H_

#include <hash_map>

// 아래와 같이 메시지 처리 제작한 이유는 기존에 스위치 케이스문의 지저분 함을 타파하고
// 상속 개념을 활용하여 메시지들을 재활용하자는 의미이다.
// 즉 A라는 메시지에 다양한 기능이 있다면 A를 B가 상속받아 A의 기능을 사용할 수 있다.
// 물론 재활용하려면 매크로가 아니라 사용자가 직접 기본 클래스상속 받아 사용자 메시지 처리 클래스를 만들어 주어야 한다.
// 새로운 메시지 처리나 기존에 메시지를 보강할 때 리뉴얼 시키도록 하라~
// 20071113 by oen

//! pre declare
class CSocketMsg;

typedef std::hash_map<int, CSocketMsg*> mapSocketMsgs;
typedef std::pair<int, CSocketMsg*> SocketMsgPair;

//! global map
extern mapSocketMsgs g_mapSocketMsgs;

//////////////////////////////////////////////////////////////////////////
//!  interface function
//////////////////////////////////////////////////////////////////////////

/**
 *	소켓 메시지 클래스를 등록하는 함수
 *  초기 d3d 초기화시 한번만 호출되어 클래스를 생성한다.
 */
void RegisterSocketMsg();

/**
 *	소켓 메시지 클래스를 삭제하는 함수
 *  게임 종료시 호출되어 생성된 클래스들을 삭제한다.
 */
void DeleteSocketMsg();

/**
 *	소켓 메시지 처리 함수
 *  소켓으로 부터 메시지가 전달되었을 때 해당 클래스를 호출해 준다.
 * \param nMsgId_ 패킷 타입
 * \param p 패킷 데이터
 * \return 처리 결과
 */
bool ProcessSocketMsg(int nMsgId_, char* p, int payloadSize);

/**
*	기본 소켓 메시지 처리 클래스
*	
* \date 2007-11-13
* \developer oen 
*/
class CSocketMsg
{
public:
    CSocketMsg(int nMsgId_) : m_nMsg(nMsgId_)
    {
        g_mapSocketMsgs.insert( SocketMsgPair( m_nMsg, (this) ) );
    }

    virtual ~CSocketMsg() {}

    /**
    *	소켓 처리 메서드
    * \param startPoint_... 
    */
    virtual void run(char startPoint_...) = 0;

    /**
    *	인자 처리 메서드
    *  패킷으로 들어오는 인자들을 분해 한다. 
    * \param cFormat_ 
    * \param pSave_ 
    * \param argvlist 
    * \return 
    */
    static int _argvProcess(char* cFormat_, char* pSave_, va_list& argvlist)
    { 
        char* pStart = pSave_;

        for ( ; ; ) 
        {
            switch (*cFormat_++) 
            {
            case 'b':
            case 'B':
                *pSave_++ = va_arg(argvlist, char);           
                break;
            case 'w':
            case 'W':
                *(WORD *)pSave_ = va_arg(argvlist, WORD);
                pSave_ += sizeof(WORD);             
                break;
            case 'd':
            case 'p':
                *(DWORD *)pSave_ = va_arg(argvlist, DWORD);
                pSave_ += sizeof(DWORD);
                break;
            case 'U':
                *(UINT *)pSave_ = va_arg(argvlist, UINT);
                pSave_ += sizeof(UINT);
                break;
            case 'I':	//	__int64
                *(__int64 *)pSave_ = va_arg(argvlist, __int64);
                pSave_ += sizeof(__int64);
                break;
            case 's':
            case 'S':
                {
                    char *str = va_arg(argvlist, char *);
                    if (str == 0) {
                        *pSave_++ = 0;
                        break;
                    }
                    for ( ; (*pSave_++ = *str++ ) != 0 ; )
                        ;
                }
                break;
            case 'm':
            case 'M':
                {
                    char *ptr = va_arg(argvlist, char *);
                    int	size = va_arg(argvlist, int);
                    memcpy(pSave_, ptr, size);
                    pSave_ += size;
                }
                break;
            case 0:
                return (pSave_ - pStart);
            default:
                return 0;
            }
        }
    }

protected:
    int m_nMsg; 
private:
};

//////////////////////////////////////////////////////////////////////////
//! extension maker
//////////////////////////////////////////////////////////////////////////

/**
*	소켓 처리 매크로
*  상속을 받아 사용하던가 아래 매크로를 사용하여 클래스를 만들수 있다.
* \param name 
* \return 
*/
#define MAKE_SOCKET_MSG(name)                         \
class name                                              \
    : public CSocketMsg                                 \
{                                                       \
public:                                                 \
    name(int nMsgId_)                                   \
    : CSocketMsg(nMsgId_){}                             \
    \
    virtual void run(char startPoint_...);              \
    \
protected:                                              \
private:                                                \
};                                                      \

#define DECLARE_SOCKET_MSG(name, ID) name* A##ID## = new name##(ID);

#endif