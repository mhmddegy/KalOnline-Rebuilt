#pragma once

#include "dbsvrt/compat/Types.h"

namespace dbsvrt { namespace system {

class TickTimer {
public:
    TickTimer();

    void Reset();
    u32 ElapsedMs() const;

private:
    u32 started_;
};

} } // namespace dbsvrt::system
