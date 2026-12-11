#include "stdafx.h"
#include "CGameStateFSM.h"

using namespace GameState;

CGameStateFSM::CGameStateFSM()
{
    initState();
}

CGameStateFSM::~CGameStateFSM()
{
    deleteState();
}

void CGameStateFSM::initState()
{
    m_eCurrentState = GAME_STATE_NONE;

    // 해당 상태들을 추가해 준다.
	insertState(GAME_STATE_NONE, new CGameNone);
    insertState(GAME_STATE_NOTICE, new CGameNotice);
    insertState(GAME_STATE_LOGIN, new CGameIntro);
    insertState(GAME_STATE_CHAR_GENERATION, new CGameInfo);
    insertState(GAME_STATE_GAME, new CGamePlay);
}

void CGameStateFSM::deleteState()
{
    for (std::hash_map<GAME_STATE, CState*>::iterator it = m_mapState.begin(); it != m_mapState.end(); ++it)
    {
        delete it->second;
    }

    m_mapState.clear();
}

void CGameStateFSM::switchingState(GAME_STATE eState)
{
    CState* pState = getState(eState);

    if (pState && m_eCurrentState != eState)
    {
        m_eCurrentState = eState;
        gotoState(*pState);
    }
}

void CGameStateFSM::insertState(GAME_STATE eState, CState* pState)
{
    m_mapState.insert(std::make_pair(eState, pState));
}

CState* CGameStateFSM::getState(GAME_STATE eState)
{
    std::hash_map<GAME_STATE, CState*>::iterator it = m_mapState.find(eState);
    return it != m_mapState.end() ? it->second: NULL;
}

void CGameStateFSM::restoreDevice()
{
    CState* pState = getState(m_eCurrentState);

    if (pState)
        pState->restoreDevice();
}

void CGameStateFSM::invalidateDevice()
{
    CState* pState = getState(m_eCurrentState);

    if (pState)
        pState->invalidateDevice();
}