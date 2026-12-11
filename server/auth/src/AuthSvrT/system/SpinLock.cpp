#include "authsvrt/system/SpinLock.h"

#include <intrin.h>

namespace authsvrt { namespace system {

CIOSpinLock::CIOSpinLock()
    : state_(0)
{
}

void CIOSpinLock::Enter()
{
    if (InterlockedExchange(&state_, 1) != 0) Wait();
}

void CIOSpinLock::Leave()
{
    InterlockedExchange(&state_, 0);
}

void CIOSpinLock::Wait()
{
    for (int count = 4000; --count >= 0;) {
        if (InterlockedExchange(&state_, 1) == 0) return;
        _mm_pause();
    }
    for (int count = 4000; --count >= 0;) {
        SwitchToThread();
        if (InterlockedExchange(&state_, 1) == 0) return;
    }
    while (true) {
        Sleep(1000);
        if (InterlockedExchange(&state_, 1) == 0) return;
    }
}

} } // namespace authsvrt::system
