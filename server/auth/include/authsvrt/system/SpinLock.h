#pragma once

#include <windows.h>

namespace authsvrt { namespace system {

class CIOSpinLock {
public:
    CIOSpinLock();
    void Enter();
    void Leave();

private:
    void Wait();
    volatile LONG state_;
};

} } // namespace authsvrt::system
