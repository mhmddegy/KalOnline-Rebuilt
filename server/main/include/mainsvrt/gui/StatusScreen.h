#pragma once

#include <windows.h>
#include <cstdint>

namespace mainsvrt {

struct StatusMetrics {
    unsigned busyWorkers;
    unsigned dbOutput;
    unsigned authOutput;
    unsigned peakConnections;
    unsigned currentConnections;
    std::int32_t currencyChange;
};

void PaintStatusScreen(HWND window, const StatusMetrics& metrics);

} // namespace mainsvrt
