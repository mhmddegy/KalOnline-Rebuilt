#include "dbsvrt/system/Timer.h"

namespace dbsvrt { namespace system {

TickTimer::TickTimer()
    : started_(GetTickCount())
{
}

void TickTimer::Reset()
{
    started_ = GetTickCount();
}

u32 TickTimer::ElapsedMs() const
{
    return GetTickCount() - started_;
}

} } // namespace dbsvrt::system
