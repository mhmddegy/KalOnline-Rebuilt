
inline unsigned int CSvrCondition::type()
{
    return RTTI_CONDITION_SVR;
}

inline void CSvrCondition::setCondition(bool bOnOff)
{
    m_bOnOff = bOnOff;
}