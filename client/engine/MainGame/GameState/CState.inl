
template<typename TYPE>
void TStateTemplate<TYPE>::set(TYPE *pInstance,PFNSTATE pfnBeginState,PFNSTATE pfnState,PFNSTATE pfnEndState)
{
    assert(pInstance);
    assert(pfnBeginState);
    assert(pfnBeginState);
    assert(pfnBeginState);

    m_pInstance = pInstance;    
    m_pfnBeginState = pfnBeginState;    
    m_pfnState = pfnState;    
    m_pfnEndState = pfnEndState;
}

template<typename TYPE>
void TStateTemplate<TYPE>::executeBeginState()
{
    assert(m_pInstance && m_pfnBeginState);
    (m_pInstance->*m_pfnBeginState)();
}

template<typename TYPE>
void TStateTemplate<TYPE>::executeState()
{
     assert(m_pInstance && m_pfnState);
    (m_pInstance->*m_pfnState)();
}

template<typename TYPE>
void TStateTemplate<TYPE>::executeEndState()
{
    assert(m_pInstance && m_pfnEndState);
    (m_pInstance->*m_pfnEndState)();
}
