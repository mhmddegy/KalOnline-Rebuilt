
#include "stdafx.h"
#include "CFSM.h"

using namespace GameState;

CFSM::CFSM()
{
    // Initialize States
    m_StateInitial.set(this, &CFSM::beginStateInitial, &CFSM::stateInitial, &CFSM::endStateInitial);
    // Initialize State Machine
    m_pCurrentState = static_cast<CState*>(&m_StateInitial);
    m_pNewState = 0;
}

void CFSM::update()
{
    // Check New State
    if (m_pNewState)
    {
        // Execute End State
        m_pCurrentState->executeEndState();
        // Set New State
        m_pCurrentState = m_pNewState;
        m_pNewState = 0;
        // Execute Begin State
        m_pCurrentState->executeBeginState();
    }

    // Execute State
    m_pCurrentState->executeState();
}
