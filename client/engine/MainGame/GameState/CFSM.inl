
inline bool CFSM::isState(CState& State)
{
    return (m_pCurrentState == &State);
}

inline bool CFSM::gotoState(CState& NewState)
{
    m_pNewState = &NewState;
    return true;
}
