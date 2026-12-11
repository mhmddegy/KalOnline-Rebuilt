
#include "stdafx.h"
#include "Action\CTextAction.h"

#ifdef _SOCKET_TEST
#   include "..\..\..\gamedata\GameEffect.h"
#endif

using namespace TriggerSystem;

void CTextAction::set(lisp::var param)
{
    // 클라 처리
    m_strText = (LPCTSTR) param.pop();
}

bool CTextAction::excuteAction()
{

#ifdef _SOCKET_TEST
    // 클라이언트는 화면에 텍스트 출력 한다.
    // 0번은 파랑? 1번은 주황?
    KGameSys::SetScreeninfo( 1, m_strText.c_str() );
#endif

    return false;
}